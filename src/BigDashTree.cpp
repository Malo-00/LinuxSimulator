#include "Command.h"
#include "Errors.h"

#include <string>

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

void printTreeNode(std::ostream& output, const Node* node,
                   const std::string& name, const std::string& prefix,
                   bool isLast)
{
    output << prefix << (isLast ? "\\-- " : "|-- ") << name;
    const Directory* directory = dynamic_cast<const Directory*>(node);
    if (directory != nullptr)
    {
        output << "/\n";
        const Directory::ChildMap& children = directory->getChildren();
        std::size_t index = 0;
        for (Directory::ChildMap::const_iterator it = children.begin();
             it != children.end(); ++it, ++index)
        {
            const bool childIsLast = index + 1 == children.size();
            const std::string childPrefix = prefix + (isLast ? "    " : "|   ");
            printTreeNode(output, it->second.get(), it->first, childPrefix, childIsLast);
        }
    }
    else
    {
        output << " (" << node->getSize() << " B)\n";
    }
}

class BigDashTreeCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        if (arguments.size() > 1)
        {
            throw ShellError("BigDashTree: too many arguments");
        }

        const std::string path = arguments.empty() ? "." : arguments[0].value;
        const std::string display = arguments.empty() ? "." : arguments[0].display;
        Node* node = nullptr;
        try
        {
            node = context.fileSystem.resolve(path);
        }
        catch (const PathException& exception)
        {
            throw ShellError("BigDashTree: " + display + ": " + pathReason(exception));
        }

        const Directory* directory = dynamic_cast<const Directory*>(node);
        if (directory == nullptr)
        {
            context.output << display << " (" << node->getSize() << " B)\n";
            return false;
        }

        context.output << display << "/\n";
        const Directory::ChildMap& children = directory->getChildren();
        std::size_t index = 0;
        for (Directory::ChildMap::const_iterator it = children.begin();
             it != children.end(); ++it, ++index)
        {
            const bool isLast = index + 1 == children.size();
            printTreeNode(context.output, it->second.get(), it->first,
                          std::string(), isLast);
        }
        return false;
    }

    std::string description() const override
    {
        return "BigDash feature: display a directory tree, including hidden entries";
    }
};
}

void registerBigDashTreeCommand(CommandMap& commands)
{
    commands["BigDashTree"].reset(new BigDashTreeCommand());
}
