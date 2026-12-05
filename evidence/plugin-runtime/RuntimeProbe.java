import java.nio.file.Files;
import java.nio.file.Path;

public final class RuntimeProbe {
    public static void main(String[] args) throws Exception {
        System.out.println("MAPS java pid=" + ProcessHandle.current().pid()
            + " java.home=" + System.getProperty("java.home"));
        try (var rows = Files.lines(Path.of("/proc/self/maps"))) {
            rows.filter(row -> row.contains("ld-linux") || row.contains("libc.so") || row.contains("libjvm.so"))
                .forEach(System.out::println);
        }
        var helper = System.getenv("VEDIT_PLUGIN_EXEC");
        var child = new ProcessBuilder(helper, "--", args[0], "java-grandchild").inheritIO().start();
        System.exit(child.waitFor());
    }
}
