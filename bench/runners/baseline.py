"""The usual way an agent reads code: grep for a name, then open every file that matched, whole."""

import os
import subprocess
import time

SKIPPED_DIRS = ("build", ".git", "node_modules", ".build", "DerivedData")
SOURCE_SUFFIXES = (".c", ".cc", ".cpp", ".h", ".hpp", ".m", ".mm", ".swift", ".py", ".java", ".kt", ".go", ".rs", ".js",
                   ".ts", ".rb", ".lua", ".sh", ".md")


def run_baseline(root, task):
    """Returns (chars the agent reads, tool calls, seconds) for one task done with grep and whole-file reads."""
    started = time.perf_counter()
    listing, files = _find_files(root, task)
    chars = len(listing) + sum(_read_size(path) for path in files)
    is_map = not task.get("grep") and not task.get("read")
    searches = len(task.get("grep", [])) + (1 if is_map else 0)
    elapsed = time.perf_counter() - started

    return chars, searches + len(files), elapsed


def _find_files(root, task):
    """A grep per name, the named files, or a listing of the folder for a map; every file found is read once."""
    folder = os.path.join(root, task["path"])
    patterns = task.get("grep", [])

    if task.get("read"):
        return "", [os.path.join(folder, name) for name in task["read"]]
    if not patterns:
        files = _list_sources(folder)

        return "\n".join(files), files

    output = ""

    for pattern in patterns:
        command = ["/usr/bin/grep", "-rlIF", *[f"--exclude-dir={name}" for name in SKIPPED_DIRS], pattern, folder]
        output += subprocess.run(command, capture_output=True, text=True, check=False).stdout

    return output, sorted(set(output.splitlines()))


def _list_sources(folder):
    found = []

    for current, dirs, names in os.walk(folder):
        dirs[:] = [name for name in dirs if name not in SKIPPED_DIRS]
        found += [os.path.join(current, name) for name in names if name.endswith(SOURCE_SUFFIXES)]

    return sorted(found)


def _read_size(path):
    with open(path, encoding="utf-8", errors="replace") as handle:
        return len(handle.read())
