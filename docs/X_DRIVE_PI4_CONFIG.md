# X-Drive 22 Pi configuration reference

Use the [installation guide](X_DRIVE_PI4.md) for the procedure. This page
records the December 20, 2026 configuration so a maintainer can compare a
card with the build. The snippets are snapshots of that particular Pi.
They contain no passwords, host keys or per-robot calibration results.

## Release identity

| Item | Recorded value |
| --- | --- |
| Release | `studica-xdrive-pi4-vmx22-humble-20261220` |
| Device ID and hostname | `xdrive-963bdc48` |
| Classroom ID and hardware profile | `vmx_22` and `studica_x_drive_hw` |
| Raw SD image SHA-256 | `90f81fdf33ef18eaec2b87266bdfd5be57fe80f3b81b8d990eb57c4b7d592395` |
| ARM64 archive SHA-256 | `a50bfe32da3fbe44a8a5461ba91e9ea1ec3c8e621c8336aa036627e99a377e04` |
| Parent image, before assigning .22 | `5c26148a87b0915805fd9b76b84862f072059119973b1f98b4ccf06679ec4839` |
| Base factory image | `4185aa2fa0604694e92363bf2735774d8166cf703a20016b8fc628f1673b0259` |

The image and runtime are local development artifacts. The image receipt
records `cryptographic_signature_verified=false` and
`activation_authorized=false`. Check `evidence/factory-image.json` in the
release folder against `/etc/studica-factory-image.json` and
`/etc/studica/factory-image.json` on the Pi. The release manifest covers
the image and external evidence. `/opt/studica/xdrive/SHA256SUMS` covers
the runtime files only. Compare `/etc` separately.

## Operating system and startup

| Location | Configuration |
| --- | --- |
| Raspberry Pi 4 | Studica v2.2.0 RT, Ubuntu 22.04.4 LTS ARM64, kernel `5.15.92-rt57-rt+` with PREEMPT_RT |
| `/boot/firmware` | Read-only FAT volume `system-boot`. `config.txt` selects `kernel-rt.img`, `initrd-rt.img followkernel`, `arm_64bit=1`, SPI and I²C enabled. Keep the vendor firmware and kernel together. |
| `/` | ext4 volume `writable`. The boot command line selects `root=LABEL=writable rootfstype=ext4 rootwait`. |
| `/etc/machine-id` | Image value `uninitialized`. Check for a generated identity after first boot. |
| `studica-ssh-host-keys.service` | Generates missing SSH host keys before `ssh.service`. `/etc/ssh/sshd_config.d/10-studica-local-review.conf` allows `vmx` password login and disables root login. Change the initial password locally. |
| `studica-factory-status.service` | Runs `/usr/local/lib/studica/factory_status.py` as a status check. It requires the uncommissioned marker, a status-only receipt and no selected `/opt/studica/current`. |
| `/etc/studica-factory-uncommissioned` | Must remain present. `/etc/systemd/system/studica-autostart.service.d/10-factory.conf` sets `ConditionPathExists=!/etc/studica-factory-uncommissioned`. |
| `/opt/studica/xdrive` | Merged colcon install, inventory, README and maintenance scripts. The image leaves robot autostart uninstalled. Retained legacy releases under `/opt/studica` are inactive. |

Do not run the generic [autostart installer](ROBOT_AUTOSTART.md) or the
Stack spare-card procedure on this image. Installing a unit, selecting a
release or changing a verification flag cannot establish hardware acceptance.

## Wired network

`/etc/netplan/01-studica-network-manager.yaml` selects NetworkManager.
The second root-owned file, `/etc/netplan/90-xdrive-22.yaml`, is mode
`0600`. The image's ARM64 Netplan generator produced a connection named
`netplan-xdrive22`. Its rendered match accepts `eth0` or `end0`. The
passthrough rule narrows the Netplan name pattern. IPv4 is manual, with
duplicate address detection set to 2000 ms and no default route. The
rendered file is in `evidence/rendered-network.txt`.

```yaml
network:
  version: 2
  renderer: NetworkManager
  ethernets:
    xdrive22:
      match:
        name: "e*0"
      addresses: [192.168.2.22/24]
      dhcp4: false
      dhcp6: false
      accept-ra: false
      optional: true
      networkmanager:
        passthrough:
          match.interface-name: "eth0;end0;"
          connection.autoconnect-priority: "100"
          ipv4.never-default: "true"
          ipv4.dad-timeout: "2000"
```

## ROS environment and discovery

`/etc/studica/robot.env` is the per-device service environment. Its
`STUDICA_ROBOT_PROFILE` selection matters because
[robot.launch.py](../bringup/launch/robot.launch.py) defaults to the Stack.
The [runner](../scripts/studica_autostart) uses the Humble underlay and
the selected workspace. These values are configuration for a future
approved launch. No shell startup file globally selects the overlay.

