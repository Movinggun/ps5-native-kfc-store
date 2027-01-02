#include "../source/shellui/store_public_origin.hpp"

#include <cassert>
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

int main() {
  using homebrew_tab::read_public_store_origin;
  using homebrew_tab::write_public_store_origin_if_absent;
  using homebrew_tab::PublicStoreOriginWriteDiagnostic;
  using homebrew_tab::PublicStoreOriginWriteStage;

  char root[] = "/tmp/kfc-origin-write-XXXXXX";
  assert(mkdtemp(root));
  const std::string directory = std::string(root) + "/kfcstore";
  const std::string file = directory + "/server-origin.txt";
  const std::string origin = "http://192.168.0.2:4205";
  PublicStoreOriginWriteDiagnostic diagnostic{};
  assert(read_public_store_origin(directory).empty());
  assert(!write_public_store_origin_if_absent(
      "http://example.org", directory, &diagnostic));
  assert(diagnostic.stage == PublicStoreOriginWriteStage::input_invalid);
  assert(diagnostic.error == 0);
  assert(access(directory.c_str(), F_OK) != 0);
  assert(read_public_store_origin(directory).empty());
  assert(write_public_store_origin_if_absent(origin, directory, &diagnostic));
  assert(diagnostic.stage == PublicStoreOriginWriteStage::ready);
  assert(diagnostic.error == 0);
  assert(read_public_store_origin(directory) == origin);
  struct stat info{};
  assert(lstat(directory.c_str(), &info) == 0 &&
         (info.st_mode & 0777) == 0700);
  assert(lstat(file.c_str(), &info) == 0 && S_ISREG(info.st_mode) &&
         info.st_nlink == 1 && (info.st_mode & 0777) == 0600);
  assert(!write_public_store_origin_if_absent(
      "https://another.example.org", directory, &diagnostic));
  assert(diagnostic.stage == PublicStoreOriginWriteStage::file_create);
  assert(diagnostic.error == EEXIST);
  assert(read_public_store_origin(directory) == origin);

  assert(unlink(file.c_str()) == 0);
  assert(read_public_store_origin(directory).empty());
  const int existing = open(file.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
  assert(existing >= 0);
  assert(write(existing, "invalid\n", 8) == 8);
  assert(close(existing) == 0);
  assert(!write_public_store_origin_if_absent(origin, directory, &diagnostic));
  assert(diagnostic.stage == PublicStoreOriginWriteStage::file_create);
  assert(read_public_store_origin(directory).empty());
  assert(unlink(file.c_str()) == 0);
  assert(read_public_store_origin(directory).empty());

  assert(chmod(directory.c_str(), 0777) == 0);
  assert(!write_public_store_origin_if_absent(origin, directory, &diagnostic));
  assert(diagnostic.stage == PublicStoreOriginWriteStage::directory_unsafe);
  assert(chmod(directory.c_str(), 0700) == 0);
  const std::string alias = std::string(root) + "/alias";
  assert(symlink(directory.c_str(), alias.c_str()) == 0);
  assert(read_public_store_origin(alias).empty());
  assert(!write_public_store_origin_if_absent(origin, alias, &diagnostic));
  assert(unlink(alias.c_str()) == 0);
  assert(symlink("/etc/hosts", file.c_str()) == 0);
  assert(read_public_store_origin(directory).empty());
  assert(!write_public_store_origin_if_absent(origin, directory, &diagnostic));
  assert(diagnostic.stage == PublicStoreOriginWriteStage::file_create);
  assert(unlink(file.c_str()) == 0);
  assert(rmdir(directory.c_str()) == 0);
  assert(rmdir(root) == 0);
}
