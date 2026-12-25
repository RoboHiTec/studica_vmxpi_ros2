# VMXPi battery telemetry

Phase 2 is a local software candidate. It has no charging, motor control, enable, or shutdown function. Hardware qualification is pending.

## What appears in ROS 2

After the existing physical VMX system successfully activates, a separate worker reads `power.GetSystemVoltage` through its existing HAL handle. It samples at 1 Hz using a steady clock. The 500 ms read deadline is unchanged. Both dashboards round the displayed values, for example `12.3V - 76%`. Warnings use the full readings. The control read and write methods do no battery work. Lifecycle exits attempt the existing motor stop and disable first, then stop the worker. Neither the standalone sensor observer nor the web server opens a HAL device.

The worker publishes `sensor_msgs/msg/BatteryState` on `/battery_state` with location `VMXPi supply`, queue depth one, and the read start time. This measures the supply rail. It cannot distinguish a battery from an external DC supply or detect charging. Current, capacity, temperature and charge in Ah remain unknown. A failed, thrown, nonfinite, out-of-window (outside 6–16 V) or late (500 ms or longer) read produces an unavailable sample with `present=false` and NaNs. This software window is a plausibility check. It does not set operating limits. A blocked HAL call cannot be interrupted by the sample deadline. Consumers must expire missing data.

## Profile selection

Choose the optional `hardware.battery_profile` field in a reviewed hardware profile. Existing profiles have no confirmed battery chemistry.

| Value | Behavior |
| --- | --- |
| `voltage_only` (default) | Report volts and leave the charge fraction unknown. |
| `studica_nimh_10s` | For the confirmed Studica 12 V ten-cell NiMH pack. Estimate charge from the [Studica 10 A curve](https://github.com/Studica-Robotics/ROS2/blob/3b8beb10e33b904659abb848742301526939dd02/src/studica_control/src/components/power_component.cpp). |
| `disabled` | Start no battery worker. Use when a separate battery monitor already owns this topic. |

The vendor curve interpolates between eleven points. Charge is a fraction from 0 to 1 on the wire. The display marks the estimate with ≈. Load and recent charging can significantly change the voltage. Never use this curve for an unidentified or different pack. At or below 20% estimated charge the ROS node logs a low warning. At or below 10.00 V on this pack it logs a critical warning. The node reports changes immediately, limits repeated warnings to one per 30 seconds, and logs recovery. These warnings are advisory. The local RoboHiTec OS card has independent configurable thresholds.

The Studica sensor and web observers require a single publisher and expire samples after two seconds. The PC adapter has its own eight-second freshness limit. Observation conveys no authorization or motor readiness.

## Isolated rehearsal

Use a disposable ROS 2 Humble environment with only loopback, private IPC, no hardware devices and a clean ROS home. Build with `-DBUILD_TESTING=ON -DSTUDICA_BATTERY_FIXTURE=ON`. The test source stays in the build tree and requires loopback-only networking. From a sourced workspace root with standard colcon paths, run

```sh
export ROS_LOCALHOST_ONLY=1 ROS_DOMAIN_ID=97
python3 src/studica_vmxpi_ros2/test/fixtures/battery_observation.py build/studica_vmxpi_ros2/battery_source
```

The source substitutes a synthetic read callback into the production monitor. Test the PC adapter separately using the matching RoboHiTec OS `tests/integration/vmx_battery_loopback.py` and the same executable path. Neither fixture accesses VMX hardware.

## Before any physical release

Require a qualified ARM64 build against the exact native SDK and driver. Verify the actual pack, independent voltage reference, single publisher, approved receiving manifest and behavior under varying load. Measure HAL concurrency, read latency, shutdown join time and supervisor deadlines with an authorized operator under the commissioning procedure. Keep all existing stop and commissioning gates. No physical test is part of this rehearsal.
