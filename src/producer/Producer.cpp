#include "producer/Producer.hpp"

#include "config/Config.hpp"
#include "hyprland/Workspace.hpp"
#include "ipc/ConsumerRegistry.hpp"
#include "ipc/FrameRingBuffer.hpp"
#include "ipc/LayoutSHM.hpp"
#include "ipc/SharedMemory.hpp"
#include "utils/FileDescriptor.hpp"
#include "utils/Logger.hpp"
#include "video/VideoDecoder.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstring>
#include <exception>
#include <fcntl.h>
#include <filesystem>
#include <memory>
#include <optional>
#include <sys/mman.h>
#include <thread>
#include <unistd.h>

namespace HyprLarp::Producer {
namespace {

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr char component[] = "Producer";

std::atomic<bool> stopRequested{false};
static_assert(std::atomic<bool>::is_always_lock_free);

void handleSignal(int) {
    stopRequested.store(true, std::memory_order_relaxed);
}

class SignalHandlers {
  public:
    SignalHandlers() {
        stopRequested.store(false, std::memory_order_relaxed);
        for (auto& entry : entries_) {
            struct sigaction action{};
            sigemptyset(&action.sa_mask);
            action.sa_handler = entry.number == SIGPIPE ? SIG_IGN : handleSignal;
            entry.installed = sigaction(entry.number, &action, &entry.previous) == 0;
        }
    }

    ~SignalHandlers() {
        for (const auto& entry : entries_) {
            if (entry.installed)
                sigaction(entry.number, &entry.previous, nullptr);
        }
    }

    explicit operator bool() const {
        return std::ranges::all_of(entries_, [](const auto& entry) { return entry.installed; });
    }

  private:
    struct Entry {
        int number;
        struct sigaction previous{};
        bool installed = false;
    };
    std::array<Entry, 3> entries_{{{SIGINT}, {SIGTERM}, {SIGPIPE}}};
};

class LayoutMapping {
  public:
    LayoutMapping() {
        // Don't reset a layout still mapped by a consumer from a previous run.
        shm_unlink(IPC::LAYOUT_SHM_NAME);
        Utils::FileDescriptor fd(shm_open(IPC::LAYOUT_SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0600));
        if (!fd)
            return;
        ownsName_ = true;
        if (ftruncate(fd.get(), sizeof(IPC::LayoutHeader)) == -1)
            return;
        mapping_ =
            IPC::SharedMemoryMapping(fd.get(), sizeof(IPC::LayoutHeader), PROT_READ | PROT_WRITE);
        if (mapping_)
            header = std::construct_at(static_cast<IPC::LayoutHeader*>(mapping_.data()));
    }

    ~LayoutMapping() {

        if (ownsName_)
            shm_unlink(IPC::LAYOUT_SHM_NAME);
    }

    LayoutMapping(const LayoutMapping&) = delete;
    LayoutMapping& operator=(const LayoutMapping&) = delete;

    IPC::LayoutHeader* header = nullptr;

  private:
    IPC::SharedMemoryMapping mapping_;
    bool ownsName_ = false;
};

void publishLayout(const Hyprland::WorkspaceData& workspace, IPC::LayoutHeader& header) {
    std::uint32_t count = 0;
    for (const auto& window : workspace.getWindowData()) {
        if (count == IPC::MAX_WINDOWS)
            break;
        const auto& lr = window.getLayoutRender();
        const auto& vp = window.getViewport();
        const auto& address = window.getWindowID();
        IPC::WindowLayoutEntry entry{};
        std::memcpy(entry.windowAddress, address.data(),
                    std::min(address.size(), sizeof(entry.windowAddress) - 1));
        entry.pid = window.getPid();
        entry.valid = 1;
        entry.x = lr.x;
        entry.y = lr.y;
        entry.w = lr.w;
        entry.h = lr.h;
        entry.cursorColumn = lr.cursorColumn;
        entry.cursorRow = lr.cursorRow;
        entry.displayColumns = lr.displayColumns;
        entry.displayRows = lr.displayRows;
        entry.subOffsetX = lr.subOffsetX;
        entry.subOffsetY = lr.subOffsetY;
        entry.isRender = vp.isRender ? 1 : 0;
        entry.overlapX = vp.overlapX;
        entry.overlapY = vp.overlapY;
        entry.overlapWidth = vp.overlapWidth;
        entry.overlapHeight = vp.overlapHeight;
        header.entries[count++] = entry;
    }
    header.count.store(count, std::memory_order_release);
    header.version.fetch_add(1, std::memory_order_release);
}

class StopCheck {
  public:
    bool operator()() {
        if (stopRequested.load(std::memory_order_relaxed))
            return true;
        const auto now = Clock::now();
        if (now >= nextCheck_) {
            nextCheck_ = now + 1s;
            if (!IPC::checkConsumerState()) {
                Utils::Logger::debug(component, "No registered consumers remain");
                return true;
            }
        }
        return false;
    }

