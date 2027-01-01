// Transport/presentation regression test. Proof generation is a test double;
// this does not test or replace the production authorization implementation.
#include "../source/shellui/store_install_client.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <string>

extern "C" int kfc_handoff_install_action_proof(const unsigned char *,
    const char *, std::size_t, const unsigned char *, unsigned char *out) {
  std::memset(out, 1, 32);
  return 1;
}
extern "C" void kfc_handoff_scrub(void *data, std::size_t size) {
  std::memset(data, 0, size);
}
namespace homebrew_tab {
StoreResidentStatus fetch_store_resident_status(StoreResidentIo &) {
  StoreResidentStatus status;
  status.result = StoreResidentResult::ready;
  status.ready = status.install_enabled = true;
  return status;
}
}
using namespace homebrew_tab;
struct Io : StoreResidentIo {
  unsigned timeout = 10, socket_timeout = 0;
  unsigned proofs = 0, closes = 0;
  bool connection_fails = false;
  std::string reply = std::string("KFIC") + std::string(32, 'x');
  std::size_t offset = 0;
  int connect_loopback() override {
    socket_timeout = timeout;
    return connection_fails ? -1 : 1;
  }
  unsigned exchange_timeout_seconds(unsigned seconds) override {
    const auto old = timeout; timeout = seconds; return old;
  }
  int send_bytes(int, const void *, std::size_t size) override {
    if (size == 32) ++proofs;
    return static_cast<int>(size);
  }
  int recv_bytes(int, void *data, std::size_t size) override {
    // Simulate an installer response after the old ten-second timeout.
    if (offset >= 36 && socket_timeout < 120) return -1;
    size = std::min(size, reply.size() - offset);
    if (!size) return -1;
    std::memcpy(data, reply.data() + offset, size); offset += size;
    return static_cast<int>(size);
  }
  void close_socket(int) override { ++closes; }
  void result(const std::string &body) {
    reply += "KFC2";
    for (int shift : {24, 16, 8, 0})
      reply += static_cast<char>((body.size() >> shift) & 255);
    reply += body;
  }
};
int main() {
  const unsigned char key[32] = {1};
  const auto invoke = [&](Io &io, StoreInstallDiagnostic &diagnostic) {
    return request_store_install_from_verified_action(io, {true, true},
        "KF0000-KFCB00000_00-0000000000000001", key, &diagnostic);
  };
  StoreInstallDiagnostic diagnostic;
  Io rejection;
  rejection.result("{\"state\":\"installer_rejected\",\"nativeResult\":-2135813884}");
  assert(invoke(rejection, diagnostic) == StoreInstallOutcome::rejected);
  assert(diagnostic.native_result_present && diagnostic.native_result == -2135813884);
  assert(rejection.timeout == 10 && rejection.socket_timeout > 120);
  assert(rejection.proofs == 1 && rejection.closes == 1);
  Io accepted;
  accepted.result("{\"state\":\"accepted\"}");
  assert(invoke(accepted, diagnostic) == StoreInstallOutcome::accepted);
  assert(!diagnostic.native_result_present && accepted.timeout == 10);
  Io lost;
  assert(invoke(lost, diagnostic) == StoreInstallOutcome::uncertain);
  assert(lost.proofs == 1 && lost.timeout == 10);
  Io malformed;
  malformed.result("{\"state\":\"installer_rejected\",\"nativeResult\":\"bad\"}");
  assert(invoke(malformed, diagnostic) == StoreInstallOutcome::uncertain);
  Io unavailable;
  unavailable.connection_fails = true;
  assert(invoke(unavailable, diagnostic) == StoreInstallOutcome::helper_unavailable);
  assert(unavailable.timeout == 10 && unavailable.proofs == 0);
}
