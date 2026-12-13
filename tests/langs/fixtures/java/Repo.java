package demo;

import java.util.List;

public interface Repo {
    List<String> all();
}

public record User(String name, int age) {
    public String label() {
        return name + age;
    }
}

public enum Level {
    LOW, HIGH
}

public class FileRepo implements Repo {
    private final String path;

    public FileRepo(String path) {
        this.path = path;
    }

    @Override
    public List<String> all() {
        return List.of(path);
    }
}
