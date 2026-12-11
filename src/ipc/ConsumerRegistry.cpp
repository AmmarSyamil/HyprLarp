#include "ipc/ConsumerRegistry.hpp"

#include "utils/FileDescriptor.hpp"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <csignal>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <sys/file.h>
#include <unistd.h>
#include <vector>

namespace HyprLarp::IPC {
namespace {

constexpr char REGISTRY_PATH[] = "/tmp/HyprLarp";

Utils::FileDescriptor openRegistry(int flags = 0) {
    Utils::FileDescriptor fd(open(REGISTRY_PATH, O_RDWR | O_CLOEXEC | O_NOFOLLOW | flags, 0600));
    if (fd) {
        int result;
        do {
            result = flock(fd.get(), LOCK_EX);
        } while (result == -1 && errno == EINTR);
        if (result == -1)
            fd.reset();
    }
    return fd;
}

bool readRegistry(int fd, std::vector<pid_t>& pids) {
    std::string content;
    char buffer[256];
    for (;;) {
        const auto count = read(fd, buffer, sizeof(buffer));
        if (count == 0)
            break;
        if (count < 0) {
            if (errno == EINTR)
                continue;
            return false;
        }
        content.append(buffer, count);
    }

    std::string_view remaining = content;
    while (!remaining.empty()) {
        const auto end = remaining.find('\n');
        const auto line = remaining.substr(0, end);
        pid_t pid{};
        const auto parsed = std::from_chars(line.data(), line.data() + line.size(), pid);
        if (parsed.ec == std::errc{} && parsed.ptr == line.data() + line.size() && pid > 0)
            pids.push_back(pid);
        if (end == std::string_view::npos)
            break;
        remaining.remove_prefix(end + 1);
    }
    return true;
}

bool writeRegistry(int fd, const std::vector<pid_t>& pids) {
    std::string content;
    for (const auto pid : pids)
        content += std::to_string(pid) + '\n';
    if (lseek(fd, 0, SEEK_SET) == -1)
        return false;
    std::string_view remaining = content;
    while (!remaining.empty()) {
        const auto count = write(fd, remaining.data(), remaining.size());
        if (count <= 0) {
            if (count < 0 && errno == EINTR)
                continue;
            return false;
        }
        remaining.remove_prefix(count);
    }
    return ftruncate(fd, content.size()) == 0;
}

} // namespace

bool registerConsumer(pid_t pid) {
    if (pid <= 0)
        return false;
    auto fd = openRegistry(O_CREAT);
    std::vector<pid_t> pids;
    if (!fd || !readRegistry(fd.get(), pids))
        return false;
    if (std::find(pids.begin(), pids.end(), pid) != pids.end())
        return true;
    pids.push_back(pid);
    return writeRegistry(fd.get(), pids);
}

bool unregisterConsumer(pid_t pid) {
    if (pid <= 0)
        return false;
    auto fd = openRegistry();
    std::vector<pid_t> pids;
    if (!fd || !readRegistry(fd.get(), pids))
        return false;
    return std::erase(pids, pid) == 0 || writeRegistry(fd.get(), pids);
}

bool checkConsumerState() {
    auto fd = openRegistry();
    std::vector<pid_t> pids;
    if (!fd || !readRegistry(fd.get(), pids))
        return false;
    if (std::erase_if(pids, [](pid_t pid) { return kill(pid, 0) == -1 && errno == ESRCH; })) {
        writeRegistry(fd.get(), pids);
    }
    return !pids.empty();
}

} // namespace HyprLarp::IPC
