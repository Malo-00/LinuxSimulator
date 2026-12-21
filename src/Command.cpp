#include "Command.h"

Command::~Command()
{
}

void registerCommands(CommandMap& commands)
{
    registerBasicCommands(commands);
    registerFileCommands(commands);
    registerBigDashStatsCommand(commands);
    registerBigDashTreeCommand(commands);
}
