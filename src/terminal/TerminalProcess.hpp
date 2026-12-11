#pragma once

#include <sys/types.h>

namespace HyprLarp::Terminal {

pid_t findTerminalPid(); // -1 if no known terminal ancestor exists
int isTerminalKitty();   // 1 if Kitty is an ancestor, -1 otherwise
int isPidTerminal(pid_t pid);

} // namespace HyprLarp::Terminal
