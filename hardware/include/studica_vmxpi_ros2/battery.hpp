// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <string>

#include "sensor_msgs/msg/battery_state.hpp"

namespace studica_vmxpi_ros2::battery
{
using State = sensor_msgs::msg::BatteryState;
enum class Profile { Disabled, VoltageOnly, StudicaNimh10s };
enum class Alert { Unavailable, Normal, Low, Critical };

inline bool parse_profile(const std::string & name, Profile & profile)
{
  if (name == "voltage_only") {
    profile = Profile::VoltageOnly;
  } else if (name == "studica_nimh_10s") {
    profile = Profile::StudicaNimh10s;
  } else if (name == "disabled") {
    profile = Profile::Disabled;
  } else {
    return false;
  }
  return true;
}

// Studica-Robotics/ROS2 3b8beb1, power_component.cpp (Apache-2.0).
// The 10 A discharge curve is specific to Studica's ten-cell NiMH pack.
inline float estimated_charge(float volts)
{
  struct Point {float volts; float fraction;};
  constexpr std::array<Point, 11> curve{{
    {10.00f, 0.00f}, {10.30f, 0.04f}, {10.90f, 0.10f}, {11.20f, 0.16f},
    {11.65f, 0.30f}, {11.85f, 0.44f}, {12.00f, 0.58f}, {12.20f, 0.72f},
    {12.50f, 0.86f}, {12.90f, 0.94f}, {14.06f, 1.00f}}};
  const auto hi = std::lower_bound(
    curve.begin(), curve.end(), volts,
    [](Point p, float v) {return p.volts < v;});
  if (hi == curve.begin()) {return 0.0f;}
  if (hi == curve.end()) {return 1.0f;}
  const auto lo = hi - 1;
  const float t = (volts - lo->volts) / (hi->volts - lo->volts);
  return lo->fraction + t * (hi->fraction - lo->fraction);
}

inline State sample(Profile profile, bool success, float volts)
{
  State msg;
  const auto unknown = std::numeric_limits<float>::quiet_NaN();
  msg.location = "VMXPi supply";
  msg.temperature = msg.current = msg.charge = msg.capacity = msg.design_capacity = unknown;
  msg.voltage = msg.percentage = unknown;
  // Do not convert a failed read, a bench/USB rail or a disconnected
  // input into a plausible percentage. VMX external input is 6–16 V.
  if (profile == Profile::Disabled || !success || !std::isfinite(volts) ||
    volts < 6.0f || volts > 16.0f)
  {
    return msg;
  }
  msg.present = true;
  msg.voltage = volts;
  if (profile == Profile::StudicaNimh10s) {
    msg.power_supply_technology = State::POWER_SUPPLY_TECHNOLOGY_NIMH;
    msg.percentage = estimated_charge(volts);
  }
  return msg;
}

inline Alert alert(const State & msg)
{
  if (!msg.present) {return Alert::Unavailable;}
  if (msg.power_supply_technology == State::POWER_SUPPLY_TECHNOLOGY_NIMH) {
    if (msg.voltage <= 10.0f) {return Alert::Critical;}
    if (msg.percentage <= 0.20f) {return Alert::Low;}
  }
  return Alert::Normal;
}
}  // namespace studica_vmxpi_ros2::battery
