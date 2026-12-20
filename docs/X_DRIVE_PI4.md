# Install X-Drive 22 on a Raspberry Pi 4

Use this procedure for the **wired X-Drive at 192.168.2.22** with the VMX
**+Y arrow pointing forward** and +Z up. The December 20 image boots to
`UNCOMMISSIONED`. Success at first boot means you can identify the Pi,
verify the files and reach the PC over Ethernet. The wheels and hardware
ROS nodes stay off. An offline robot card is expected at this stage.

[Image and configuration reference](X_DRIVE_PI4_CONFIG.md) ·
[PC setup](#4-check-the-classroom-pc) ·
[Troubleshooting](#troubleshooting-and-rollback)

| Device | Wired IPv4 | ROS domain | RoboHiTec OS entry | Use |
| --- | --- | --- | --- | --- |
| Classroom PC | `192.168.2.10/24` | Per session | `127.0.0.1:8080` | Dashboard and RViz |
| **New X-Drive** | **`192.168.2.22/24`** | **22** | `vmx_22` | Observation and RViz enrollment |
| Existing X-Drive | `192.168.2.21` | 21 | `vmx_21` | Separate robot and calibration |
| Existing Stack 4WD | `192.168.2.173` | 78 | `physical_robot` | Manifest ID `studica_stack_173` |

Keep the existing robots' profiles, network files and firewall rules intact.
The IP suffix does not generally determine the ROS domain. For example,
the Stack uses 78. The hardware profile for both X-Drives is
`studica_x_drive_hw`. The simulation profile is `studica_x_drive`.

## 1. Verify the release on the PC

Use the local release directory below on the build workstation. On another
PC, obtain the complete release folder from the instructor and use its path.
The raw image and private login material are stored outside Git.

```bash
cd "$HOME/studica_ws/release-artifacts/studica-xdrive-pi4-vmx22-humble-20261220" &&
  sha256sum --strict -c SHA256SUMS
```

Every file must pass. Check the image name and compare its digest with the
[recorded digest](X_DRIVE_PI4_CONFIG.md#release-identity). This is an
unsigned development build. A matching hash checks file integrity only.

| Artifact | Purpose |
| --- | --- |
| `studica-xdrive-pi4-vmx22-humble-20261220.img` | Complete bootable SD image, 16,415,343,104 bytes |
| `studica-xdrive-pi4-vmx22-humble-20261220-arm64.tar.gz` | Copy of the preinstalled `/opt/studica/xdrive` tree. It omits the OS, network and identity files in `/etc`. |
| `README.md`, `SHA256SUMS` and `evidence/` | Local instructions, integrity checks, boot log, rendered network and offline tests |

**Use one card for this identity.** The earlier image without `vmx22` in its
name has the same hostname and initial login, with no domain assignment.
Keep it offline. For a second Pi, provision a new device identity and login,
assign an unused IP and ROS domain, and prepare a separate PC enrollment.
Changing only the domain leaves the other identifiers in place.

## 2. Prepare the card and network

1. Reserve `192.168.2.10` for the PC on the classroom router. Confirm
   `192.168.2.22` is unused and excluded from DHCP allocation. The Pi
   assigns its own address. This build uses the wired LAN without a
   configured default gateway, DNS server or classroom Wi-Fi credentials.
2. Set aside the original card for rollback. Insert a **spare 32 GB or
   larger microSD** in the PC. Identify the card by model and capacity
   with `lsblk -o PATH,MODEL,SERIAL,SIZE,FSTYPE,MOUNTPOINTS`.
3. In Raspberry Pi Imager choose **Use custom**, select the `vmx22`
   `.img` and check the destination. Writing erases that card. Skip OS
   customization to preserve the image settings. Let Imager verify the
   write and eject the card.
4. With the Pi powered off, insert the card. Attach the display, keyboard
   and wired Ethernet. Keep motor power isolated and the E-stop engaged
   throughout these checks. Leave Start untouched.

## 3. Check the Pi locally

Log in at the Pi console as `vmx`. Obtain the temporary password from the
instructor privately and change it at the first login prompt. Store the new
password outside the repository. Run these checks **on the Pi**.

```bash
hostname
uname -m
uname -r
cat /etc/os-release
ip -br -4 address
ip route get 192.168.2.10
nmcli -f NAME,DEVICE,TYPE connection show --active
python3 /usr/local/lib/studica/factory_status.py
sudo cat /etc/studica-factory-image.json
systemctl is-active studica-factory-status.service
systemctl is-active studica-autostart.service
```

| Check | Expected result |
| --- | --- |
| Host and kernel | `xdrive-963bdc48`, `aarch64`, `5.15.92-rt57-rt+`, Ubuntu 22.04.4 |
| Network | `netplan-xdrive22` on `eth0` or `end0`. The route to `.10` uses source `192.168.2.22`. |
| Factory status | `UNCOMMISSIONED`, device `xdrive-963bdc48`, model `studica_x_drive_hw`, `activation_authorized` false |
| Factory receipt | `robot_id` is `vmx_22`, `domain_id` is 22 and `startup_mode` is `status_only` |
| Services | Factory status is active. Robot autostart is inactive or absent. Its check can return a nonzero exit status. |

**Stop here** if the identity differs, the status is `BLOCKED`, the receipt
allows activation, or a hardware runtime is active. Retain the logs and
review the image with the instructor. Keep the factory marker in place.

Check the runtime files and both profile copies. The robot configuration
directory requires elevated read access. These commands start no ROS nodes.

```bash
cd /opt/studica/xdrive && sha256sum --quiet -c SHA256SUMS
sudo python3 /opt/studica/xdrive/scripts/studica_set_domain.py
sudo cat /etc/studica/robot.env /etc/studica/cyclonedds.xml
profile=studica_x_drive_hw
for file in robot_profile.yaml robot_controllers.yaml; do
  sudo cmp "/etc/studica/profiles/$profile/$file" \
    "/opt/studica/xdrive/install/share/studica_vmxpi_ros2/config/profiles/$profile/$file"
done
sudo grep -E 'chassis_mesh_yaw|imu_yaw|wheel_radius_calibrated|independent_stop_verified' \
  "/etc/studica/profiles/$profile/robot_profile.yaml"
```

On the original card the inventory and `cmp` checks succeed silently.
Expect `ROS_DOMAIN_ID=22`, both yaw values `-1.5707963267948966` and
both verification flags `false`. A later approved calibration may change
the device copy. Compare it with its own commissioning record before
considering any replacement.

For remote access, first record the Pi's public host key fingerprint
at its console.

```bash
systemctl is-active ssh.service
ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub
```

## 4. Check the classroom PC

Run these on the **PC**. The route should use `enp0s31f6` with source
`192.168.2.10`. At the first SSH prompt compare the fingerprint with the
one shown on the Pi. Stop on any unexpected host key.

```bash
ip -br -4 address show dev enp0s31f6
ip route get 192.168.2.22
ssh vmx@192.168.2.22 hostname
sudo ufw status numbered
```

**Pending at handoff** — If the following inbound rule is missing, the PC
administrator can add it once. It covers the configured Cyclone DDS
participant indices 0–50 on domain 22. Keep the existing rules for domains
21 and 78. Recheck the numbered list afterwards.

```bash
sudo ufw allow in on enp0s31f6 from 192.168.2.22 to 192.168.2.10 port 12910:13011 proto udp comment 'Studica X-Drive DDS 22'
sudo ufw status numbered
```

Open [RoboHiTec OS](http://127.0.0.1:8080/) on the PC and sign in.
In **My Robots**, select **Studica X-Drive (192.168.2.22)**. Verify
domain 22, Cyclone DDS and peer discovery. The PC configuration already
contains this entry. Avoid creating another card. For restoration, see
`docs/setup/x-drive-pi4-22.md` in the RoboHiTec OS repository. The PC
uses `~/.config/robohitec/classroom.json`, `vmx-22.json` and
`vmx-22-dds.xml` in the same directory.

**This completes the status-only installation.** The new target has no
drive or navigation approval. The separate commissioning work below
requires an operator and hardware evidence.

## 5. Verify observations after commissioning

Proceed only when the instructor has separately qualified this robot and
started its approved hardware runtime. Use the **Terminal** tab on the
`vmx_22` page. It inherits that target's DDS profile. Stop if the domain
or middleware differs. A plain SSH shell does not inherit the service
environment.

```bash
printenv ROS_DOMAIN_ID RMW_IMPLEMENTATION CYCLONEDDS_URI
```

Expect `22`, `rmw_cyclonedds_cpp` and the `vmx-22-dds` profile or its
generated local copy. These bounded read-only checks use standard topic names.

```bash
ros2 topic list --no-daemon --spin-time 2
ros2 topic info /imu --verbose --no-daemon --spin-time 2
timeout 8s ros2 topic echo /imu --once --qos-reliability best_effort --field header
timeout 8s ros2 topic echo /scan --once --qos-reliability best_effort --field header
timeout 8s ros2 topic echo /odom --once --field header
timeout 6s ros2 run tf2_ros tf2_echo base_link imu_link
```

Check advancing timestamps, frame IDs and diagnostics in the dashboard.
Open RViz with fixed frame `odom` when odometry is available. Check the
robot model, TF and laser scan together. The chassis front should align
with red +X. Sensor +Y should map to body +X and +Z should remain up.
Check the transforms from `imu_link` and `laser_scan_frame` at message
time. A single sample or a static transform cannot establish a fresh data
stream. The camera is disabled, so empty RGB and depth panels are expected.

## Troubleshooting and rollback

| Symptom | What to check |
| --- | --- |
| No `.22` on Ethernet | At the console, check `ip -br link`, `nmcli device status` and `sudo journalctl -b -u NetworkManager --no-pager -n 50`. Check the interface match, cable, subnet and address conflict. |
| SSH works but no topics | Check factory status first. After commissioning, check both unicast peers, the PC address and UFW rule, domain 22, clock alignment, publisher presence and QoS. |
| Card missing or wrong model | Confirm the PC is running the launcher that knows `vmx_22`. Check the exact roster ID, manifest, peer XML and profile. Preserve the other entries. |
| Wrong robot in RViz | Close that view. Recheck the selected card, domain and peer before inspecting TF. Keep this robot's mounting parameters separate from wheel calibration and IMU drift. |
| Unexpected service or failed inventory | Collect `sudo journalctl -b -u studica-factory-status.service --no-pager` and the failed checks. Leave motor power isolated. |

To roll back, keep the stop engaged, shut down the Pi with
`sudo systemctl poweroff`, wait for shutdown, disconnect power and refit
the original card. Check its identity before reconnecting Ethernet. Keep
the failed card and its diagnostics. Reverting the PC enrollment is a
separate operation. Never deploy the same image to another robot.
