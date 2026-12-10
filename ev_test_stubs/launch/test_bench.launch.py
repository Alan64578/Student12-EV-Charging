# AI-assisted (Claude, Opus 5.5) - see AI Usage section 'Test stand-ins for Students 8, 9 and 10' in the report
# Whole file. Test tool only, not part of the submitted node.
"""Test bench: ev_charging + stand-ins for Students 8, 9, 10 + the registry stub.

    ros2 launch ev_test_stubs test_bench.launch.py
    ros2 launch ev_test_stubs test_bench.launch.py grid_utilization:=1150.0
    ros2 launch ev_test_stubs test_bench.launch.py demand_trend:=PEAK parking_occupancy:=100.0

Change the inputs while it runs with  ros2 param set /grid_stub utilization 900.0  etc.
"""
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def stub(executable, parameters):
    return Node(
        package='ev_test_stubs',
        executable=executable,
        name=executable,
        parameters=[parameters],
        output='screen',
        emulate_tty=True,
    )


def generate_launch_description():
    ev_config = os.path.join(
        get_package_share_directory('ev_charging_node'), 'config', 'ev_charging.yaml')

    return LaunchDescription([
        DeclareLaunchArgument(
            'grid_utilization', default_value='600.0',
            description='Grid utilisation in kW (capacity 1000): >850 STRESSED, >1000 LOAD_SHEDDING'),
        DeclareLaunchArgument(
            'demand_trend', default_value='STABLE',
            description='FALLING, STABLE, RISING or PEAK'),
        DeclareLaunchArgument(
            'parking_occupancy', default_value='50.0',
            description='Car park occupancy in % (100 = FULL)'),

        # The node under test
        Node(
            package='ev_charging_node',
            executable='ev_charging',
            name='ev_charging',
            parameters=[ev_config],
            output='screen',
            emulate_tty=True,
        ),

        # Stand-ins for the upstream nodes
        stub('grid_stub', {
            'utilization': ParameterValue(LaunchConfiguration('grid_utilization'), value_type=float),
        }),
        stub('demand_stub', {
            'trend': LaunchConfiguration('demand_trend'),
        }),
        stub('parking_stub', {
            'occupancy_pct': ParameterValue(
                LaunchConfiguration('parking_occupancy'), value_type=float),
        }),

        # Answers /system/register until the real dashboard (Student 21) exists
        Node(
            package='smart_city_common',
            executable='registry_stub',
            name='registry_stub',
            output='screen',
            emulate_tty=True,
        ),
    ])
