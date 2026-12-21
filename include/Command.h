#ifndef LINUX_SIMULATOR_COMMAND_H
#define LINUX_SIMULATOR_COMMAND_H

#include "FileSystem.h"

#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct CommandArgument
{
    std::string value;
    std::string display;
};

struct CommandContext
{
    FileSystem& fileSystem;
    std::istream& input;
    std::ostream& output;
    std::ostream& error;
};

class Command
{
public:
    virtual ~Command();
    virtual bool execute(const std::vector<CommandArgument>& arguments,
                         CommandContext& context) = 0;
    virtual std::string description() const = 0;
};

typedef std::map<std::string, std::unique_ptr<Command> > CommandMap;

// Module registration functions; each module owns its command classes.
void registerBasicCommands(CommandMap& commands);
void registerFileCommands(CommandMap& commands);
void registerBigDashStatsCommand(CommandMap& commands);
void registerBigDashTreeCommand(CommandMap& commands);
void registerCommands(CommandMap& commands);

#endif
