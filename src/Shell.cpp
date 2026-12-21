#include "Shell.h"
#include "Errors.h"

#include <sstream>

Shell::Shell(std::istream& input, std::ostream& output, std::ostream& error)
    : input_(input), output_(output), error_(error)
{
    registerCommands(commands_);
}

std::vector<std::string> Shell::splitLine(const std::string& line)
{
    std::vector<std::string> words;
    std::istringstream input(line);
    std::string word;

    while (input >> word)
    {
        words.push_back(word);
    }
    return words;
}

std::vector<CommandArgument> Shell::expandArguments(
    const std::vector<std::string>& words) const
{
    std::vector<CommandArgument> result;

    for (std::size_t i = 1; i < words.size(); ++i)
    {
        const std::string original = words[i];
        std::string expanded = original;

        if (expanded == "~")
        {
            expanded = "/home/ali";
        }
        else if (expanded.size() >= 2 && expanded[0] == '~' && expanded[1] == '/')
        {
            expanded = "/home/ali" + expanded.substr(1);
        }

        if (expanded.size() > 1 && expanded[0] == '-')
        {
            CommandArgument argument;
            argument.value = expanded;
            argument.display = original;
            result.push_back(argument);
            continue;
        }

        if (FileSystem::hasWildcard(expanded))
        {
            const std::vector<std::string> matches = fileSystem_.expandWildcard(expanded);
            if (!matches.empty())
            {
                for (std::size_t j = 0; j < matches.size(); ++j)
                {
                    CommandArgument argument;
                    argument.value = matches[j];
                    argument.display = matches[j];
                    result.push_back(argument);
                }
                continue;
            }
        }

        CommandArgument argument;
        argument.value = expanded;
        argument.display = original;
        result.push_back(argument);
    }

    return result;
}

void Shell::run()
{
    while (true)
    {
        output_ << "ali@linux-sim:" << fileSystem_.getPromptPath() << "$ ";
        output_.flush();

        std::string line;
        if (!std::getline(input_, line))
        {
            break;
        }

        const std::vector<std::string> words = splitLine(line);
        if (words.empty())
        {
            if (input_.eof())
            {
                break;
            }
            continue;
        }

        CommandMap::iterator commandIt = commands_.find(words[0]);
        if (commandIt == commands_.end())
        {
            error_ << "bash: " << words[0] << ": command not found\n";
            if (input_.eof())
            {
                break;
            }
            continue;
        }

        const std::vector<CommandArgument> arguments = expandArguments(words);
        CommandContext context = {fileSystem_, input_, output_, error_};
        try
        {
            const bool shouldExit = commandIt->second->execute(arguments, context);
            if (shouldExit)
            {
                break;
            }
        }
        catch (const ShellError& exception)
        {
            error_ << exception.what() << '\n';
        }
        catch (const std::exception& exception)
        {
            // Unexpected standard exceptions are also contained by the shell;
            // a malformed command must never terminate the simulator.
            error_ << words[0] << ": " << exception.what() << '\n';
        }

        // nano may consume the stream all the way to EOF. In that case the
        // shell must not print one extra prompt after the editor returns.
        if (input_.eof())
        {
            break;
        }
    }
}
