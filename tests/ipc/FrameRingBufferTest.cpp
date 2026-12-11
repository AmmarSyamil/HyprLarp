#include "ipc/FrameRingBuffer.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {

using HyprLarp::IPC::FrameRingBuffer;

int verifyReader(const std::string& name, std::uint64_t sequence, std::uint8_t expected) {
    const auto reader = FrameRingBuffer::open(name);
    std::vector<std::uint8_t> pixelData(reader.frameBytes());
    if (!reader || !reader.read(sequence, pixelData) ||
        !std::ranges::all_of(pixelData, [expected](auto value) { return value == expected; }))
        return 1;
    return 0;
}

int fail(const char* message) {
    std::cerr << message << '\n';
    return 1;
}

} // namespace

int main() {
    const auto name = "/hyprlarp-test-ring-" + std::to_string(getpid());
    const int fd = shm_open(name.c_str(), O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd < 0 && (errno == EACCES || errno == EPERM || errno == EROFS)) {
        std::cerr << "Shared memory creation is unavailable in this environment\n";
        return 77;
    }
    if (fd < 0)
        return fail("Could not create test shared memory");
    close(fd);
    const bool malformedOpened = static_cast<bool>(FrameRingBuffer::open(name));
    shm_unlink(name.c_str());
    if (malformedOpened)
        return fail("Opened an empty shared memory file as a ring");
    if (FrameRingBuffer::create("/invalid/name", 2, 3) || FrameRingBuffer::create(name, 0, 3)) {
        return fail("Invalid ring accepted");
    }

    auto owner = FrameRingBuffer::create(name, 2, 3);
    if (!owner || owner.width() != 2 || owner.height() != 3 || owner.frameBytes() != 24) {
        return fail("Invalid ring metadata");
    }
    std::vector<std::uint8_t> pixels(owner.frameBytes(), 42);
    if (owner.publish(0, pixels) || owner.publish(1, {}) || !owner.publish(1, pixels) ||
        owner.publish(1, pixels)) {
        return fail("Incorrect validation of publication sequence or size");
    }
    const auto child = fork();
    if (child < 0)
        return fail("Could not fork ring reader");
    if (child == 0)
        _exit(verifyReader(name, 1, 42));
    int status{};
    if (waitpid(child, &status, 0) != child || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return fail("Independent process could not read the published frame");
    }

    const auto reader = FrameRingBuffer::open(name);
    const auto latest = 1 + owner.slotCount();
    if (!owner.publish(latest, pixels) || reader.read(1, pixels) || !reader.read(latest, pixels) ||
        reader.read(latest, {}))
        return fail("Wrong slot accepted or rejected");
    auto replacement = FrameRingBuffer::create(name, 3, 3);
    if (!replacement || replacement.inode() == owner.inode())
        return fail("Ring was not replaced atomically");
    owner = {};
    if (!FrameRingBuffer::open(name) || !reader.read(latest, pixels)) {
        return fail("Destroying the old owner invalidated an active mapping");
    }
    replacement = {};
    if (FrameRingBuffer::open(name))
        return fail("Replacement owner did not unlink its name");
}
