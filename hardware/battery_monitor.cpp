// SPDX-License-Identifier: Apache-2.0
#include "studica_vmxpi_ros2/battery_monitor.hpp"

#include <chrono>
#include <utility>
#include "rclcpp/rclcpp.hpp"

namespace studica_vmxpi_ros2::battery
{
using namespace std::chrono_literals;

Monitor::Monitor(Profile profile, Read read)
{
  if (profile != Profile::Disabled) {
    worker_ = std::thread(&Monitor::run, this, profile, std::move(read));
  }
}

Monitor::~Monitor()
{
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stopping_ = true;
  }
  wake_.notify_one();
  if (worker_.joinable()) {worker_.join();}
}

void Monitor::run(Profile profile, const Read & read) noexcept
{
  try {
    // Do not inherit controller-manager name, parameter or topic remaps.
    auto options = rclcpp::NodeOptions().use_global_arguments(false)
      .start_parameter_services(false).start_parameter_event_publisher(false);
    rclcpp::Node node("vmx_battery", options);
    auto publisher = node.create_publisher<State>("/battery_state", rclcpp::QoS(1));
    bool initial = true;
    auto previous = Alert::Normal;
    auto next_warning = std::chrono::steady_clock::now();
    std::unique_lock<std::mutex> lock(mutex_);
    while (!stopping_ && rclcpp::ok()) {
      lock.unlock();
      float voltage = 0.0f;
      bool valid = false;
      const auto started = std::chrono::steady_clock::now();
      const auto stamp = node.now();
      try {
        valid = read(voltage);
      } catch (...) {
        valid = false;
      }
      const auto now = std::chrono::steady_clock::now();
      auto msg = sample(profile, valid && now - started < 500ms, voltage);
      msg.header.stamp = stamp;
      lock.lock();
      if (stopping_ || !rclcpp::ok()) {break;}
      lock.unlock();
      publisher->publish(msg);
      const auto level = alert(msg);
      if (initial || level != previous || now >= next_warning) {
        if (level == Alert::Unavailable) {
          RCLCPP_WARN(node.get_logger(), "VMXPi battery reading unavailable");
        } else if (level == Alert::Low) {
          RCLCPP_WARN(node.get_logger(), "Low battery %.2f V, estimated %.1f%%",
            msg.voltage, msg.percentage * 100.0);
        } else if (level == Alert::Critical) {
          RCLCPP_ERROR(node.get_logger(), "Critical battery voltage %.2f V", msg.voltage);
        } else if (!initial && previous != Alert::Normal) {
          RCLCPP_INFO(node.get_logger(), "Battery reading recovered at %.2f V", msg.voltage);
        }
        previous = level;
        initial = false;
        next_warning = now + 30s;
      }
      lock.lock();
      wake_.wait_until(lock, started + 1s, [this]() {return stopping_;});
    }
  } catch (const std::exception & error) {
    RCLCPP_ERROR(rclcpp::get_logger("vmx_battery"), "Battery monitor stopped: %s", error.what());
  }
}
}  // namespace studica_vmxpi_ros2::battery
