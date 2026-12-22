#pragma once

#include "store_resident_client.hpp"

#include <array>
#include <cstdint>

namespace homebrew_tab {

// Worker-thread only. A pristine, hash-pinned resident helper is embedded in
// this ShellUI payload. If no helper answers KFCQA, launch a nonce-patched copy
// through the local ELF loader. This does not import a KFC native-app session.
bool ensure_store_resident_helper(StoreResidentIo &io);

// Worker-thread only. True while a completed loader send still has a private
// key awaiting a fresh helper account reply. The worker may retry KFCQA soon
// without sending another ELF.
bool store_resident_helper_launch_pending();

enum class StoreResidentLaunchKeyResult {
  failed,
  preexisting_without_key,
  fresh_launch_with_key,
};

// Optional native-only install candidate. A preexisting helper never yields
// a key because its launch nonce is unknown; the caller must leave install
// disarmed. The private output must be scrubbed when the epoch ends. KFS2
// independently proves whether the fresh key belongs to the live helper.
StoreResidentLaunchKeyResult ensure_store_resident_helper_with_private_key(
    StoreResidentIo &io, std::array<std::uint8_t, 32> &action_key_out);

} // namespace homebrew_tab
