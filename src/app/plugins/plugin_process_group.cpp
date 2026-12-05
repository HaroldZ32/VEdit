#include "plugin_process_group.h"

#include <QProcess>

#ifdef Q_OS_UNIX
#include <cerrno>
#include <climits>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef Q_OS_LINUX
#include <sys/syscall.h>
#endif
#endif

namespace vedit::app {

#ifdef Q_OS_UNIX
namespace {

bool makeLifeline(int (&fds)[2])
{
#ifdef Q_OS_LINUX
    return ::pipe2(fds, O_CLOEXEC) == 0;
#else
    if (::pipe(fds) != 0) {
        return false;
    }
    if (::fcntl(fds[0], F_SETFD, FD_CLOEXEC) == 0 && ::fcntl(fds[1], F_SETFD, FD_CLOEXEC) == 0) {
        return true;
    }
    ::close(fds[0]);
    ::close(fds[1]);
    return false;
#endif
}

void reap(pid_t child)
{
    while (::waitpid(child, nullptr, 0) < 0 && errno == EINTR) {
    }
}

[[noreturn]] void holdGroup(int readEnd, int fdLimit)
{
    if (::setpgid(0, 0) != 0 || ::dup2(readEnd, STDIN_FILENO) < 0) {
        _exit(1);
    }
#ifdef SYS_close_range
    if (::syscall(SYS_close_range, 1U, UINT_MAX, 0U) != 0)
#endif
    {
        for (int fd = 1; fd < fdLimit; ++fd) {
            ::close(fd);
        }
    }
    // Stay as the group anchor during graceful termination. EOF or SIGKILL
    // still guarantees teardown if the editor goes away.
    ::signal(SIGTERM, SIG_IGN);
    char byte;
    while (::read(STDIN_FILENO, &byte, 1) < 0 && errno == EINTR) {
    }
    // EOF also tears down the group if the editor exits without its cleanup.
    ::kill(0, SIGKILL);
    _exit(0);
}

} // namespace
#endif

PluginProcessGroup::~PluginProcessGroup()
{
    release();
}

bool PluginProcessGroup::prepare(QProcess &process, int stdoutFd)
{
#ifdef Q_OS_UNIX
    if (leader_ > 0) {
        return false;
    }
    const long fdLimit = ::sysconf(_SC_OPEN_MAX);
    int fds[2];
    if (fdLimit <= 0 || fdLimit > INT_MAX || !makeLifeline(fds)) {
        return false;
    }
    const pid_t leader = ::fork();
    if (leader == 0) {
        holdGroup(fds[0], static_cast<int>(fdLimit));
    }
    ::close(fds[0]);
    if (leader < 0) {
        ::close(fds[1]);
        return false;
    }
    if (::setpgid(leader, leader) != 0) {
        ::close(fds[1]);
        reap(leader);
        return false;
    }
    leader_ = leader;
    lifeline_ = fds[1];
    process.setChildProcessModifier([leader, stdoutFd, &process] {
        if (::setpgid(0, leader) != 0) {
            process.failChildProcessModifier("setpgid", errno);
        }
        if (stdoutFd >= 0 && ::dup2(stdoutFd, STDOUT_FILENO) < 0) {
            process.failChildProcessModifier("dup2 stdout", errno);
        }
    });
#else
    Q_UNUSED(process);
    Q_UNUSED(stdoutFd);
#endif
    return true;
}

bool PluginProcessGroup::signal()
{
#ifdef Q_OS_UNIX
    return leader_ > 0 && ::kill(-leader_, SIGKILL) == 0;
#else
    return false;
#endif
}

bool PluginProcessGroup::terminate()
{
#ifdef Q_OS_UNIX
    return leader_ > 0 && ::kill(-leader_, SIGTERM) == 0;
#else
    return false;
#endif
}

void PluginProcessGroup::release()
{
#ifdef Q_OS_UNIX
    if (leader_ > 0) {
        // Keep the leader unreaped until the signal is sent. Even if it has
        // exited, its PID still reserves the group number for this run.
        signal();
        ::close(lifeline_);
        reap(leader_);
        leader_ = -1;
        lifeline_ = -1;
    }
#endif
}

} // namespace vedit::app
