// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file delay_us_wrong_parameters.cpp
 * @brief Must NOT compile: a `DelayUs` hook with the wrong parameters is a mistake, not "no hook"
 * (handbook KB-CPP20-007).
 *
 * EXPECT: DelayUs hook must be
 */
#include <cstddef>
#include <cstdint>

#include "as5047u.hpp"

class WrongHookPort : public as5047u::SpiInterface<WrongHookPort> {
public:
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool Transfer(const uint8_t* tx, uint8_t* rx, std::size_t len) noexcept {
    (void)tx;
    (void)rx;
    return len > 0U;
  }
  void DelayUs() noexcept {}
};

int main() {
  WrongHookPort port;
  as5047u::AS5047U<WrongHookPort> sensor(port);
  return static_cast<int>(sensor.EnsureInitialized().error);
}