```dotenv
# Wired X-Drive on classroom domain 22.
STUDICA_WORKSPACE=/opt/studica/xdrive
STUDICA_ROBOT_PROFILE=studica_x_drive_hw
STUDICA_PROFILE_ROOT=/etc/studica/profiles
STUDICA_LAUNCH_ARGS="use_lidar:=true use_camera:=false"
RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
CYCLONEDDS_URI=file:///etc/studica/cyclonedds.xml
LD_LIBRARY_PATH=/usr/local/lib/vmxpi
ROS_DOMAIN_ID=22
```

`/etc/studica/cyclonedds.xml` on the Pi binds loopback and the static local
IP. The companion is the PC at `192.168.2.10`. The PC's XML instead uses
its own interface and points to `192.168.2.22`. Never swap these files.

```xml
<?xml version="1.0" encoding="UTF-8"?>
<CycloneDDS xmlns="https://cdds.io/config">
  <Domain Id="22">
    <General>
      <AllowMulticast>false</AllowMulticast>
      <Interfaces>
        <NetworkInterface name="lo" priority="-10" multicast="false"/>
        <NetworkInterface address="192.168.2.22" multicast="false"/>
      </Interfaces>
    </General>
    <Discovery>
      <ParticipantIndex>auto</ParticipantIndex>
      <MaxAutoParticipantIndex>50</MaxAutoParticipantIndex>
      <Peers>
        <Peer Address="127.0.0.1"/>
        <Peer Address="192.168.2.10"/>
      </Peers>
    </Discovery>
  </Domain>
</CycloneDDS>
```

The domain-22 unicast port range is `12910:13011/udp`. For the configured
indices 0 through 50 the first port is `7410 + 250 × 22 = 12910` and the
last is `12910 + 2 × 50 + 1 = 13011`. See
[studica_set_domain.py](../scripts/studica_set_domain.py). Changing the
domain with that helper updates the environment file only. Peer XML,
addressing, PC enrollment, firewall and receipts must still agree.

### Preparing a different robot

Use the .22 configuration as a reference for an offline build. Keep its
released files intact. For each additional robot, record the following
before writing a card.

1. Allocate a separate hostname, device ID, dashboard ID, IP address and
   unused domain. Verify the controller, VMX mounting, panel and sensor
   layout on the new chassis.
2. Prepare a fresh first-login secret outside Git. Leave the machine ID
   uninitialized and let the Pi generate its own SSH host keys at boot.
3. Set the address and interface match in Netplan, the domain and hardware
   profile in the device environment, and the local address, domain and
   PC peer in the Pi's DDS file. Keep both commissioning gates false.
4. On the PC, prepare a separate roster key, manifest and DDS peer file.
   Review the launcher's explicit target list and calculate the new
   domain's UFW ports. An additional target requires its own enrollment.
5. Regenerate the device receipts, inventory and release checksums for
   that exact build. Repeat the offline checks and the first-boot review
   before commissioning. Keep one recovery card per device.

## Runtime and source inventory

The Pi uses `/opt/ros/humble`, the VMX library directory
`/usr/local/lib/vmxpi` and `/opt/studica/xdrive/install`. Use the following
on the Pi in a fresh shell to locate packages without launching hardware.

```bash
(
  source /opt/ros/humble/setup.bash
  source /opt/studica/xdrive/install/setup.bash
  for pkg in studica_vmxpi_ros2 studica_robot_monitor studica_drivers \
             studica_ros2_control mecanum_drive_controller ydlidar_ros2_driver \
             orbbec_camera orbbec_camera_msgs orbbec_description; do
    ros2 pkg prefix "$pkg"
  done
)
```

All nine should resolve to that merged install. The Humble mecanum
controller `2.54.1-1jammy.20261106.235011` is bundled in the overlay.
The base package lock `/etc/studica/rt-humble-package-lock.json` records
`ros-humble-diagnostic-updater` version `4.0.7-1jammy.20261106.185344`
for `arm64`.

The build used local working trees over `d295e98` for this package,
`e5e8c3f` for the monitor and `c74b1fa` for the drivers. See the
[dependency pins](../dependencies/hardware.repos). The hardware plugin
and five executables were cross-compiled with GCC 11 against the retained
ARM64 Humble sysroot. The dependency and message libraries came from the
ARM64 review bundle `0.1.0-dev-review.a1bd50f692c1`. The parent release's
`evidence/BUILD.md` and `evidence/source-revisions.json` record the inputs
and local edits. Checking out those base commits alone will omit changes.
Keep desktop builds separate from ARM64 artifacts.

## Chassis, controller and sensors

The device copies live in `/etc/studica/profiles/studica_x_drive_hw/`.
The packaged copies live in
`/opt/studica/xdrive/install/share/studica_vmxpi_ros2/config/profiles/studica_x_drive_hw/`.
The two source files below contain the full parameter sets, including
geometry, sensor positions and covariances. The comments about domain 21
record the original orientation measurement. ROS domain selection comes
from the environment and DDS files above.

