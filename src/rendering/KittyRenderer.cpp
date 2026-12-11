#include "rendering/KittyRenderer.hpp"

#include "utils/Base64.hpp"
#include "utils/FileDescriptor.hpp"
#include "utils/Logger.hpp"

#include <cstdio>
#include <fcntl.h>
#include <string_view>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>

namespace HyprLarp::Rendering {
namespace {

constexpr std::string_view CLEAR_IMAGE = "\x1b_Ga=d,i=1\x1b\\";

bool writeTerminal(std::string_view command) {
    return Utils::writeAll(STDOUT_FILENO, command.data(), command.size());
}

} // namespace

KittyRenderer::~KittyRenderer() {
    clear();
}

bool KittyRenderer::renderImage(int width, int height, std::span<const std::uint8_t> rgba,
                                const Geometry::LayoutRender& layout, std::uint64_t sequence) {
    if (layout.w <= 0 || layout.h <= 0 || layout.displayColumns <= 0 || layout.displayRows <= 0)
        return false;

    std::string name = "/HyprLarp_" + std::to_string(getpid()) + '_' + std::to_string(sequence);
    if (name == pendingShmName_) {
        // A video switch restarts the ring sequence, but Kitty may still be reading the old frame.
        name += "_next";
    }
    const auto encoded = Utils::encodeBase64(std::string_view(name).substr(1));
    char command[512];
    const int length =
        std::snprintf(command, sizeof(command),
                      "\x1b[%d;%dH\x1b_Ga=T,f=32,t=s,d=a,i=1,q=2,C=1,s=%d,v=%d,x=%d,y=%d,w=%d,h=%d,"
                      "c=%d,r=%d,X=%d,Y=%d;%s\x1b\\",
                      layout.cursorRow, layout.cursorColumn, width, height, layout.x, layout.y,
                      layout.w, layout.h, layout.displayColumns, layout.displayRows,
                      layout.subOffsetX, layout.subOffsetY, encoded.c_str());
    if (length < 0 || static_cast<std::size_t>(length) >= sizeof(command))
        return false;

    const Utils::FileDescriptor fd(shm_open(name.c_str(), O_RDWR | O_CREAT | O_EXCL, 0600));
    if (!fd) {
        Utils::Logger::debug("Kitty", "Could not create frame shared memory");
        return false;
    }
    if (!Utils::writeAll(fd.get(), rgba.data(), rgba.size()) || !writeTerminal(CLEAR_IMAGE) ||
        !writeTerminal({command, static_cast<std::size_t>(length)})) {
        shm_unlink(name.c_str());
        Utils::Logger::debug("Kitty", "Could not send the frame");
        return false;
    }

    // Keep the frame available until the next successful transmission so Kitty can open it.
    if (!pendingShmName_.empty())
        shm_unlink(pendingShmName_.c_str());
    pendingShmName_ = std::move(name);
    return true;
}

void KittyRenderer::clear() {
    if (pendingShmName_.empty())
        return;
    writeTerminal(CLEAR_IMAGE);
    shm_unlink(pendingShmName_.c_str());
    pendingShmName_.clear();
}

void KittyRenderer::setCursorVisible(bool visible) {
    writeTerminal(visible ? "\x1b[?25h" : "\x1b[?25l");
}

void KittyRenderer::clearTerminal() {
    writeTerminal("\x1b[2J\x1b[H");
}

} // namespace HyprLarp::Rendering
