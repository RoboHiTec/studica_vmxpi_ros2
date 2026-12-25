// SPDX-License-Identifier: Apache-2.0
#include <atomic>
#include <cmath>
#include <limits>
#include <gtest/gtest.h>
#include "studica_vmxpi_ros2/battery_monitor.hpp"

namespace b = studica_vmxpi_ros2::battery;
constexpr auto nimh = b::Profile::StudicaNimh10s;

TEST(VmxBattery, ProfilesAreExplicit)
{
  b::Profile profile{};
  EXPECT_TRUE(b::parse_profile("studica_nimh_10s", profile));
  EXPECT_EQ(profile, nimh);
  EXPECT_TRUE(b::parse_profile("voltage_only", profile));
  EXPECT_EQ(profile, b::Profile::VoltageOnly);
  EXPECT_FALSE(b::parse_profile("12V", profile));
  EXPECT_FALSE(b::parse_profile("nimh", profile));
  EXPECT_TRUE(b::parse_profile("disabled", profile));
  std::atomic<int> calls{0};
  {b::Monitor monitor(profile, [&](float &) {++calls; return true;});}
  EXPECT_EQ(calls.load(), 0);
}

TEST(VmxBattery, UnconfirmedPackHasNoEstimateOrInferredHealth)
{
  const auto m = b::sample(b::Profile::VoltageOnly, true, 10.5f);
  EXPECT_TRUE(m.present);
  EXPECT_FLOAT_EQ(m.voltage, 10.5f);
  EXPECT_TRUE(std::isnan(m.percentage));
  EXPECT_TRUE(std::isnan(m.current));
  EXPECT_TRUE(std::isnan(m.temperature));
  EXPECT_TRUE(std::isnan(m.capacity));
  EXPECT_TRUE(std::isnan(m.charge));
  EXPECT_TRUE(std::isnan(m.design_capacity));
  EXPECT_EQ(m.power_supply_health, b::State::POWER_SUPPLY_HEALTH_UNKNOWN);
  EXPECT_EQ(m.power_supply_status, b::State::POWER_SUPPLY_STATUS_UNKNOWN);
  EXPECT_EQ(m.power_supply_technology, b::State::POWER_SUPPLY_TECHNOLOGY_UNKNOWN);
  EXPECT_EQ(b::alert(m), b::Alert::Normal);
}

TEST(VmxBattery, InvalidSamplesAreUnavailable)
{
  for (auto v : {0.0f, -1.0f, 5.0f, 16.1f, std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::infinity()})
  {
    const auto m = b::sample(nimh, true, v);
    EXPECT_FALSE(m.present);
    EXPECT_TRUE(std::isnan(m.voltage));
    EXPECT_TRUE(std::isnan(m.percentage));
    EXPECT_EQ(b::alert(m), b::Alert::Unavailable);
  }
  EXPECT_FALSE(b::sample(nimh, false, 12.5f).present);
  EXPECT_FALSE(b::sample(b::Profile::Disabled, true, 12.5f).present);
}

TEST(VmxBattery, FractionAndWarningsFollowTheTenCellCurve)
{
  const auto mid = b::sample(nimh, true, 12.1f);
  EXPECT_EQ(mid.power_supply_technology, b::State::POWER_SUPPLY_TECHNOLOGY_NIMH);
  EXPECT_NEAR(mid.percentage, 0.65f, 0.00001f);
  EXPECT_EQ(b::alert(mid), b::Alert::Normal);
  const auto low = b::sample(nimh, true, 11.2f);
  EXPECT_NEAR(low.percentage, 0.16f, 0.00001f);
  EXPECT_EQ(b::alert(low), b::Alert::Low);
  auto boundary = low;
  boundary.percentage = 0.20f;
  EXPECT_EQ(b::alert(boundary), b::Alert::Low);
  EXPECT_EQ(b::alert(b::sample(nimh, true, 10.0f)), b::Alert::Critical);
  EXPECT_FLOAT_EQ(b::estimated_charge(9.8f), 0.0f);
  EXPECT_FLOAT_EQ(b::estimated_charge(14.5f), 1.0f);
  for (int i = 600; i < 1600; ++i) {
    EXPECT_LE(b::estimated_charge(i / 100.0f), b::estimated_charge((i + 1) / 100.0f));
  }
}
