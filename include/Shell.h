#ifndef LINUX_SIMULATOR_SHELL_H
#define LINUX_SIMULATOR_SHELL_H

#include "Command.h"

#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

class Shell
{
public:
    Shell(std::istream& input, std::ostream& output, std::ostream& error);
    void run();

private:
    FileSystem fileSystem_;
    std::istream& input_;
    std::ostream& output_;
    std::ostream& error_;
    CommandMap commands_;

    static std::vector<std::string> splitLine(const std::string& line);
    std::vector<CommandArgument> expandArguments(const std::vector<std::string>& words) const;
};

#endif
