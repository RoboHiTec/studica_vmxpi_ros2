"""Private-network Humble rehearsal using only synthetic battery readings."""

import os
import socket
import subprocess
import sys
import time

import rclpy
from sensor_msgs.msg import BatteryState
from rclpy.qos import qos_profile_sensor_data

from studica_robot_platform.sensor_observer import SensorObserver


def main():
    if os.environ.get("ROS_LOCALHOST_ONLY") != "1" or {n for _, n in socket.if_nameindex()} != {"lo"}:
        raise RuntimeError("Requires an isolated loopback-only network namespace")
    rclpy.init()
    node = SensorObserver()
    stamps = []
    node.create_subscription(
        BatteryState, "/battery_state",
        lambda msg: stamps.append(msg.header.stamp.sec + msg.header.stamp.nanosec / 1e9),
        qos_profile_sensor_data,
    )

    def check(voltage=None, percentage=None, low=False, critical=False):
        end = time.monotonic() + 7
        while time.monotonic() < end:
            rclpy.spin_once(node, timeout_sec=0.1)
            status = node.status()
            assert status["armed"] is None and status["ready"] is False
            data = status["diagnostics"]
            if (data["battery_voltage"] == voltage and data["battery_percentage"] == percentage
                    and data.get("battery_low", False) == low
                    and data.get("battery_critical", False) == critical):
                print("PASS observer", voltage, percentage, low, critical)
                return
        raise AssertionError(data)

    try:
        with subprocess.Popen([sys.argv[1]], stdin=subprocess.PIPE, text=True) as source:
            try:
                check(11.2, 16, low=True)
                deadline = time.monotonic() + 6
                while len(stamps) < 4 and time.monotonic() < deadline:
                    rclpy.spin_once(node, timeout_sec=0.1)
                intervals = [b - a for a, b in zip(stamps, stamps[1:])]
                assert len(intervals) >= 3 and all(0.95 <= dt <= 1.1 for dt in intervals), intervals
                print("PASS battery cadence seconds", intervals)
                for code, expected in [(1000, (10, 0, True, True)), (0, ()), (1210, (12.1, 65))]:
                    print(code, file=source.stdin, flush=True)
                    check(*expected)
            finally:
                source.stdin.close()
                source.wait(timeout=5)
            assert source.returncode == 0
        check()
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
