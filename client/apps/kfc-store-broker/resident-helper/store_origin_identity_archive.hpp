#pragma once

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace kfc::resident {

// The active files are scoped to the selected Store origin. Preserve the old
// origin's credentials before creating an identity for another server. This
// routine never follows links, accepts shared private files, or overwrites an
// existing archive. A failed migration leaves enrollment disabled.
inline bool archive_origin_private_files(const std::string &directory,
                                         bool identity_present,
                                         bool pairing_present) {
    if (!identity_present && !pairing_present) return false;
    if (directory.empty() || directory.size() > 900 ||
        directory.front() != '/' || directory.back() == '/') return false;
    struct stat dir{};
    if (lstat(directory.c_str(), &dir) != 0 || !S_ISDIR(dir.st_mode) ||
        (dir.st_mode & 07777) != 0700 ||
        (dir.st_uid != 0 && dir.st_uid != geteuid())) return false;
    const std::string identity = directory + "/console-identity.json";
    const std::string pairing = directory + "/pairing.json";
    struct stat identity_stat{}, pairing_stat{};
    const auto safe_file = [](const std::string &path, struct stat &out) {
        struct stat before{}, opened{};
        if (lstat(path.c_str(), &before) != 0 || !S_ISREG(before.st_mode) ||
            before.st_nlink != 1 || (before.st_mode & 07777) != 0600 ||
            (before.st_uid != 0 && before.st_uid != geteuid()) ||
            before.st_size <= 0 || before.st_size > 1024) return false;
        const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW);
        const bool valid = fd >= 0 && fstat(fd, &opened) == 0 &&
            S_ISREG(opened.st_mode) && opened.st_dev == before.st_dev &&
            opened.st_ino == before.st_ino && opened.st_nlink == 1 &&
            opened.st_size == before.st_size &&
            (opened.st_mode & 07777) == 0600 &&
            opened.st_uid == before.st_uid;
        if (fd >= 0) (void)close(fd);
        if (valid) out = before;
        return valid;
    };
    if ((identity_present && !safe_file(identity, identity_stat)) ||
        (pairing_present && !safe_file(pairing, pairing_stat))) return false;
    if (!identity_present) {
        struct stat unexpected{};
        if (lstat(identity.c_str(), &unexpected) == 0 || errno != ENOENT)
            return false;
    }
    if (!pairing_present) {
        struct stat unexpected{};
        if (lstat(pairing.c_str(), &unexpected) == 0 || errno != ENOENT)
            return false;
    }

    std::string pattern = directory + "/origin-archive.XXXXXX";
    std::vector<char> buffer(pattern.begin(), pattern.end());
    buffer.push_back('\0');
    char *created = mkdtemp(buffer.data());
    if (!created) return false;
    const std::string archive(created);
    struct stat archive_stat{};
    if (lstat(archive.c_str(), &archive_stat) != 0 ||
        !S_ISDIR(archive_stat.st_mode) ||
        (archive_stat.st_mode & 07777) != 0700 ||
        archive_stat.st_uid != geteuid()) {
        (void)rmdir(archive.c_str());
        return false;
    }
    const auto same_file = [](const std::string &path,
                              const struct stat &expected) {
        struct stat now{};
        return lstat(path.c_str(), &now) == 0 && S_ISREG(now.st_mode) &&
            now.st_dev == expected.st_dev && now.st_ino == expected.st_ino &&
            now.st_nlink == 1 && now.st_size == expected.st_size &&
            now.st_uid == expected.st_uid &&
            (now.st_mode & 07777) == 0600;
    };
    const std::string saved_identity = archive + "/console-identity.json";
    const std::string saved_pairing = archive + "/pairing.json";
    bool moved_pairing = false, moved_identity = false;
    if (pairing_present && same_file(pairing, pairing_stat) &&
        rename(pairing.c_str(), saved_pairing.c_str()) == 0)
        moved_pairing = true;
    if (identity_present && (!pairing_present || moved_pairing) &&
        same_file(identity, identity_stat) &&
        rename(identity.c_str(), saved_identity.c_str()) == 0)
        moved_identity = true;
    if (identity_present ? moved_identity : moved_pairing) return true;
    // Roll back a partial rename without replacing a concurrent new file.
    if (moved_pairing) {
        struct stat active{};
        if (lstat(pairing.c_str(), &active) != 0 && errno == ENOENT &&
            same_file(saved_pairing, pairing_stat))
            (void)rename(saved_pairing.c_str(), pairing.c_str());
    }
    (void)rmdir(archive.c_str());
    return false;
}

inline bool archive_origin_identity(const std::string &directory,
                                    bool pairing_present) {
    return archive_origin_private_files(directory, true, pairing_present);
}

inline bool archive_origin_pairing_only(const std::string &directory) {
    return archive_origin_private_files(directory, false, true);
}

} // namespace kfc::resident
