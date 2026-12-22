// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace homebrew_tab {

// Keep managed objects alive and stationary across calls back into Mono.
// A fixed capacity bounds both the scene walk and the number of live handles.
template <typename Object, std::size_t Capacity>
class MonoPinnedObjectSet {
public:
  using NewHandle = std::uint32_t (*)(Object *, int);
  using GetTarget = Object *(*)(std::uint32_t);
  using FreeHandle = void (*)(std::uint32_t);

  MonoPinnedObjectSet(NewHandle make, GetTarget target, FreeHandle free)
      : make_(make), target_(target), free_(free) {}
  MonoPinnedObjectSet(const MonoPinnedObjectSet &) = delete;
  MonoPinnedObjectSet &operator=(const MonoPinnedObjectSet &) = delete;

  ~MonoPinnedObjectSet() {
    while (size_) free_(handles_[--size_]);
  }

  bool ready() const { return make_ && target_ && free_; }
  std::size_t size() const { return size_; }

  Object *pin(Object *object) {
    if (!ready() || !object || size_ == Capacity) return nullptr;
    const std::uint32_t handle = make_(object, 1);
    if (!handle) return nullptr;
    Object *pinned = target_(handle);
    if (!pinned) {
      free_(handle);
      return nullptr;
    }
    handles_[size_++] = handle;
    return pinned;
  }

  Object *at(std::size_t index) const {
    return ready() && index < size_ ? target_(handles_[index]) : nullptr;
  }

  bool contains(Object *object) const {
    if (!object) return false;
    for (std::size_t i = 0; i < size_; ++i)
      if (at(i) == object) return true;
    return false;
  }

private:
  NewHandle make_ = nullptr;
  GetTarget target_ = nullptr;
  FreeHandle free_ = nullptr;
  std::array<std::uint32_t, Capacity> handles_{};
  std::size_t size_ = 0;
};

} // namespace homebrew_tab
