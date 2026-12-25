// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include "studica_vmxpi_ros2/battery.hpp"

namespace studica_vmxpi_ros2::battery
{
// Owns no device. The active hardware plugin supplies its existing HAL handle.
class Monitor final
{
public:
  using Read = std::function<bool(float &)>;
  Monitor(Profile profile, Read read);
  ~Monitor();
  Monitor(const Monitor &) = delete;
  Monitor & operator=(const Monitor &) = delete;

private:
  void run(Profile profile, const Read & read) noexcept;
  std::mutex mutex_;
  std::condition_variable wake_;
  bool stopping_{false};
  std::thread worker_;
};
}  // namespace studica_vmxpi_ros2::battery
