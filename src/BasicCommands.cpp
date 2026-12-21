#include "Command.h"
#include "Errors.h"

#include <iomanip>
#include <vector>

namespace
{
std::string pathReason(const PathException& exception)
{
    if (exception.kind() == PathErrorKind::NoSuchFile)
    {
        return "No such file or directory";
    }
    return "Not a directory";
}

void throwPathError(const std::string& command, const std::string& displayPath,
                    const PathException& exception)
{
    throw ShellError(command + ": " + displayPath + ": " + pathReason(exception));
}

bool isOption(const std::string& word)
{
    return word.size() > 1 && word[0] == '-';
}

std::string typeCharacter(const Node* node)
{
    return node->isDirectory() ? "d" : "-";
}

void printLongEntry(std::ostream& output, const Node* node, const std::string& name)
{
    output << typeCharacter(node) << " " << std::setw(6) << node->getSize()
           << " " << name << '\n';
}

void printDirectoryEntries(std::ostream& output, const Directory* directory,
                           bool showHidden, bool longFormat)
{
    if (showHidden)
    {
        if (longFormat)
        {
            output << "d " << std::setw(6) << 4096 << " .\n";
            output << "d " << std::setw(6) << 4096 << " ..\n";
        }
        else
        {
            output << ".\n..\n";
        }
    }

    const Directory::ChildMap& children = directory->getChildren();
    for (Directory::ChildMap::const_iterator it = children.begin();
         it != children.end(); ++it)
    {
        const std::string& name = it->first;
        if (!showHidden && !name.empty() && name[0] == '.')
        {
            continue;
        }

        if (longFormat)
        {
            printLongEntry(output, it->second.get(), name);
        }
        else
        {
            output << name << '\n';
        }
    }
}

class PwdCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        if (!arguments.empty())
        {
            throw ShellError("pwd: too many arguments");
        }
        context.output << context.fileSystem.getCurrentAbsolutePath() << '\n';
        return false;
    }

    std::string description() const override
    {
        return "print the absolute path of the current directory";
    }
};

class CdCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        if (arguments.size() > 1)
        {
            throw ShellError("cd: too many arguments");
        }

        const std::string path = arguments.empty() ? "/home/ali" : arguments[0].value;
        const std::string display = arguments.empty() ? "~" : arguments[0].display;

        try
        {
            Directory* directory = context.fileSystem.resolveDirectory(path);
            context.fileSystem.changeCurrentDirectory(directory);
        }
        catch (const PathException& exception)
        {
            throwPathError("cd", display, exception);
        }
        return false;
    }

    std::string description() const override
    {
        return "change the current directory";
    }
};

class LsCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        bool longFormat = false;
        bool showHidden = false;
        std::size_t index = 0;

        while (index < arguments.size() && isOption(arguments[index].value))
        {
            const std::string& option = arguments[index].value;
            for (std::size_t i = 1; i < option.size(); ++i)
            {
                if (option[i] == 'l')
                {
                    longFormat = true;
                }
                else if (option[i] == 'a')
                {
                    showHidden = true;
                }
                else
                {
                    throw ShellError(std::string("ls: invalid option -- '") +
                                     option[i] + "'");
                }
            }
            ++index;
        }

        std::vector<CommandArgument> paths;
        for (; index < arguments.size(); ++index)
        {
            paths.push_back(arguments[index]);
        }

        struct Target
        {
            Node* node;
            std::string display;
        };

        std::vector<Target> files;
        std::vector<Target> directories;

        if (paths.empty())
        {
            Target target;
            target.node = context.fileSystem.getCurrentDirectory();
            target.display = std::string();
            directories.push_back(target);
        }
        else
        {
            // Resolve every path before printing anything, so one bad path
            // cannot leave partial output on the screen.
            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                try
                {
                    Node* node = context.fileSystem.resolve(paths[i].value);
                    Target target;
                    target.node = node;
                    target.display = paths[i].display;
                    if (node->isDirectory())
                    {
                        directories.push_back(target);
                    }
                    else
                    {
                        files.push_back(target);
                    }
                }
                catch (const PathException& exception)
                {
                    std::string message = "ls: cannot access '" + paths[i].display +
                                          "': " + pathReason(exception);
                    throw ShellError(message);
                }
            }
        }

        bool printedAnything = false;
        for (std::size_t i = 0; i < files.size(); ++i)
        {
            if (longFormat)
            {
                printLongEntry(context.output, files[i].node, files[i].display);
            }
            else
            {
                context.output << files[i].display << '\n';
            }
            printedAnything = true;
        }

        const bool multiplePaths = paths.size() > 1;
        for (std::size_t i = 0; i < directories.size(); ++i)
        {
            if (multiplePaths)
            {
                if (printedAnything)
                {
                    context.output << '\n';
                }
                context.output << directories[i].display << ":\n";
            }

            Directory* directory = dynamic_cast<Directory*>(directories[i].node);
            printDirectoryEntries(context.output, directory, showHidden, longFormat);
            printedAnything = true;
        }

        return false;
    }

    std::string description() const override
    {
        return "list files and directories";
    }
};

class FileCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        if (arguments.empty())
        {
            throw ShellError("file: missing operand");
        }

        struct Result
        {
            Node* node;
            std::string display;
            std::string type;
        };
        std::vector<Result> results;

        for (std::size_t i = 0; i < arguments.size(); ++i)
        {
            try
            {
                Node* node = context.fileSystem.resolve(arguments[i].value);
                Result result;
                result.node = node;
                result.display = arguments[i].display;

                if (node->isDirectory())
                {
                    result.type = "directory";
                }
                else if (node->getSize() == 0)
                {
                    result.type = "empty";
                }
                else
                {
                    const std::string name = FileSystem::lastComponent(arguments[i].value);
                    const bool cppSource =
                        (name.size() >= 4 && name.compare(name.size() - 4, 4, ".cpp") == 0) ||
                        (name.size() >= 2 && name.compare(name.size() - 2, 2, ".h") == 0);
                    result.type = cppSource ? "C++ source, ASCII text" : "ASCII text";
                }
                results.push_back(result);
            }
            catch (const PathException& exception)
            {
                throw ShellError("file: cannot open '" + arguments[i].display +
                                 "' (" + pathReason(exception) + ")");
            }
        }

        for (std::size_t i = 0; i < results.size(); ++i)
        {
            context.output << results[i].display << ": " << results[i].type << '\n';
        }
        return false;
    }

    std::string description() const override
    {
        return "determine whether each path is a directory or text file";
    }
};
}

void registerBasicCommands(CommandMap& commands)
{
    commands["pwd"].reset(new PwdCommand());
    commands["cd"].reset(new CdCommand());
    commands["ls"].reset(new LsCommand());
    commands["file"].reset(new FileCommand());
}
