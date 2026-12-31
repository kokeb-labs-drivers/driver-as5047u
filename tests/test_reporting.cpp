// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_reporting.cpp
 * @brief What the driver reports: decoded flags bit by bit, empty results, the OTP step number, the
 * frames each OTP step sends, and the largest values the register calls and `Validate()` accept.
 */
#include <array>

#include "as5047u.hpp"
#include "mock_as5047u.hpp"
#include "test_harness.hpp"

using as5047u::Config;
using as5047u::Error;
using as5047u_test::MinimalPort;
namespace reg = as5047u::reg;

namespace {

using as5047u::detail::DecodeDiagnostics;
using as5047u::detail::DecodeErrorFlags;

/// Which decoded ERRFL fields are set, one bit per field in the order of the chip's bits.
constexpr uint32_t ErrorBits(const as5047u::ErrorFlags& f) {
  const std::array<bool, 11> set{
      f.agc_warning, f.mag_half, f.p2ram_warning, f.p2ram_error, f.framing,        f.command,
      f.crc,         f.watchdog, false,           f.offset_comp, f.cordic_overflow};
  uint32_t out = f.flags_lost ? 0x8000'0000U : 0U;
  for (std::size_t i = 0U; i < set.size(); ++i) {
    out |= set[i] ? (1U << i) : 0U;
  }
  return out;
}

constexpr bool EveryErrorBitDecodesAlone() {
  for (uint32_t bit = 0U; bit < 11U; ++bit) {
    const uint32_t expected = bit == 8U ? 0U : (1U << bit); // bit 8 is not a flag (Figure 33)
    if (ErrorBits(DecodeErrorFlags(static_cast<uint16_t>(1U << bit))) != expected) {
      return false;
    }
  }
  return true;
}

/// DIA bit by bit (Figure 35): VDD_mode, LoopsFinished, CORDIC overflow, Comp_l, Comp_h, MagHalf,
/// the two offset loops (not decoded), OffComp done, AGC done, then SPI_cnt in bits 12..11.
constexpr uint32_t DiaBits(const as5047u::Diagnostics& d) {
  const std::array<bool, 10> set{
      d.vdd_5v, d.loops_finished,   d.cordic_overflow, d.agc_low, d.agc_high, d.mag_half, false,
      false,    d.offset_comp_done, d.agc_done};
  uint32_t out = static_cast<uint32_t>(d.spi_frame_count) << 16U;
  for (std::size_t i = 0U; i < set.size(); ++i) {
    out |= set[i] ? (1U << i) : 0U;
  }
  return out;
}

constexpr bool EveryDiaBitDecodesAlone() {
  for (uint32_t bit = 0U; bit < 13U; ++bit) {
    uint32_t expected = 0U;
    if (bit >= 11U) {
      expected = (1U << (bit - 11U)) << 16U;
    } else if ((bit != 6U) && (bit != 7U) && (bit < 10U)) {
      expected = 1U << bit;
    }
    if (DiaBits(DecodeDiagnostics(static_cast<uint16_t>(1U << bit))) != expected) {
      return false;
    }
  }
  return true;
}

static_assert(EveryErrorBitDecodesAlone(), "each ERRFL bit sets its own field only");
static_assert(EveryDiaBitDecodesAlone(), "each DIA bit sets its own field only");

// A result that was never filled in reports nothing.
static_assert(ErrorBits(as5047u::ErrorFlags{}) == 0U && as5047u::ErrorFlags{}.raw == 0U);
static_assert(DiaBits(as5047u::Diagnostics{}) == 0U && as5047u::Diagnostics{}.raw == 0U);
static_assert(as5047u::OtpReport{}.failed_step == 0U && !as5047u::OtpReport{}.burn_started);

// The bus settings a port must use (datasheet "SPI Transaction"): mode 1, MSB first.
static_assert(as5047u::kSpiMode == 1U);
static_assert(as5047u::kMsbFirst);

/// The largest value of every limited field is accepted.
constexpr Error ValidateLargest() {
  Config c{};
  c.zero_position = 16383U;
  c.filter_k_min_code = 7U;
  c.filter_k_max_code = 7U;
  c.abi_resolution_code = 7U;
  c.hysteresis_code = 3U;
  c.uvw_pole_pairs = 7U;
  c.startup_timeout_ms = as5047u::kStartupTimeoutMaxMs;
  return as5047u::Validate(c);
}
static_assert(ValidateLargest() == Error::Ok);

/// Frames ProgramOtp() sends in each datasheet step, found by failing one frame at a time.
std::array<int, 20> FramesPerStep() {
  std::array<int, 20> frames{};
  int total = 0;
  {
    MinimalPort port;
    as5047u::AS5047U<MinimalPort> s(port);
    if (!s.EnsureInitialized().ok()) {
      return frames;
    }
    const int before = port.state.transfers;
    as5047u::OtpReport report{};
    if (!s.ProgramOtp(as5047u::kOtpConfirm, report).ok()) {
      return frames;
    }
    total = port.state.transfers - before;
  }
  for (int i = 0; i < total; ++i) {
    MinimalPort port;
    as5047u::AS5047U<MinimalPort> s(port);
    if (!s.EnsureInitialized().ok()) {
      return {};
    }
    port.state.fail_transfer = port.state.transfers + i;
    as5047u::OtpReport report{};
    if (!s.ProgramOtp(as5047u::kOtpConfirm, report).ok() && report.failed_step < frames.size()) {
      ++frames[report.failed_step];
    }
  }
  return frames;
}

} // namespace

