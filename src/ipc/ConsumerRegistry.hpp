#pragma once

#include <sys/types.h>

namespace HyprLarp::IPC {

bool registerConsumer(pid_t pid);
bool unregisterConsumer(pid_t pid);
bool checkConsumerState();

} // namespace HyprLarp::IPC