  private:
    Clock::time_point nextCheck_ = Clock::now() + 1s;
};

bool waitForPlayback(Clock::time_point start, double timestamp, StopCheck& stop) {
    while (!stop()) {
        const auto elapsed = std::chrono::duration<double>(Clock::now() - start).count();
        const auto remaining = timestamp - elapsed;
        if (remaining <= 0)
            return true;
        std::this_thread::sleep_for(std::chrono::duration<double>(std::min(remaining, 0.05)));
    }
    return false;
}

struct Source {
    Video::VideoDecoder decoder;
    Video::VideoFrameData frame;
    IPC::FrameRingBuffer ring;
};

bool decodeFirstFrame(const std::filesystem::path& path, Source& source) {
    if (!source.decoder.open(path) || !source.decoder.readNextFrame(source.frame)) {
        const auto error = source.decoder.error();
        Utils::Logger::error(component, "Cannot decode " + path.string() + ": " +
                                            std::string(error.empty() ? "no video frames" : error));
        return false;
    }
    return true;
}

bool createRing(const std::filesystem::path& path, Source& source) {
    source.ring = IPC::FrameRingBuffer::create(IPC::PRODUCER_SHM_NAME, source.frame.width,
                                               source.frame.height);
    if (!source.ring) {
        Utils::Logger::error(component, "Cannot create frame ring for " + path.string());
        return false;
    }
    return true;
}

enum class Playback { complete, stopped, failed };

Playback play(Source& source, StopCheck& stop) {
    const auto start = Clock::now();
    const auto firstTimestamp = source.frame.timestampSeconds;
    double end = 0.0;
    do {
        const auto timestamp = std::max(0.0, source.frame.timestampSeconds - firstTimestamp);
        if (!waitForPlayback(start, timestamp, stop))
            return Playback::stopped;
        if (!source.ring.publish(source.frame.frameIndex, source.frame.rgba)) {
            Utils::Logger::error(component, "Could not publish frame " +
                                                std::to_string(source.frame.frameIndex));
            return Playback::failed;
        }
        // Keep the last frame visible for its duration before looping.
        const auto duration =
            source.frame.durationSeconds > 0 ? source.frame.durationSeconds : 1.0 / 30;
        end = std::max(end, timestamp + duration);
    } while (!stopRequested.load(std::memory_order_relaxed) &&
             source.decoder.readNextFrame(source.frame));

    if (!source.decoder.error().empty()) {
        Utils::Logger::error(component, source.decoder.error());
        return Playback::failed;
    }
    return waitForPlayback(start, end, stop) ? Playback::complete : Playback::stopped;
}

std::optional<std::filesystem::file_time_type> configWriteTime(const std::filesystem::path& path) {
    std::error_code error;
    const auto time = std::filesystem::last_write_time(path, error);
    return error ? std::nullopt : std::optional{time};
}

} // namespace

int run() {
    const SignalHandlers signals;
    if (!signals) {
        Utils::Logger::error(component, "Could not install signal handlers");
        return -1;
    }

    try {
        const auto configFile = Config::configPath();
        auto configTime = configWriteTime(configFile);
        const auto config = Config::loadConfig();
        auto currentPath = config.videoPath;
        Source source;
        if (!decodeFirstFrame(currentPath, source))
            return -1;

        LayoutMapping layout;
        if (layout.header) {
            // Playback consumers calculate their own viewports; the legacy snapshot is optional.
            try {
                Hyprland::WorkspaceData workspace(config.videoRect(), source.frame.width,
                                                  source.frame.height);
                workspace.fetchWindowIds();
                publishLayout(workspace, *layout.header);
            } catch (const std::exception& error) {
                Utils::Logger::error(component, "Could not publish startup layout: " +
                                                    std::string(error.what()));
            }
        } else {
            Utils::Logger::error(component, "Could not create layout shared memory");
        }
        if (stopRequested.load(std::memory_order_relaxed))
            return 0;

        StopCheck stop;
        if (!createRing(currentPath, source))
            return -1;

        while (!stop()) {
            const auto result = play(source, stop);
            if (result == Playback::stopped)
                break;
            if (result == Playback::failed)
                return -1;

            const auto newTime = configWriteTime(configFile);
            if (newTime != configTime) {
                configTime = newTime;
                if (newTime) {
                    try {
                        auto newPath = Config::loadConfig().videoPath;
                        if (newPath != currentPath) {
                            Source candidate;
                            if (decodeFirstFrame(newPath, candidate) &&
                                createRing(newPath, candidate)) {
                                source = std::move(candidate);
                                currentPath = std::move(newPath);
                                Utils::Logger::info(component,
                                                    "Switched to " + currentPath.string());
                                continue;
                            }
                            Utils::Logger::info(component, "Keeping the current video");
                        }
                    } catch (const std::exception& error) {
                        Utils::Logger::error(component,
                                             "Cannot reload config: " + std::string(error.what()));
                    }
                }
            }

            if (!source.decoder.rewind() || !source.decoder.readNextFrame(source.frame)) {
                Utils::Logger::error(component, "Cannot restart video: " +
                                                    std::string(source.decoder.error()));
                return -1;
            }
        }
    } catch (const std::exception& error) {
        Utils::Logger::error(component, error.what());
        return -1;
    }

    Utils::Logger::info(component, "Exited cleanly");
    return 0;
}

} // namespace HyprLarp::Producer
