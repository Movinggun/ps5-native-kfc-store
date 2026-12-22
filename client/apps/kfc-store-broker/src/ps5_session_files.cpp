#include "ps5_transport.hpp"
#include "secret.hpp"

#include <algorithm>
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>

namespace kfc::store_broker {

bool Ps5SessionFiles::list_sandbox(std::vector<std::string> &entries) {
    entries.clear();
    DIR *directory = opendir("/mnt/sandbox");
    if (!directory) return false;
    bool okay = true;
    errno = 0;
    while (dirent *entry = readdir(directory)) {
        if (entries.size() >= 256) { okay = false; break; }
        entries.emplace_back(entry->d_name);
    }
    if (errno != 0) okay = false;
    (void)closedir(directory);
    if (!okay) entries.clear();
    return okay;
}

bool Ps5SessionFiles::read_file(std::string_view path, std::size_t max_size,
                                 std::string &body) {
    body.clear();
    constexpr std::string_view prefix = "/mnt/sandbox/PPSA99550_";
    constexpr std::string_view middle = "/download0/";
    if (path.empty() || path.size() > 512 || max_size > 8192 ||
        path.find('\0') != std::string_view::npos ||
        !path.starts_with(prefix)) return false;
    const std::size_t middle_at = path.find(middle, prefix.size());
    if (middle_at == std::string_view::npos || middle_at <= prefix.size() ||
        middle_at > prefix.size() + 6) return false;
    for (std::size_t i = prefix.size(); i < middle_at; ++i)
        if (path[i] < '0' || path[i] > '9') return false;
    const std::string_view leaf = path.substr(middle_at + middle.size());
    if (leaf != "kfc-shop-server.json" && leaf != "kfc-shop-session.json")
        return false;
    const std::string pathname(path);
    const int fd = open(pathname.c_str(), O_RDONLY | O_NOFOLLOW);
    if (fd < 0) return false;
    struct stat info{};
    bool okay = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
                info.st_size > 0 &&
                static_cast<std::uint64_t>(info.st_size) <= max_size;
    if (okay) {
        body.resize(static_cast<std::size_t>(info.st_size));
        std::size_t used = 0;
        while (used < body.size()) {
            const ssize_t got = read(fd, body.data() + used, body.size() - used);
            if (got <= 0) { okay = false; break; }
            used += static_cast<std::size_t>(got);
        }
    }
    (void)close(fd);
    if (!okay) secure_clear(body);
    return okay;
}

} // namespace kfc::store_broker
