#include <vedit/plugin_v1.h>
#include <dlfcn.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

struct Host {
    std::vector<std::string> commands;
    std::string messages;
    std::string program;
    std::string directory;
    std::vector<std::string> arguments;
    pid_t pid = -1;
    bool cancelled = false;
};

int main(int argc, char **argv) {
    assert(argc == 5);
    auto install = std::filesystem::absolute(argv[1]);
    auto project = std::filesystem::absolute(argv[2]).string();
    std::string_view expected = argv[3];
    bool cancel = std::string_view(argv[4]) == "cancel";
    auto *module = dlopen((install / "libvedit_scala.so").c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!module) { std::cerr << dlerror() << '\n'; return 1; }
    auto query = reinterpret_cast<VeditPluginQueryV1>(dlsym(module, "vedit_plugin_query_v1"));
    assert(query);
    const auto &plugin = *query();
    assert(plugin.abi_version == VEDIT_PLUGIN_ABI_V1 && plugin.struct_size == sizeof(plugin));
    assert(std::string_view(plugin.id) == "scala");
    Host state;
    VeditHostV1 host{};
    host.abi_version = VEDIT_PLUGIN_ABI_V1;
    host.struct_size = sizeof(host);
    host.context = &state;
    host.add_command = [](void *context, const char *id, const char *) -> int32_t {
        static_cast<Host *>(context)->commands.emplace_back(id);
        return VEDIT_PLUGIN_OK;
    };
    host.start_process = [](void *context, const VeditPluginProcessV1 *process) -> int32_t {
        auto &self = *static_cast<Host *>(context);
        assert(self.pid < 0 && process->struct_size == sizeof(*process));
        assert(process->environment_count == 1);
        assert(std::string_view(process->environment[0]) == "COURSIER_MODE=offline");
        self.program = process->program;
        self.directory = process->working_directory;
        self.arguments.assign(process->argv, process->argv + process->argc);
        std::vector<char *> args{const_cast<char *>(process->program)};
        for (uint32_t index = 0; index < process->argc; ++index) {
            args.emplace_back(const_cast<char *>(process->argv[index]));
        }
        args.emplace_back(nullptr);
        self.pid = fork();
        assert(self.pid >= 0);
        if (!self.pid) {
            assert(!setpgid(0, 0) && !chdir(process->working_directory));
            assert(!setenv("COURSIER_MODE", "offline", 1));
            execv(process->program, args.data());
            _exit(127);
        }
        if (setpgid(self.pid, self.pid) != 0) { assert(errno == EACCES || errno == ESRCH); }
        return VEDIT_PLUGIN_OK;
    };
    host.stop_process = [](void *context) -> int32_t {
        auto &self = *static_cast<Host *>(context);
        assert(self.pid > 0 && !kill(-self.pid, SIGKILL));
        self.cancelled = true;
        return VEDIT_PLUGIN_OK;
    };
    host.write_output = [](void *context, const char *message) -> int32_t {
        static_cast<Host *>(context)->messages += message;
        std::cerr << message;
        return VEDIT_PLUGIN_OK;
    };
    void *instance = nullptr;
    assert(plugin.start(&host, install.c_str(), &instance) == VEDIT_PLUGIN_OK && instance);
    assert((state.commands == std::vector<std::string>{"run", "stop"}));
    auto send = [&](uint32_t kind, const char *id, int32_t exit = 0) {
        VeditPluginEventV1 event{sizeof(event), kind, id, "", "", project.c_str(), "", exit};
        plugin.event(instance, &event);
    };
    send(VEDIT_PLUGIN_EVENT_COMMAND, "stop");
    assert(state.messages.find("No Scala run is active") != std::string::npos);
    send(VEDIT_PLUGIN_EVENT_COMMAND, "run");
    if (expected == "unknown" || expected == "missing") {
        assert(state.pid < 0);
        assert(state.messages.find(expected == "unknown" ? "No Scala project" : "missing executable") != std::string::npos);
    } else {
        assert(state.pid > 0 && state.directory == project);
        assert(std::filesystem::path(state.program).filename().string() == expected);
        const std::vector<std::string> want = expected == "sbt"
            ? std::vector<std::string>{"-Dsbt.offline=true", "run"}
            : std::vector<std::string>{"run", "--offline", "--server=false", "--jvm", "system", project};
        assert(state.arguments == want);
        send(VEDIT_PLUGIN_EVENT_COMMAND, "run");
        assert(state.messages.find("already active") != std::string::npos);
        if (cancel) { send(VEDIT_PLUGIN_EVENT_COMMAND, "stop"); assert(state.cancelled); }
        int status = 0;
        assert(waitpid(state.pid, &status, 0) == state.pid);
        if (cancel) {
            assert(WIFSIGNALED(status));
            send(VEDIT_PLUGIN_EVENT_PROCESS_EXITED, "", -1);
            assert(state.messages.find("Scala run cancelled") != std::string::npos);
        } else {
            assert(WIFEXITED(status));
            send(VEDIT_PLUGIN_EVENT_PROCESS_EXITED, "", WEXITSTATUS(status));
            assert(WEXITSTATUS(status) == 0);
            assert(state.messages.find("Run exited with code 0") != std::string::npos);
        }
    }
    plugin.stop(instance);
    assert(dlclose(module) == 0);
    std::cerr << "PROBE PASS " << expected << (cancel ? " cancel" : "") << '\n';
}
