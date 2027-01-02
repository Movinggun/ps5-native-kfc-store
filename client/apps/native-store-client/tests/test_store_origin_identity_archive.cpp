#include "../../kfc-store-broker/resident-helper/store_origin_identity_archive.hpp"

#include <cassert>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace {
void write_private(const std::string &path, const std::string &body) {
    const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    assert(write(fd, body.data(), body.size()) ==
           static_cast<ssize_t>(body.size()));
    assert(close(fd) == 0);
}

std::string read_file(const std::string &path) {
    const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW);
    assert(fd >= 0);
    char bytes[1025]{};
    const ssize_t got = read(fd, bytes, sizeof(bytes));
    assert(got > 0);
    assert(close(fd) == 0);
    return std::string(bytes, static_cast<std::size_t>(got));
}

std::string archive_entry(const std::string &directory,
                          const std::string &exclude = {},
                          const std::string &exclude_other = {}) {
    DIR *dir = opendir(directory.c_str());
    assert(dir);
    std::string found;
    while (dirent *entry = readdir(dir)) {
        if (std::strncmp(entry->d_name, "origin-archive.", 15) == 0 &&
            entry->d_name != exclude && entry->d_name != exclude_other)
            found = directory + "/" + entry->d_name;
    }
    assert(closedir(dir) == 0);
    return found;
}

unsigned archive_count(const std::string &directory) {
    DIR *dir = opendir(directory.c_str());
    assert(dir);
    unsigned count = 0;
    while (dirent *entry = readdir(dir))
        if (std::strncmp(entry->d_name, "origin-archive.", 15) == 0)
            ++count;
    assert(closedir(dir) == 0);
    return count;
}

void private_mode(const std::string &path, mode_t mode) {
    struct stat st{};
    assert(lstat(path.c_str(), &st) == 0);
    assert((st.st_mode & 07777) == mode);
}
} // namespace

int main() {
    char root[] = "/tmp/kfc-origin-identity-XXXXXX";
    assert(mkdtemp(root));
    const std::string directory(root);
    const std::string identity = directory + "/console-identity.json";
    const std::string pairing = directory + "/pairing.json";
    const std::string old_identity = "{\"origin\":\"http://old\",\"consoleSecret\":\"kfcd_a\"}";
    const std::string old_pairing = "{\"origin\":\"http://old\",\"token\":\"kfcs_a\"}";
    write_private(identity, old_identity);
    write_private(pairing, old_pairing);
    assert(kfc::resident::archive_origin_identity(directory, true));
    assert(access(identity.c_str(), F_OK) != 0);
    assert(access(pairing.c_str(), F_OK) != 0);
    const std::string first = archive_entry(directory);
    assert(!first.empty());
    private_mode(first, 0700);
    private_mode(first + "/console-identity.json", 0600);
    private_mode(first + "/pairing.json", 0600);
    assert(read_file(first + "/console-identity.json") == old_identity);
    assert(read_file(first + "/pairing.json") == old_pairing);

    write_private(identity, "new identity");
    assert(kfc::resident::archive_origin_identity(directory, false));
    const std::string second = archive_entry(directory,
        first.substr(directory.size() + 1));
    assert(!second.empty() && second != first);
    assert(read_file(second + "/console-identity.json") == "new identity");
    assert(read_file(first + "/console-identity.json") == old_identity);

    write_private(pairing, old_pairing);
    assert(kfc::resident::archive_origin_pairing_only(directory));
    assert(access(pairing.c_str(), F_OK) != 0);
    const std::string third = archive_entry(directory,
        first.substr(directory.size() + 1),
        second.substr(directory.size() + 1));
    assert(!third.empty() && third != first && third != second);
    private_mode(third, 0700);
    private_mode(third + "/pairing.json", 0600);
    assert(read_file(third + "/pairing.json") == old_pairing);
    assert(archive_count(directory) == 3);

    write_private(pairing, "candidate pairing");
    write_private(identity, "candidate identity");
    assert(!kfc::resident::archive_origin_pairing_only(directory));
    assert(read_file(pairing) == "candidate pairing");
    assert(unlink(identity.c_str()) == 0);
    assert(unlink(pairing.c_str()) == 0);
    assert(symlink((third + "/pairing.json").c_str(), pairing.c_str()) == 0);
    assert(!kfc::resident::archive_origin_pairing_only(directory));
    assert(unlink(pairing.c_str()) == 0);
    write_private(pairing, "candidate pairing");
    const std::string pairing_alias = directory + "/pairing-alias";
    assert(link(pairing.c_str(), pairing_alias.c_str()) == 0);
    assert(!kfc::resident::archive_origin_pairing_only(directory));
    assert(unlink(pairing_alias.c_str()) == 0);
    assert(chmod(pairing.c_str(), 0644) == 0);
    assert(!kfc::resident::archive_origin_pairing_only(directory));
    assert(chmod(pairing.c_str(), 0600) == 0);
    assert(read_file(pairing) == "candidate pairing");
    assert(archive_count(directory) == 3);
    assert(unlink(pairing.c_str()) == 0);

    write_private(identity, "candidate");
    const std::string alias = directory + "/alias";
    assert(link(identity.c_str(), alias.c_str()) == 0);
    assert(!kfc::resident::archive_origin_identity(directory, false));
    assert(read_file(identity) == "candidate");
    assert(unlink(alias.c_str()) == 0);
    assert(chmod(identity.c_str(), 0644) == 0);
    assert(!kfc::resident::archive_origin_identity(directory, false));
    assert(chmod(identity.c_str(), 0600) == 0);
    assert(symlink(identity.c_str(), pairing.c_str()) == 0);
    assert(!kfc::resident::archive_origin_identity(directory, true));
    assert(!kfc::resident::archive_origin_identity(directory, false));
    assert(unlink(pairing.c_str()) == 0);
    assert(chmod(directory.c_str(), 0755) == 0);
    assert(!kfc::resident::archive_origin_identity(directory, false));
    assert(chmod(directory.c_str(), 0700) == 0);
    assert(read_file(identity) == "candidate");

    assert(unlink(identity.c_str()) == 0);
    assert(unlink((first + "/console-identity.json").c_str()) == 0);
    assert(unlink((first + "/pairing.json").c_str()) == 0);
    assert(unlink((second + "/console-identity.json").c_str()) == 0);
    assert(unlink((third + "/pairing.json").c_str()) == 0);
    assert(rmdir(first.c_str()) == 0);
    assert(rmdir(second.c_str()) == 0);
    assert(rmdir(third.c_str()) == 0);
    assert(rmdir(directory.c_str()) == 0);
}
