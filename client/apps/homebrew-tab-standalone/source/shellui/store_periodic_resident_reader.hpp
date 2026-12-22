#pragma once

#include "store_resident_client.hpp"

#include <array>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace homebrew_tab {

// Periodic helper reads can spend many seconds waiting for the server. Keep
// them off the ShellUI worker that samples the native Store scene and serves
// the mounted Store's local status endpoint. Only validated public replies
// cross this queue; credentials and install actions never do.
enum class StorePeriodicReadKind : unsigned {
  account,
  projection,
  queue,
  saved,
  status,
};

struct StorePeriodicReadResult {
  StorePeriodicReadKind kind = StorePeriodicReadKind::account;
  StoreResidentAccount account;
  StoreResidentReply projection;
  StoreResidentQueue queue;
  StoreResidentSaved saved;
  StoreResidentStatus status;
};

class StorePeriodicResidentReader final {
public:
  explicit StorePeriodicResidentReader(StoreResidentIo &io);
  ~StorePeriodicResidentReader();
  StorePeriodicResidentReader(const StorePeriodicResidentReader &) = delete;
  StorePeriodicResidentReader &operator=(const StorePeriodicResidentReader &) = delete;

  // Each kind has at most one queued, active, or completed read. A slow
  // helper cannot create an unbounded backlog of stale refresh requests.
  bool request(StorePeriodicReadKind kind);
  bool take(StorePeriodicReadResult &result);

  // A helper replacement or account transition invalidates every old reply.
  // A running read may finish later, but its generation will be discarded.
  void advance_generation();

private:
  struct Request {
    StorePeriodicReadKind kind;
    std::uint64_t generation;
  };
  static constexpr std::size_t kinds = 5;
  static std::size_t index(StorePeriodicReadKind kind);
  void run();

  StoreResidentIo &io_;
  std::mutex mutex_;
  std::condition_variable changed_;
  std::vector<Request> pending_;
  std::deque<StorePeriodicReadResult> completed_;
  std::array<bool, kinds> outstanding_{};
  std::uint64_t generation_ = 1;
  bool stop_ = false;
  std::thread thread_;
};

} // namespace homebrew_tab
