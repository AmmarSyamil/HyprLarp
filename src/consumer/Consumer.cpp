#include "consumer/Consumer.hpp"

#include "geometry/Viewport.hpp"
#include "hyprland/HyprlandEvents.hpp"
#include "ipc/ConsumerRegistry.hpp"
#include "ipc/FrameRingBuffer.hpp"
#include "rendering/KittyRenderer.hpp"
#include "terminal/TerminalProcess.hpp"
#include "utils/Logger.hpp"

#include <chrono>
#include <csignal>
#include <exception>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <utility>
#include <vector>

namespace HyprLarp::Consumer {
namespace {

using namespace std::chrono_literals;
constexpr char COMPONENT[] = "Consumer";
volatile std::sig_atomic_t stopRequested = 0;
volatile std::sig_atomic_t resizeRequested = 0;

void handleSignal(int signal) {
    if (signal == SIGWINCH)
        resizeRequested = 1;
    else
        stopRequested = 1;
}

class TerminalSession {
  public:
    TerminalSession() {
        Rendering::KittyRenderer::setCursorVisible(false);
        Rendering::KittyRenderer::clearTerminal();
    }
    ~TerminalSession() {
        Rendering::KittyRenderer::setCursorVisible(true);
    }
};

class Consumer {
  public:
    explicit Consumer(pid_t terminalPid) : terminalPid_(terminalPid) {}
    ~Consumer() {
        if (registered_)
            IPC::unregisterConsumer(getpid());
    }

    bool init() {
        if (!ring_ && !attachRing())
            return false;
        if (!registered_)
            registered_ = IPC::registerConsumer(getpid());
        return registered_ && refreshLayout();
    }

    bool renderFrame() {
        const bool checkProducer = ++pollCount_ % 60 == 0;
        const bool terminalResized = resizeRequested != 0;
        if (terminalResized)
            resizeRequested = 0;
        const bool windowChanged = events_.poll();
        if (checkProducer && ringWasReplaced())
            attachRing();
        if (checkProducer || terminalResized || windowChanged)
            refreshLayout();

        if (!viewport_.isRender) {
            renderer_.clear();
            lastSequence_ = 0;
            return false;
        }

        const auto latest = ring_.latestSequence();
        if (latest == 0 || latest <= lastSequence_)
            return false;
        auto target = lastSequence_ == 0 ? latest : lastSequence_ + 1;
        if (latest - target >= ring_.slotCount())
            target = latest > 2 ? latest - 2 : latest;
        if (!ring_.read(target, frame_))
            return false;

        if (!renderer_.renderImage(ring_.width(), ring_.height(), frame_, layout_, target))
            return false;
        lastSequence_ = target;
        return true;
    }

  private:
    bool attachRing() {
        auto ring = IPC::FrameRingBuffer::open();
        if (!ring)
            return false;
        frame_.resize(ring.frameBytes());
        ring_ = std::move(ring);
        lastSequence_ = 0;
        viewport_ = {};
        return true;
    }

    bool ringWasReplaced() const {
        const std::string path = std::string("/dev/shm") + IPC::PRODUCER_SHM_NAME;
        struct stat info{};
        return stat(path.c_str(), &info) == 0 && info.st_ino != ring_.inode();
    }

    bool refreshLayout() {
        try {
            Geometry::InternalTerminalGeometry geometry{};
            return Geometry::computeConsumerLayout(terminalPid_, ring_.width(), ring_.height(),
                                                   layout_, viewport_, geometry);
        } catch (const std::exception& error) {
            // Keep playback using the last good layout if an external editor writes invalid config.
            Utils::Logger::debug(COMPONENT, error.what());
            return false;
        }
    }

    pid_t terminalPid_;
    IPC::FrameRingBuffer ring_;
    Hyprland::HyprlandEvents events_;
    Rendering::KittyRenderer renderer_;
    Geometry::LayoutRender layout_{};
    Geometry::ViewportState viewport_{};
    std::vector<std::uint8_t> frame_;
    std::uint64_t lastSequence_ = 0;
    unsigned pollCount_ = 0;
    bool registered_ = false;
};

} // namespace

int run() {
    const pid_t terminalPid = Terminal::findTerminalPid();
    if (terminalPid <= 0) {
        Utils::Logger::error(COMPONENT, "Cannot find the terminal process");
        return 1;
    }

    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);
    std::signal(SIGWINCH, handleSignal);
    const TerminalSession terminal;
    Consumer consumer(terminalPid);

    const auto deadline = std::chrono::steady_clock::now() + 10s;
    while (!stopRequested && !consumer.init()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            Utils::Logger::error(COMPONENT, "Timed out waiting for the producer and window layout");
            return 1;
        }
        std::this_thread::sleep_for(50ms);
    }

    while (!stopRequested) {
        // Give Kitty time to open the current frame before releasing its shared memory.
        std::this_thread::sleep_for(consumer.renderFrame() ? 8ms : 1ms);
    }
    return 0;
}

} // namespace HyprLarp::Consumer
