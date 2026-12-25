// SPDX-License-Identifier: Apache-2.0
// Standalone isolated ROS rehearsal only. No HAL, motors or device access.
#include <net/if.h>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <thread>
#include <iostream>
#include <stdexcept>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "studica_vmxpi_ros2/battery_monitor.hpp"

int main(int argc, char ** argv)
{
  const auto * local = std::getenv("ROS_LOCALHOST_ONLY");
  if (!local || std::string(local) != "1") {return 2;}
  auto * interfaces = if_nameindex();
  if (!interfaces) {return 2;}
  const bool isolated = interfaces[0].if_name && std::string(interfaces[0].if_name) == "lo" &&
    !interfaces[1].if_name;
  if_freenameindex(interfaces);
  if (!isolated) {return 2;}
  rclcpp::init(argc, argv);
  namespace b = studica_vmxpi_ros2::battery;
  std::atomic<int> value{1120};
  {
    const auto pack = argc == 2 && std::string(argv[1]) == "voltage_only" ?
      b::Profile::VoltageOnly : b::Profile::StudicaNimh10s;
    b::Monitor source(pack, [&value](float & volts) {
      const int v = value.load();
      if (v == -2) {
        std::this_thread::sleep_for(std::chrono::milliseconds(520));
        volts = 13.0f;
        return true;
      }
      if (v == -1) {throw std::runtime_error("synthetic failure");}
      volts = static_cast<float>(v) / 100.0f;
      return v != 0;
    });
    int v;
    while (std::cin >> v) {value.store(v);}
  }
  rclcpp::shutdown();
  return 0;
}
