# VMXPi battery Phase 3 validation

**Stationary validation, 2026-12-25** — A native Ubuntu 22.04 ARM64 Humble build passed 20 ELF loading checks and was activated on a commissioned X-Drive under operator-approved maintenance. A verified backup and the previous prefix were retained. Only the battery polling interval differed in the package source from the earlier 2 Hz installation. The ROS clock still timestamps the observation, and the steady clock schedules each one-second period.

The client selected an authenticated LAN chrony source on the PC with the existing Ubuntu pool as fallback. Two 65-second PC checks received 130 standard BatteryState messages and 3,242 dynamic joint states. All ages were nonnegative, with maximum ages of 13.36 ms for battery and 111.24 ms for joints. The E-stop was latched, wheel speeds and commands were zero, and no drive command publishers were observed. The two windows had median VMXPi supply readings of 11.974 V and 11.945 V. Charge estimates were 55.62% and 52.88%. These observations do not establish accuracy under load or qualify driving.

## Initial assessment before installation

### Commissioned X-Drive

The operator identified the installed pack by label as **Studica 12 V NiMH, 10 cells, 3000 mAh**. This matches the optional `studica_nimh_10s` profile. The rating is nominal. It cannot establish current voltage, remaining capacity, or state of charge. The operator had no independent reading available.

Read-only SSH checks used the previously recorded host identity. Ubuntu 22.04 AArch64, ROS 2 Humble, a dedicated ROS domain and the Cyclone DDS configuration were present. The active control process referenced the Studica workspace. The installed plugin had no dynamic reference to `VMXPower::GetSystemVoltage`. The VMXPi library itself exports it. A 51-topic graph observation found no BatteryState topic. A second, bounded 4.8-second subscription received five messages each on `/diagnostics` and `/diagnostics_agg`, with no battery voltage fields and zero publishers on `/battery_state`. No battery supply was exposed in sysfs. The Pi undervoltage alarm cannot supply pack voltage. No second HAL instance was opened.

The installed profile and controller file hashes matched before and after the read-only check. Service identity and start time were unchanged. The individual PC manifest for this connection lacks the battery topic. No robot profile, system service, connection manifest, live website, or RideAim setting was changed.

## Isolated software results

- The local Phase 1 driver over `c74b1fa` and Phase 2 platform over `efac94d` were cross-compiled using GCC 11.4, the cached ARM64 Humble headers and the robot-matched VMXPi SDK. This was a component build with strict linker checks. The native release recipe was not run.
- The SDK header set and VMXPi HAL shared library matched the robot by SHA-256. Of 40 external loader dependencies, 35 matched the original sysroot. The final emulation mounted verified read-only copies of the robot’s loader, libc, libm, libgcc_s and libstdc++ inside the isolated test. All 40 then matched. The newly built driver and plugin remain separate candidate artifacts.
- Under QEMU user emulation the ARM64 plugin resolved with immediate symbol binding, without creating a hardware instance. All four battery unit tests passed. An offline copy of the robot profile passed both default and NiMH validation. Only the battery setting differed in the generated control XML.
- In a loopback-only network, the ARM64 production monitor with a synthetic reader sent BatteryState over Cyclone DDS to the PC adapter. It handled voltage-only mode, 11.20 V at approximately 16%, 10.00 V at 0%, failed and slow reads, exceptions, recovery and shutdown. Chrome confirmed the 11.20 V low warning on the card and live preview. Discovery and the card connection used a disposable fixture. All numerical readings in this paragraph were simulated.

## Remaining checks

A qualified independent measurement is still needed to establish voltage accuracy. Verify HAL timing and shutdown under the existing safety requirements. Do not infer physical performance from the simulation. See [battery telemetry](VMX_BATTERY.md) for the profile and warning rules.
