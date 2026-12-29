"""Render the description only. No launch, graph, controller or device access."""
from math import pi
from pathlib import Path
import xml.etree.ElementTree as ET

import pytest
import xacro
import yaml

ROOT = Path(__file__).resolve().parents[1]


def test_xdrive_alignment_is_local_to_the_visual_and_imu(tmp_path, monkeypatch):
    monkeypatch.setattr('ament_index_python.packages.get_package_share_directory', lambda _: str(ROOT))

    # Use only the native geometry bindings, just as the offline preview does.
    # Production Xacro deliberately rejects a hardware-only model in a simulator.
    ns = '{http://www.ros.org/wiki/xacro}'
    ET.register_namespace('xacro', ns[1:-1])
    source = ET.parse(ROOT / 'description/urdf/robot.urdf.xacro')
    geometry = ET.Element('robot', name='preview')
    for item in source.getroot():
        if item.tag in (ns + 'arg', ns + 'property', ns + 'robot_description'):
            geometry.append(item)
        elif item.tag == ns + 'include' and item.get('filename').endswith(
                ('/robot_description.urdf.xacro', '/robot.materials.xacro')):
            geometry.append(item)
    model = tmp_path / 'preview.xacro'
    ET.ElementTree(geometry).write(model)

    def render(profile):
        path = tmp_path / 'fixture.yaml'
        path.write_text(yaml.safe_dump(profile))
        xml = xacro.process_file(str(model),
                                 mappings={'profile_file': str(path)})
        return ET.fromstring(xml.toxml())

    def read(name):
        return yaml.safe_load((ROOT / 'bringup/config/profiles' / name / 'robot_profile.yaml').read_text())

    def origins(tree):
        return (tree.find("./link[@name='chassis_link']/visual/origin"),
                tree.find("./joint[@name='imu_link_joint']/origin"))

    hw = read('studica_x_drive_hw')
    current = render(hw)
    historical = read('studica_x_drive_hw')
    del historical['xacro']['chassis_mesh_yaw']
    historical['xacro']['imu_yaw'] = 0.0
    previous = render(historical)
    for actual, old in zip(origins(current), origins(previous)):
        assert list(map(float, actual.get('rpy').split())) == pytest.approx([0, 0, -pi / 2])
        assert list(map(float, old.get('rpy').split())) == [0, 0, 0]
        actual.set('rpy', old.get('rpy'))
    # Everything else, including collision, scan, wheels and frame parents, is identical.
    assert ET.tostring(current) == ET.tostring(previous)
    for origin in origins(render(read('studica_x_drive'))):
        assert float(origin.get('rpy').split()[-1]) == 0.0
    hw['xacro']['use_chassis_mesh'] = False
    assert float(origins(render(hw))[0].get('rpy').split()[-1]) == 0.0
