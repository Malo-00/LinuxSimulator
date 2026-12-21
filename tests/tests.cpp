#include "Shell.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct TestResult
{
    std::string name;
    bool passed;
    std::string details;
};

struct RunResult
{
    std::string output;
    std::string error;
};

RunResult runScript(const std::string& script)
{
    std::istringstream input(script);
    std::ostringstream output;
    std::ostringstream error;

    Shell shell(input, output, error);
    shell.run();

    RunResult result;
    result.output = output.str();
    result.error = error.str();
    return result;
}

bool contains(const std::string& text, const std::string& expected)
{
    return text.find(expected) != std::string::npos;
}

bool notContains(const std::string& text, const std::string& unexpected)
{
    return text.find(unexpected) == std::string::npos;
}

void addResult(std::vector<TestResult>& results, const std::string& name,
               bool passed, const std::string& details = std::string())
{
    TestResult result;
    result.name = name;
    result.passed = passed;
    result.details = details;
    results.push_back(result);
}

int main()
{
    std::vector<TestResult> results;
    RunResult run;

    // 1. Initial working directory and pwd.
    run = runScript("pwd\nexit\n");
    addResult(results, "initial pwd", contains(run.output, "/home/ali\n") && run.error.empty());

    // 2. Default listing hides dot-files and is sorted.
    run = runScript("ls\nexit\n");
    addResult(results, "default ls", contains(run.output, "Desktop\nDocuments\nDownloads\nPictures\nlab\n") &&
              notContains(run.output, ".bashrc"));

    // 3. -a includes dot and dot-dot before hidden entries.
    run = runScript("ls -a\nexit\n");
    addResult(results, "ls -a", contains(run.output, ".\n..\n.bashrc\nDesktop\n"));

    // 4. Long listing prints type and six-character right-aligned size.
    run = runScript("ls -l Documents\nexit\n");
    addResult(results, "ls -l sizes", contains(run.output, "-     29 main.cpp\n") &&
              contains(run.output, "-     21 notes.txt\n") &&
              contains(run.output, "-     58 students.csv\n"));

    // 5. Relative navigation.
    run = runScript("cd Documents\npwd\ncd ..\npwd\nexit\n");
    addResult(results, "relative cd", contains(run.output, "/home/ali/Documents\n") &&
              contains(run.output, "/home/ali\n"));

    // 6. Absolute navigation and root-parent behavior.
    run = runScript("cd /\npwd\ncd ..\npwd\nexit\n");
    addResult(results, "absolute cd and root parent", contains(run.output, "ali@linux-sim:/$ /\n") &&
              contains(run.output, "ali@linux-sim:/$ /\n"));

    // 7. File classification priority.
    run = runScript("file Documents Documents/main.cpp Documents/notes.txt lab/a.txt\nexit\n");
    addResult(results, "file classification", contains(run.output, "Documents: directory\n") &&
              contains(run.output, "Documents/main.cpp: C++ source, ASCII text\n") &&
              contains(run.output, "Documents/notes.txt: ASCII text\n") &&
              contains(run.output, "lab/a.txt: empty\n"));

    // 8. Wildcard star expansion.
    run = runScript("cd lab\nls *.txt\nexit\n");
    addResult(results, "wildcard star", contains(run.output, "Zed.txt\na.txt\nb.txt\nname01.txt\nnotes.txt\n"));

    // 9. Wildcard character classes.
    run = runScript("cd lab\nls [abc][defg]??.py\nexit\n");
    addResult(results, "wildcard character classes", contains(run.output, "ad12.py\nbg9x.py\n"));

    // 10. Hidden files only match a dot-leading pattern.
    run = runScript("cd lab\nls .*\nexit\n");
    addResult(results, "wildcard hidden names", contains(run.output, ".hidden\n") &&
              notContains(run.output, "Zed.txt\n"));

    // 11. An unmatched wildcard is passed unchanged to the command.
    run = runScript("cd lab\nls *.xyz\nexit\n");
    addResult(results, "unmatched wildcard", contains(run.error,
              "ls: cannot access '*.xyz': No such file or directory\n"));

    // 12. cd rejects a file as a directory.
    run = runScript("cd Documents/notes.txt\nexit\n");
    addResult(results, "cd not a directory", contains(run.error,
              "cd: Documents/notes.txt: Not a directory\n"));

    // 13. A failed ls with multiple paths prints no partial listing.
    run = runScript("ls Documents/notes.txt missing\nexit\n");
    addResult(results, "ls validates all paths first", notContains(run.output, "Documents/notes.txt\n") &&
              contains(run.error, "ls: cannot access 'missing': No such file or directory\n"));

    // 14. Move one file into a directory and report it with -v.
    run = runScript("mv -v Documents/notes.txt lab\nls -l lab/notes.txt\nexit\n");
    addResult(results, "mv into directory with verbose", contains(run.output,
              "renamed 'Documents/notes.txt' -> 'lab/notes.txt'\n") &&
              contains(run.output, "-     21 lab/notes.txt\n"));

    // 15. Rename a file.
    run = runScript("mv lab/a.txt lab/renamed.txt\nfile lab/renamed.txt\nexit\n");
    addResult(results, "mv rename", contains(run.output, "lab/renamed.txt: empty\n") &&
              notContains(run.error, "cannot stat"));

    // 16. Existing file target is overwritten without asking.
    run = runScript("mv Documents/main.cpp Documents/notes.txt\nls -l Documents/notes.txt\nexit\n");
    addResult(results, "mv overwrite without prompt", contains(run.output, "-     29 Documents/notes.txt\n") &&
              run.error.empty());

    // 17. Missing source uses the documented cannot-stat error.
    run = runScript("mv missing.txt lab\nexit\n");
    addResult(results, "mv missing source", contains(run.error,
              "mv: cannot stat 'missing.txt': No such file or directory\n"));

    // 18. mv requires both a source and a destination.
    run = runScript("mv Documents/notes.txt\nexit\n");
    addResult(results, "mv missing destination", contains(run.error,
              "mv: missing destination file operand after 'Documents/notes.txt'\n"));

    // 19. Root cannot be moved.
    run = runScript("mv / Documents\nexit\n");
    addResult(results, "mv root is busy", contains(run.error,
              "mv: cannot move '/' to 'Documents': Device or resource busy\n"));

    // 20. A directory cannot be moved into itself or one of its descendants.
    run = runScript("mv lab lab/src/new-place\nexit\n");
    addResult(results, "mv prevents directory self-nesting", contains(run.error,
              "mv: cannot move 'lab' to a subdirectory of itself, 'lab/src/new-place'\n"));

    // 21. nano appends complete lines and reports the final byte count.
    run = runScript("nano fresh.txt\nHello\nWorld\n:wq\nfile fresh.txt\nexit\n");
    addResult(results, "nano creates and saves", contains(run.output,
              "[nano] saved 'fresh.txt' (12 bytes)\n") &&
              contains(run.output, "fresh.txt: ASCII text\n"));

    // 22. :q leaves a new file uncreated.
    run = runScript("nano canceled.txt\nnot saved\n:q\nfile canceled.txt\nexit\n");
    addResult(results, "nano quit without saving", notContains(run.output, "[nano] saved") &&
              contains(run.error, "file: cannot open 'canceled.txt' (No such file or directory)\n"));

    // 23. Unknown commands are reported on stderr and the shell continues.
    run = runScript("unknown-command\npwd\nexit\n");
    addResult(results, "unknown command and continue", contains(run.error,
              "bash: unknown-command: command not found\n") &&
              contains(run.output, "/home/ali\n"));

    // 24. A file cannot be used as an intermediate component, even before .. .
    run = runScript("cd Documents/main.cpp/..\nexit\n");
    addResult(results, "file intermediate component", contains(run.error,
              "cd: Documents/main.cpp/..: Not a directory\n"));

    // 25. BigDashTree is the optional second creative feature.
    run = runScript("cd lab\nBigDashTree\nexit\n");
    addResult(results, "BigDashTree bonus feature", contains(run.output,
              "./\n|-- .hidden (0 B)\n") && contains(run.output, "\\-- src/\n"));

    // 26. BigDashStats is the required creative feature.
    run = runScript("cd lab\nBigDashStats\nexit\n");
    addResult(results, "BigDashStats creative feature", contains(run.output,
              "BigDash statistics for .:\nDirectories: 2\nFiles: 12\nTotal file bytes: 0\nMaximum depth: 2\n"));

    // 27. The prompt uses ~/ for descendants of the home directory.
    run = runScript("cd Documents\nexit\n");
    addResult(results, "prompt home abbreviation", contains(run.output,
              "ali@linux-sim:~/Documents$ "));

    // 28. Exact errors for file and invalid option cases.
    run = runScript("file missing\nls -lx\nexit\n");
    addResult(results, "file error and invalid option", contains(run.error,
              "file: cannot open 'missing' (No such file or directory)\n") &&
              contains(run.error, "ls: invalid option -- 'x'\n"));

    // 29. Listing several paths prints files first, then titled directories.
    run = runScript("ls -l lab/src /etc/hosts\nexit\n");
    addResult(results, "ls multiple paths ordering", contains(run.output,
              "-     20 /etc/hosts\n\nlab/src:\n-      0 x.py\n"));

    // 30. A missing destination parent is reported without modifying the source.
    run = runScript("mv Documents/notes.txt no-such-folder/new.txt\nfile Documents/notes.txt\nexit\n");
    addResult(results, "mv invalid destination parent", contains(run.error,
              "mv: cannot move 'Documents/notes.txt' to 'no-such-folder/new.txt': No such file or directory\n") &&
              contains(run.output, "Documents/notes.txt: ASCII text\n"));

    // 31. The same file cannot be moved onto itself.
    run = runScript("mv Documents/notes.txt ./Documents/notes.txt\nexit\n");
    addResult(results, "mv same file", contains(run.error,
              "mv: 'Documents/notes.txt' and './Documents/notes.txt' are the same file\n"));

    // 32. A file cannot replace an existing directory.
    run = runScript("mv lab/main.cpp lab/main_backup.cpp\nmv lab/src lab/main.cpp\nmv Documents/main.cpp lab\nexit\n");
    addResult(results, "mv file cannot overwrite directory", contains(run.error,
              "mv: cannot overwrite directory 'lab/main.cpp' with non-directory\n"));

    // 33. A directory cannot replace an existing file.
    run = runScript("mv Documents lab/a.txt\nexit\n");
    addResult(results, "mv directory cannot overwrite file", contains(run.error,
              "mv: cannot overwrite non-directory 'lab/a.txt' with directory 'Documents'\n"));

    // 34. nano appends to an existing file rather than replacing its content.
    run = runScript("nano Documents/notes.txt\nline 4\n:wq\nls -l Documents/notes.txt\nexit\n");
    addResult(results, "nano appends to existing file", contains(run.output,
              "[nano] saved 'Documents/notes.txt' (28 bytes)\n") &&
              contains(run.output, "-     28 Documents/notes.txt\n"));

    // 35. exit with an argument reports an error and does not terminate.
    run = runScript("exit now\npwd\nexit\n");
    addResult(results, "exit rejects arguments", contains(run.error,
              "exit: too many arguments\n") && contains(run.output, "/home/ali\n"));

    // 36. Stats over Documents counts the selected directory and file bytes.
    run = runScript("BigDashStats Documents\nexit\n");
    addResult(results, "BigDashStats directory totals", contains(run.output,
              "Directories: 1\nFiles: 3\nTotal file bytes: 108\nMaximum depth: 1\n"));

    // 37. Question-mark wildcard matches exactly one character.
    run = runScript("cd lab\nls name??.*\nexit\n");
    addResult(results, "wildcard question mark", contains(run.output,
              "name01.txt\nname02.py\nnameab.py\n"));

    // 38. Negated character classes exclude the listed first character.
    run = runScript("cd lab\nls [!a]*\nexit\n");
    addResult(results, "wildcard negated character class", contains(run.output,
              "Zed.txt\nb.txt\nbg9x.py\n") && notContains(run.output, "a.txt\n") &&
              notContains(run.output, "ad12.py\n"));

    // 39. Moving the current directory updates its parent relationship and pwd.
    run = runScript("cd Documents\nmv ../Documents ../Pictures\npwd\ncd ..\npwd\nexit\n");
    addResult(results, "mv preserves current directory after move", contains(run.output,
              "/home/ali/Pictures/Documents\n") &&
              contains(run.output, "/home/ali/Pictures\n") && run.error.empty());

    // 40. A source path that crosses through a file is rejected as Not a directory.
    run = runScript("mv Documents/main.cpp/child new-name\nexit\n");
    addResult(results, "mv rejects file as intermediate path", contains(run.error,
              "mv: cannot stat 'Documents/main.cpp/child': Not a directory\n"));

    // 41. Wildcard expansion preserves an explicit "./" path prefix.
    run = runScript("cd lab\nls ./*.txt\nexit\n");
    addResult(results, "wildcard preserves explicit relative prefix", contains(run.output,
              "./Zed.txt\n./a.txt\n./b.txt\n./name01.txt\n./notes.txt\n"));

    std::size_t passed = 0;
    for (std::size_t i = 0; i < results.size(); ++i)
    {
        std::cout << (results[i].passed ? "[PASS] " : "[FAIL] ")
                  << results[i].name;
        if (!results[i].details.empty())
        {
            std::cout << " - " << results[i].details;
        }
        std::cout << '\n';
        if (results[i].passed)
        {
            ++passed;
        }
    }

    std::cout << "\n" << passed << "/" << results.size() << " tests passed.\n";
    return passed == results.size() ? 0 : 1;
}
