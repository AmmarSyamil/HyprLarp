#include "rendering/KittyRenderer.hpp"

#include <array>
#include <cerrno>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <string_view>
#include <sys/mman.h>
#include <unistd.h>

int main() {
    const std::string name = "/HyprLarp_" + std::to_string(getpid()) + "_1";
    const int probe = shm_open(name.c_str(), O_CREAT | O_EXCL | O_RDWR, 0600);
    if (probe < 0 && (errno == EACCES || errno == EPERM || errno == EROFS))
        return 77;
    if (probe < 0)
        return 1;
    close(probe);
    shm_unlink(name.c_str());

    int stream[2];
    if (pipe(stream) == -1 || dup2(stream[1], STDOUT_FILENO) == -1)
        return 1;
    close(stream[1]);

    const HyprLarp::Geometry::LayoutRender layout{0, 0, 1, 1, 2, 3, 1, 1, 0, 0};
    constexpr std::array<std::uint8_t, 4> pixel{50, 100, 200, 255};
    {
        HyprLarp::Rendering::KittyRenderer renderer;
        if (!renderer.renderImage(1, 1, pixel, layout, 1))
            return 1;
        const int fd = shm_open(name.c_str(), O_RDONLY, 0);
        if (fd < 0)
            return 1;
        std::array<std::uint8_t, 4> output{};
        const auto count = read(fd, output.data(), output.size());
        close(fd);
        if (count != 4 || output != pixel)
            return 1;
    }
    if (const int fd = shm_open(name.c_str(), O_RDONLY, 0); fd >= 0) {
        close(fd);
        std::cerr << "Kitty frame was not unlinked\n";
        return 1;
    }
    close(STDOUT_FILENO);
    char commands[512];
    const auto count = read(stream[0], commands, sizeof(commands));
    close(stream[0]);
    if (count <= 0)
        return 1;
    const std::string_view messages(commands, count);
    if (messages.find("\x1b[3;2H\x1b_Ga=T,f=32,t=s") == std::string_view::npos ||
        !messages.ends_with("\x1b_Ga=d,i=1\x1b\\")) {
        std::cerr << "Wrong Kitty graphics sequence\n";
        return 1;
    }
}