TEST_CASE("A new driver reports no error flags") {
  MinimalPort port;
  const as5047u::AS5047U<MinimalPort> s(port);
  CHECK_EQ(ErrorBits(s.GetLastErrorFlags()), 0U);
  CHECK_EQ(s.GetLastErrorFlags().raw, 0U);
  CHECK_EQ(ErrorBits(s.GetLatchedErrorFlags()), 0U);
  CHECK_EQ(s.GetLatchedErrorFlags().raw, 0U);
}

TEST_CASE("ProgramOtp: every step reports its number, verifies its writes and sends PROG once") {
  const std::array<int, 20> frames = FramesPerStep();
  // A write with read-back is 4 frames; a PROG command that starts an action is 2 and is never
  // read back; steps 11 and 19 compare without I/O.
  CHECK_EQ(frames[7], 4); // ECC_EN
  CHECK_EQ(frames[9], 4); // the checksum
  CHECK_EQ(frames[11], 0);
  CHECK_EQ(frames[12], 4);     // PROGEN
  CHECK_EQ(frames[13], 2);     // PROGOTP
  CHECK_EQ(frames[15], 7 * 4); // DISABLE to ECC cleared, each read back
  CHECK_EQ(frames[16], 2);     // PROGVER
  CHECK_EQ(frames[17], 2);     // OTPREF
  CHECK(frames[6] > 0);
  CHECK(frames[8] > 0);
  CHECK(frames[10] > 0);
  CHECK(frames[14] > 0);
  CHECK(frames[18] > 0);
  CHECK_EQ(frames[19], 0);
}

TEST_CASE("The largest 14-bit address and value are accepted by the register calls") {
  MinimalPort port;
  as5047u::AS5047U<MinimalPort> s(port);
  REQUIRE(s.EnsureInitialized().ok());
  CHECK(s.ReadRegister(reg::kDataMask).ok()); // ANGLECOM is at the last address
  CHECK_EQ(s.ReadRegister(reg::kDataMask + 1U).error, Error::InvalidArgument);
  CHECK(s.WriteRegister(reg::kZposm, reg::kDataMask, as5047u::Verify::None).ok());
  CHECK(s.WriteRegister(reg::kDataMask, 0U, as5047u::Verify::None).error != Error::InvalidArgument);
}
