# Time synchronization on a physical VMXPi

Use Ubuntu's packaged chrony as the only time client. No separate ROS clock publisher or custom synchronization protocol is needed. Use ROS 2 system time on physical nodes (`use_sim_time:=false`). Gazebo nodes follow simulation time. Use steady time for controller and watchdog deadlines. Preserve message stamps and device time domains.

## Image preparation

The runtime manifest selects `chrony` and the Humble diagnostic updater. Use `deployment/config/chrony.conf` as the client template during offline image preparation. The template uses two or more sources, 32–64 second polling and rejects replies taking 155 ms or more, based on the commissioned X-Drive network. Select a reachable trusted LAN time source or school NTP configuration for other networks. Do not assume this delay cutoff works at every venue. The template disables serving NTP to other machines. The Ubuntu startup step policy is for initial acquisition on an RTC-less Pi. Ensure the clock has settled before starting ROS or recording a bag. Do not restart or step clocks during operation.

Keep a rollback copy of the previous service package and configuration. Only switch on a secured, idle machine in an approved maintenance window. Check `chronyd -p`, `systemctl is-active chrony`, `chronyc tracking` and `chronyc sources -n`. An active service alone does not establish synchronization. Loss of internet must not block startup. Mark time verification incomplete until sources return.

## Observation

Check the PC separately. Compare system clocks in RoboHiTec OS **Card settings → SSH and time sync → Check time**. Inspect real headers on the receiving PC using `ros2 topic echo /dynamic_joint_states --once --field header` and `ros2 topic echo /battery_state --once --field header`. Check `ros2 topic hz /battery_state` with a single publisher. The new source targets 1 Hz. Charge remains a fraction of 1 in `sensor_msgs/msg/BatteryState`.

The hardware monitor reports `Robot/Compute/Joint timestamps` on the standard `/diagnostics` topic, using the ROS 2 diagnostic updater on the host where that monitor runs. A robot-side test alone cannot qualify PC delivery. Repeat receiver age tests across several polls. A negative age is a failed check, even if very small. Check for mismatched time sources, asymmetric Wi-Fi delay or unstable links before navigation.

References include the [ROS 2 clock design](https://design.ros2.org/articles/clock_and_time.html) and [chrony configuration manual](https://chrony-project.org/doc/4.2/chrony.conf.html).

## Optional authenticated classroom time source

A site can provision a dedicated chronyd instance on a synchronized PC with
clock control disabled (`-x`). Bind to the classroom interface and restrict
both access and firewall rules to the enrolled robot. Provision a distinct
symmetric NTP key on the two endpoints outside version control. Keep the
key files private. The PC must remain independently synchronized.

On the robot, keep the external pool as fallback and add the authenticated
LAN source to the client configuration with `key` and `prefer`. Use site
values for the address, port and key ID. Review source selection for mixed
authenticated and unauthenticated sources. The template requires two
selectable sources, so one isolated PC alone will not establish time.
Check `chronyc ntpdata` for authentication and `chronyc sources -n` for
selection. Verify the offset again after the source stabilizes. Neither the
student installer nor the dashboard provisions these host settings.