| Source | Initial SHA-256 on .22 |
| --- | --- |
| [robot_profile.yaml](../bringup/config/profiles/studica_x_drive_hw/robot_profile.yaml) | `0e57e195cb9228f8c87fc8cfac60bd41176c3c06426bb86dedd5e8193343d712` |
| [robot_controllers.yaml](../bringup/config/profiles/studica_x_drive_hw/robot_controllers.yaml) | `b4d38add429c0e7f0de3e079f2ebb7b6797b91183aa85f87c50ddc9458adca0f` |

| Component | Configured value or behavior |
| --- | --- |
| Chassis | Four omni wheels, 0.260 m wheelbase and track, 0.360 × 0.360 m nominal footprint. Wheel radius 0.050 m before loaded-wheel calibration. |
| Visual and IMU | Chassis mesh yaw and `imu_yaw` each −π/2 rad. VMX +Y maps to body +X, VMX +X to body −Y and +Z remains up. The visual rotation and `chassis_link` → `imu_link` transform are separate. Do not add another static IMU transform. |
| Drive | `omni_base_controller` uses `mecanum_drive_controller/MecanumDriveController` at 25 Hz. [Launch helpers](../bringup/launch/_launch_helpers.py) inject the X-Drive controller radius as nominal wheel radius × √2. The physical radius stays 0.050 m in the hardware parameters. |
| Titan | CAN ID 42, `motor_freq=15600`, 1464 counts per rotation, `velocity_pid`, required `mcv2` PID with sensitivity 5. Speed scale 0.40, wheel speed ceiling 20 rad/s. |
| Odometry | Controller output `/omni_base_controller/odometry`. With default IMU odometry enabled, launch suppresses the controller's odometry TF so the filter owns it. The X-Drive filter uses both forward and lateral velocity. Inspect `/odom` and the `odom` → `base_footprint` → `base_link` chain. |
| IMU | `imu_sensor_broadcaster` uses `imu_sensor` and `imu_link`. The topic adapter exposes `/imu`. Mount yaw does not calibrate bias or drift. |
| LiDAR | YDLidar X2, vendor `params/X2.yaml`, `/dev/ttyUSB0` at 115200 baud. The [LiDAR launch](../bringup/launch/_lidar_hw.launch.py) selects `laser_scan_frame` for `/scan`. Verify the actual port and extrinsics on this chassis. |
| Camera | Orbbec packages are present. `use_camera:=false` leaves RGB, depth and camera info unavailable. |

### Motor and encoder mapping

These are the shipped assignments, pending physical confirmation. Left and
right refer to the vehicle facing forward along body +X.

| Wheel joint | Titan motor | Invert motor | Invert encoder |
| --- | ---: | --- | --- |
| `front_left_wheel_joint` | 2 | false | false |
| `rear_left_wheel_joint` | 3 | false | false |
| `front_right_wheel_joint` | 0 | true | false |
| `rear_right_wheel_joint` | 1 | true | false |

### Panel and commissioning limits

- DIO 8 reads E-stop OK. DIO 9 reads Start. DIO 12 drives the green
  Start LED and DIO 13 the red Stop LED. Stop OK and Reset are both
  `-1` (unwired). Debounce is 100 ms and safe release is 500 ms.
  This X-Drive uses a different panel from the four-button Stack.
- DIO 8 is a status input. Verify an independent means of removing motor
  power. Keep `independent_stop_verified=false` and
  `wheel_radius_calibrated=false` pending documented checks on this unit.
- Feedback warning and error thresholds are 100 and 250 ms. The profile
  disables Titan temperature as a safety input because of inconsistent units.
  Treat the reading as diagnostic only.
- The [safety supervisor](SAFETY_SUPERVISOR.md) owns the private stamped
  `/omni_base_controller/reference` input. The public application interface
  is `/cmd_vel`. Preserve exclusive ownership, physical enable, the 80 ms
  provenance limit, 250 ms supervisor limit and 500 ms drive ceiling.
  This controller uses the tighter `reference_timeout=0.36` seconds.
- Record actual wiring, stop behavior, watchdog, encoder signs, wheel
  calibration, TF, sensor freshness and timing in a unit-specific
  [acceptance record](PRODUCTION_ACCEPTANCE.md). A test on .21 cannot
  qualify .22.

## Evidence and limits

The release evidence includes filesystem and image readback checks,
the ARM64 network render, a network-isolated QEMU `raspi3b` boot to
`UNCOMMISSIONED` and a separate synthetic Humble DDS discovery test.
The emulated boot logged unsupported peripheral probes, SSSD dependencies
and a crash reporting failure. No physical Pi 4 boot, network connection,
live sensor measurements or motion qualification on .22 is recorded in
this release. See the [checklist](PRODUCTION_CHECKLIST.md) for follow-up.
