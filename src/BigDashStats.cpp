#include "Command.h"
#include "Errors.h"

#include <cstddef>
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

struct TreeStatistics
{
    std::size_t directories;
    std::size_t files;
    std::size_t bytes;
    std::size_t maximumDepth;

    TreeStatistics()
        : directories(0), files(0), bytes(0), maximumDepth(0)
    {
    }
};

void collectStatistics(const Node* node, std::size_t depth,
                       TreeStatistics& statistics)
{
    if (depth > statistics.maximumDepth)
    {
        statistics.maximumDepth = depth;
    }

    if (node->isDirectory())
    {
        ++statistics.directories;
        const Directory* directory = dynamic_cast<const Directory*>(node);
        const Directory::ChildMap& children = directory->getChildren();
        for (Directory::ChildMap::const_iterator it = children.begin();
             it != children.end(); ++it)
        {
            collectStatistics(it->second.get(), depth + 1, statistics);
        }
    }
    else
    {
        ++statistics.files;
        statistics.bytes += node->getSize();
    }
}

class BigDashStatsCommand : public Command
{
public:
    bool execute(const std::vector<CommandArgument>& arguments,
                 CommandContext& context) override
    {
        if (arguments.size() > 1)
        {
            throw ShellError("BigDashStats: too many arguments");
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
            throw ShellError("BigDashStats: " + display + ": " + pathReason(exception));
        }

        TreeStatistics statistics;
        collectStatistics(node, 0, statistics);
        context.output << "BigDash statistics for " << display << ":\n";
        context.output << "Directories: " << statistics.directories << '\n';
        context.output << "Files: " << statistics.files << '\n';
        context.output << "Total file bytes: " << statistics.bytes << '\n';
        context.output << "Maximum depth: " << statistics.maximumDepth << '\n';
        return false;
    }

    std::string description() const override
    {
        return "BigDash feature: count files, directories, bytes and tree depth";
    }
};
}

void registerBigDashStatsCommand(CommandMap& commands)
{
    commands["BigDashStats"].reset(new BigDashStatsCommand());
}
