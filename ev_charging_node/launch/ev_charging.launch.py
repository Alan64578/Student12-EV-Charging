"""Run this node on its own (with the registry stub so registration can be tested).

    ros2 launch ev_charging_node ev_charging.launch.py
    ros2 launch ev_charging_node ev_charging.launch.py with_registry:=false
"""
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('ev_charging_node'), 'config', 'ev_charging.yaml')
    return LaunchDescription([
        DeclareLaunchArgument(
            'with_registry', default_value='true',
            description='Also start the development registry stub (/system/register)'),
        Node(
            package='ev_charging_node',
            executable='ev_charging',
            name='ev_charging',
            parameters=[config],
            output='screen',
            emulate_tty=True,
        ),
        Node(
            package='smart_city_common',
            executable='registry_stub',
            name='registry_stub',
            output='screen',
            emulate_tty=True,
            condition=IfCondition(LaunchConfiguration('with_registry')),
        ),
    ])
