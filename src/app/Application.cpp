#include "app/Application.hpp"

#include "app/CommandLine.hpp"
#include "app/InstanceManager.hpp"
#include "config/Config.hpp"
#include "consumer/Consumer.hpp"
#include "gui/Gui.hpp"
#include "ipc/FrameRingBuffer.hpp"
#include "producer/Producer.hpp"
#include "terminal/TerminalProcess.hpp"

#include "utils/Logger.hpp"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <exception>
#include <fcntl.h>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace HyprLarp::App {
namespace {

using namespace std::chrono_literals;
constexpr char COMPONENT[] = "Application";

void redirect(int target, const char* path, int flags) {
    const int fd = open(path, flags, 0600);
    if (fd >= 0 && fd != target) {
        dup2(fd, target);
        close(fd);
    }
}

bool waitForProducer(pid_t child, ino_t previousInode) {
    const auto deadline = std::chrono::steady_clock::now() + 10s;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto result = waitpid(child, nullptr, WNOHANG);
        if (result == child || (result < 0 && errno != EINTR))
            break;
        if (auto ring = IPC::FrameRingBuffer::open(); ring && ring.inode() != previousInode)
            return true;
        std::this_thread::sleep_for(100ms);
    }
    return false;
}

int startPlayback(const InstanceManager& instance) {
    if (instance.isFirstInstance()) {
        const auto previousInode = IPC::FrameRingBuffer::open().inode();
        const pid_t child = fork();
        if (child < 0) {
            Utils::Logger::error(COMPONENT, "Could not fork the producer");
            return 1;
        }
        if (child == 0) {
            // The first terminal's Ctrl+C must not stop playback in other terminals.
            if (setsid() == -1)
                _exit(1);
            redirect(STDIN_FILENO, "/dev/null", O_RDONLY);
            // Keep stdout's terminal descriptor for the startup geometry query.
            redirect(STDERR_FILENO, "/tmp/hyprlarp_producer.log",
                     O_CREAT | O_WRONLY | O_TRUNC | O_NOFOLLOW);
            _exit(Producer::run() == 0 ? 0 : 1);
        }
        if (!waitForProducer(child, previousInode)) {
            Utils::Logger::error(COMPONENT,
                                 "Producer did not become ready; check /tmp/hyprlarp_producer.log");
            return 1;
        }
        std::signal(SIGCHLD, SIG_IGN);
    }
    return Consumer::run();
}

} // namespace

int Application::run(int argc, char* argv[]) const {
    const auto mode = parseCommandLine(argc, argv);
    if (mode == Mode::help) {
        printHelp();
        return 0;
    }
    if (mode == Mode::invalid) {
        Utils::Logger::error(COMPONENT, "Unknown option: " + std::string(argv[1]));
        printHelp();
        return 2;
    }
    try {
        if (mode == Mode::settings)
            return GUI::run(argc, argv);
        if (Terminal::isTerminalKitty() < 0) {
            Utils::Logger::error(COMPONENT, "Playback requires Kitty");
            return 1;
        }

        const InstanceManager instance;
        if (mode == Mode::producer) {
            if (!instance.isFirstInstance()) {
                Utils::Logger::error(COMPONENT,
                                     "Another HyprLarp instance already owns the producer lock");
                return 1;
            }
            return Producer::run() == 0 ? 0 : 1;
        }
        Config::loadConfig();
        return startPlayback(instance);
    } catch (const std::exception& error) {
        Utils::Logger::error(COMPONENT, error.what());
        return 1;
    }
}

} // namespace HyprLarp::App
