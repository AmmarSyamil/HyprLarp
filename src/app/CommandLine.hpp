#pragma once

namespace HyprLarp::App {

enum class Mode { playback, settings, producer, help, invalid };

Mode parseCommandLine(int argc, char* argv[]);
void printHelp();

} // namespace HyprLarp::App
