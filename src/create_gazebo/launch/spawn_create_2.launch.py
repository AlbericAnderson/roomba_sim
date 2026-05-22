from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, GroupAction
from launch.substitutions import LaunchConfiguration
from launch.conditions import IfCondition          # <-- import this
from launch_ros.actions import Node
from launch.launch_description_sources import PythonLaunchDescriptionSource
from ament_index_python.packages import get_package_share_directory
import os

def generate_launch_description():
    nav_arg = DeclareLaunchArgument('nav', default_value='false')
    nav_mode_arg = DeclareLaunchArgument('nav_mode', default_value='odom')
    map_file_arg = DeclareLaunchArgument('map_file', default_value='')
    world_arg = DeclareLaunchArgument('world', default_value='empty.sdf')

    # Include robot description (assuming create_description is ROS2 compatible)
    robot_description_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(get_package_share_directory('create_description'), 'launch', 'create_2.launch.py')
        ),
        launch_arguments={
            'world': LaunchConfiguration('world')
        }.items()
    )

    # Navigation stack (if enabled)
    nav_group = GroupAction(
        condition=IfCondition(LaunchConfiguration('nav')),   # <-- fixed line
        actions=[
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource(
                    os.path.join(get_package_share_directory('create_navigation'), 'launch', 'navigation.launch.py')
                ),
                launch_arguments={
                    'nav_mode': LaunchConfiguration('nav_mode'),
                    'map_file': LaunchConfiguration('map_file')
                }.items()
            )
        ]
    )

    return LaunchDescription([
        nav_arg, nav_mode_arg, map_file_arg,
        robot_description_launch,
        nav_group
    ])