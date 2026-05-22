from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch.launch_description_sources import PythonLaunchDescriptionSource
from ament_index_python.packages import get_package_share_directory
import os

def generate_launch_description():
    nav_arg = DeclareLaunchArgument('nav', default_value='true')
    nav_mode_arg = DeclareLaunchArgument('nav_mode', default_value='odom')
    verbose_arg = DeclareLaunchArgument('verbose', default_value='false')

    gazebo_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(get_package_share_directory('create_gazebo'), 'launch', 'gazebo.launch.py')
        ),
        launch_arguments={
            'world': PathJoinSubstitution([get_package_share_directory('create_gazebo'), 'worlds', 'empty.world']),
            'nav': LaunchConfiguration('nav'),
            'nav_mode': LaunchConfiguration('nav_mode'),
            'verbose': LaunchConfiguration('verbose')
        }.items()
    )

    return LaunchDescription([
        nav_arg, nav_mode_arg, verbose_arg,
        gazebo_launch
    ])