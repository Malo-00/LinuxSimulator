#include "Command.h"
#include "Errors.h"

#include <sstream>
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

void throwMvCannotStat(const std::string& displayPath, const PathException& exception)
{
    throw ShellError("mv: cannot stat '" + displayPath + "': " + pathReason(exception));
}

void throwMvCannotMove(const std::string& sourceDisplay,
                       const std::string& destinationDisplay,
                       const PathException& exception)
{
    throw ShellError("mv: cannot move '" + sourceDisplay + "' to '" +
                     destinationDisplay + "': " + pathReason(exception));
}

bool isOption(const std::string& word)
{
    return word.size() > 1 && word[0] == '-';
}

std::string joinDisplayPath(const std::string& directory, const std::string& name)
{
    std::string clean = directory;
    while (clean.size() > 1 && clean[clean.size() - 1] == '/')
    {
        clean.erase(clean.size() - 1);
    }

    if (clean.empty() || clean == ".")
    {
        return name;
    }
    if (clean == "/")
    {
        return "/" + name;
    }
    return clean + "/" + name;
}

class MvCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        bool verbose = false;
        std::size_t index = 0;

        while (index < arguments.size() && isOption(arguments[index].value))
        {
            const std::string& option = arguments[index].value;
            for (std::size_t i = 1; i < option.size(); ++i)
            {
                if (option[i] == 'v')
                {
                    verbose = true;
                }
                else
                {
                    throw ShellError(std::string("mv: invalid option -- '") +
                                     option[i] + "'");
                }
            }
            ++index;
        }

        const std::size_t pathCount = arguments.size() - index;
        if (pathCount == 0)
        {
            throw ShellError("mv: missing file operand");
        }
        if (pathCount == 1)
        {
            throw ShellError("mv: missing destination file operand after '" +
                             arguments[index].display + "'");
        }
        if (pathCount > 2)
        {
            throw ShellError("mv: too many arguments");
        }

        const CommandArgument& sourceArgument = arguments[index];
        const CommandArgument& destinationArgument = arguments[index + 1];
        const std::string sourcePath = sourceArgument.value;
        const std::string destinationPath = destinationArgument.value;
        const std::string sourceDisplay = sourceArgument.display;
        const std::string destinationInputDisplay = destinationArgument.display;

        const std::string sourceNameFromPath = FileSystem::lastComponent(sourcePath);
        Node* sourceNode = nullptr;
        Directory* sourceParent = nullptr;
        std::string sourceName;
        try
        {
            sourceNode = context.fileSystem.resolve(sourcePath);
        }
        catch (const PathException& exception)
        {
            throwMvCannotStat(sourceDisplay, exception);
        }

        if (sourceNameFromPath.empty() || sourceNameFromPath == "." ||
            sourceNameFromPath == "..")
        {
            throw ShellError("mv: cannot move '" + sourceDisplay + "' to '" +
                             destinationInputDisplay +
                             "': Device or resource busy");
        }

        try
        {
            sourceParent = context.fileSystem.resolveDirectory(
                FileSystem::parentPath(sourcePath));
            sourceName = context.fileSystem.getEntryName(sourceParent, sourceNode);
            if (sourceName.empty())
            {
                throw PathException(PathErrorKind::NoSuchFile, sourcePath);
            }
        }
        catch (const PathException& exception)
        {
            throwMvCannotStat(sourceDisplay, exception);
        }

        Directory* destinationParent = nullptr;
        std::string destinationName;
        std::string destinationDisplay;
        Node* existingTarget = nullptr;

        try
        {
            Node* destinationNode = context.fileSystem.resolve(destinationPath);
            Directory* destinationDirectory = dynamic_cast<Directory*>(destinationNode);

            if (destinationDirectory != nullptr)
            {
                destinationParent = destinationDirectory;
                destinationName = sourceName;
                destinationDisplay = joinDisplayPath(destinationInputDisplay, sourceName);
                std::shared_ptr<Node> target = destinationParent->findChild(destinationName);
                existingTarget = target.get();
            }
            else
            {
                destinationParent = destinationNode->getParent();
                destinationName = context.fileSystem.getEntryName(destinationParent,
                                                                     destinationNode);
                destinationDisplay = destinationInputDisplay;
                existingTarget = destinationNode;
            }
        }
        catch (const PathException& destinationException)
        {
            try
            {
                destinationParent = context.fileSystem.resolveDirectory(
                    FileSystem::parentPath(destinationPath));
                destinationName = FileSystem::lastComponent(destinationPath);
                destinationDisplay = destinationInputDisplay;
                if (destinationName.empty())
                {
                    throw PathException(PathErrorKind::NoSuchFile, destinationPath);
                }
                std::shared_ptr<Node> target = destinationParent->findChild(destinationName);
                existingTarget = target.get();
            }
            catch (const PathException& parentException)
            {
                (void)destinationException;
                throwMvCannotMove(sourceDisplay, destinationInputDisplay, parentException);
            }
        }

        if (destinationParent == nullptr || destinationName.empty())
        {
            throw ShellError("mv: cannot move '" + sourceDisplay + "' to '" +
                             destinationInputDisplay + "': No such file or directory");
        }

        if (existingTarget == sourceNode)
        {
            throw ShellError("mv: '" + sourceDisplay + "' and '" +
                             destinationDisplay + "' are the same file");
        }

        if (sourceNode->isDirectory() &&
            context.fileSystem.isSameOrDescendant(destinationParent, sourceNode))
        {
            throw ShellError("mv: cannot move '" + sourceDisplay +
                             "' to a subdirectory of itself, '" +
                             destinationDisplay + "'");
        }

        if (existingTarget != nullptr)
        {
            if (sourceNode->isDirectory() && !existingTarget->isDirectory())
            {
                throw ShellError("mv: cannot overwrite non-directory '" +
                                 destinationDisplay + "' with directory '" +
                                 sourceDisplay + "'");
            }
            if (!sourceNode->isDirectory() && existingTarget->isDirectory())
            {
                throw ShellError("mv: cannot overwrite directory '" +
                                 destinationDisplay + "' with non-directory");
            }
            if (sourceNode->isDirectory() && existingTarget->isDirectory())
            {
                throw ShellError("mv: cannot move '" + sourceDisplay + "' to '" +
                                 destinationDisplay + "': Directory not empty");
            }
        }

        std::shared_ptr<Node> movingNode = sourceParent->removeChild(sourceName);
        if (!movingNode)
        {
            throw ShellError("mv: cannot stat '" + sourceDisplay +
                             "': No such file or directory");
        }

        if (existingTarget != nullptr)
        {
            destinationParent->removeChild(destinationName);
        }

        if (!destinationParent->addChild(destinationName, movingNode))
        {
            // Restore the source if an unexpected insertion failure occurs.
            sourceParent->addChild(sourceName, movingNode);
            throw ShellError("mv: cannot move '" + sourceDisplay + "' to '" +
                             destinationDisplay + "': No such file or directory");
        }

        if (verbose)
        {
            context.output << "renamed '" << sourceDisplay << "' -> '"
                           << destinationDisplay << "'\n";
        }
        return false;
    }

    std::string description() const override
    {
        return "move or rename one file or directory; -v reports the result";
    }
};

class NanoCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        if (arguments.empty())
        {
            throw ShellError("nano: missing file operand");
        }
        if (arguments.size() > 1)
        {
            throw ShellError("nano: too many arguments");
        }

        const std::string path = arguments[0].value;
        const std::string display = arguments[0].display;
        Node* existingNode = nullptr;
        Directory* parent = nullptr;
        std::string name;
        File* existingFile = nullptr;

        try
        {
            existingNode = context.fileSystem.resolve(path);
            if (existingNode->isDirectory())
            {
                throw ShellError("nano: " + display + ": Is a directory");
            }
            existingFile = dynamic_cast<File*>(existingNode);
            parent = existingNode->getParent();
            name = context.fileSystem.getEntryName(parent, existingNode);
        }
        catch (const PathException& exception)
        {
            if (exception.kind() == PathErrorKind::NotDirectory)
            {
                throw ShellError("nano: " + display + ": Not a directory");
            }

            try
            {
                parent = context.fileSystem.resolveDirectory(FileSystem::parentPath(path));
                name = FileSystem::lastComponent(path);
            }
            catch (const PathException& parentException)
            {
                throw ShellError("nano: " + display + ": " + pathReason(parentException));
            }
        }

        if (parent == nullptr || name.empty())
        {
            throw ShellError("nano: " + display + ": Is a directory");
        }

        std::string appendedText;
        std::string line;
        bool save = false;
        while (std::getline(context.input, line))
        {
            if (line == ":wq")
            {
                save = true;
                break;
            }
            if (line == ":q")
            {
                break;
            }
            appendedText += line + "\n";
        }

        if (!save)
        {
            return false;
        }

        if (existingFile != nullptr)
        {
            existingFile->appendContent(appendedText);
        }
        else
        {
            std::shared_ptr<File> created = std::make_shared<File>(appendedText, parent);
            if (!parent->addChild(name, created))
            {
                throw ShellError("nano: " + display + ": No such file or directory");
            }
            existingFile = created.get();
        }

        context.output << "[nano] saved '" << display << "' ("
                       << existingFile->getSize() << " bytes)\n";
        return false;
    }

    std::string description() const override
    {
        return "append lines to a text file; :wq saves and :q discards";
    }
};

class ExitCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        (void)context;
        if (!arguments.empty())
        {
            throw ShellError("exit: too many arguments");
        }
        return true;
    }

    std::string description() const override
    {
        return "exit the simulator";
    }
};
}

void registerFileCommands(CommandMap& commands)
{
    commands["mv"].reset(new MvCommand());
    commands["nano"].reset(new NanoCommand());
    commands["exit"].reset(new ExitCommand());
}
