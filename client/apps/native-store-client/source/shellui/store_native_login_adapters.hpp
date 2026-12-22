#pragma once

#include "store_native_login.hpp"
#include "../../../kfc-store-broker/include/transport.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace homebrew_tab {

// The platform owns only the dialog. The adapter below owns and clears its
// input buffer after every outcome. The platform must not copy input text.
class StoreImePlatform {
public:
  virtual ~StoreImePlatform() = default;
  virtual bool open(std::u16string_view title, std::uint16_t *input,
                    std::uint32_t maximum, bool password) = 0;
  virtual StorePromptResult poll() = 0;
  virtual void close() = 0;
};

class NativeStoreLoginPrompt final : public StoreLoginPrompt {
public:
  explicit NativeStoreLoginPrompt(StoreImePlatform &platform);
  ~NativeStoreLoginPrompt() override;
  bool open(std::string_view title, bool password,
            std::uint32_t maximum) override;
  StorePromptResult poll() override;
  std::string take_text_and_clear() override;
  void close_and_clear() override;

private:
  StoreImePlatform &platform_;
  std::array<std::uint16_t, 256> input_{};
  bool active_ = false;
  bool accepted_ = false;
};

// Wraps the existing bounded native PS5 HTTP client. Public builds keep the
// IME adapter for Search but reject every credential POST. The private legacy
// build permits credentials only for its exact configured LAN server.
class BrokerStoreLoginTransport final : public StoreLoginTransport {
public:
  BrokerStoreLoginTransport(kfc::store_broker::HttpClient &http,
                            std::string_view configured_origin);
  bool approved_credential_origin(std::string_view origin) const override;
  StoreLoginHttpReply post(std::string_view url, std::string_view bearer,
                           std::string_view json,
                           std::size_t max_reply) override;

private:
  kfc::store_broker::HttpClient &http_;
  std::string configured_origin_;
};

// This interface never receives a token. Its implementation must stop the old
// helper, launch the pinned helper, and verify its signed-in account state.
class StoreLoginHelperAdopter {
public:
  virtual ~StoreLoginHelperAdopter() = default;
  // Refuse a new pairing while a helper install is in flight.
  virtual bool can_adopt_now() = 0;
  virtual bool adopt_saved_pairing() = 0;
  virtual bool stop_for_sign_out() { return false; }
  virtual bool relaunch_after_sign_out() { return false; }
};

// The injected directory is the private helper runtime directory. Production
// uses /user/data/KfcStoreRuntime; tests use a temporary directory.
class PrivateStoreLoginVault final : public StoreLoginVault {
public:
  PrivateStoreLoginVault(StoreLoginHelperAdopter &adopter,
                         std::string_view directory);
  bool store_scoped_pairing(std::string_view origin,
                            std::string_view token) override;
  bool sign_out_scoped_pairing(std::string_view origin,
                               StoreLoginTransport &transport) override;

private:
  StoreLoginHelperAdopter &adopter_;
  std::string directory_;
};

// Writes pairing.json atomically with mode 0600. Never writes a broad token.
bool write_private_scoped_pairing(std::string_view directory,
                                   std::string_view origin,
                                   std::string_view token);

// Create the helper's origin selection only when absent. Never replace a
// different configured origin. Public builds use the validated /data config.
bool ensure_native_store_origin(std::string_view directory,
                                std::string_view origin);

} // namespace homebrew_tab
