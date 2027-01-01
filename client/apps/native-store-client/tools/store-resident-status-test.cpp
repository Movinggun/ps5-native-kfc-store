// Regression coverage for the PR and upstream resident status formats.
#include "../source/shellui/store_resident_client.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <string>
using namespace homebrew_tab;
struct Io : StoreResidentIo {
  std::string reply = "KFC2";
  std::size_t offset = 0;
  unsigned closes = 0;
  explicit Io(const std::string &body) {
    for (int shift : {24, 16, 8, 0})
      reply += static_cast<char>((body.size() >> shift) & 255);
    reply += body;
  }
  int connect_loopback() override { return 1; }
  int send_bytes(int, const void *data, std::size_t size) override {
    assert(size == 5 && std::memcmp(data, "KFCQS", size) == 0);
    return static_cast<int>(size);
  }
  int recv_bytes(int, void *data, std::size_t size) override {
    size = std::min({size, reply.size() - offset, std::size_t{7}});
    std::memcpy(data, reply.data() + offset, size);
    offset += size;
    return static_cast<int>(size);
  }
  void close_socket(int) override { ++closes; }
};
int main() {
  const std::string product = "KF0000-KFCB00000_00-0000000000000001";
  auto read = [&](const std::string &state, const std::string &extra) {
    Io io("{\"ready\":true,\"installEnabled\":true,\"state\":\"" + state +
      "\",\"downloadedBytes\":0,\"totalBytes\":100,\"reinstallableProductIds\":[]" + extra + "}");
    auto status = fetch_store_resident_status(io);
    assert(io.closes == 1);
    return status;
  };
  assert(read("idle", "").result == StoreResidentResult::ready);
  auto active = ",\"activeStoreProductId\":\"" + product + "\"";
  auto legacy = ",\"productId\":\"" + product + "\"";
  for (const auto &identity : {active, legacy, active + legacy}) {
    auto status = read("failed", identity + ",\"nativeResult\":-2135813884");
    assert(status.result == StoreResidentResult::ready);
    assert(status.native_result == -2135813884);
  }
  auto accepted = read("accepted", active);
  assert(accepted.result == StoreResidentResult::ready);
  assert(accepted.active_store_product_id == product);
  assert(accepted.native_result == 0);
  for (const auto &value : {"\"bad\"", "2147483648", "-2147483649", "1.5", "null"}) {
    assert(read("failed", active + ",\"nativeResult\":" + value).result ==
      StoreResidentResult::unsafe_projection);
  }
  assert(read("accepted", active + ",\"nativeResult\":-1").result ==
    StoreResidentResult::unsafe_projection);
  assert(read("failed", ",\"activeStoreProductId\":\"bad\"").result ==
    StoreResidentResult::unsafe_projection);
  assert(read("failed", ",\"productId\":7").result ==
    StoreResidentResult::unsafe_projection);
  assert(read("failed", active + ",\"extra\":1").result ==
    StoreResidentResult::unsafe_projection);
}
