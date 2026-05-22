from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, ExecuteProcess
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch.launch_description_sources import PythonLaunchDescriptionSource
from ament_index_python.packages import get_package_share_directory
import os

    
from launch.actions import TimerAction

def generate_launch_description():
    use_sim_time = DeclareLaunchArgument('use_sim_time', default_value='true')
    gui = DeclareLaunchArgument('gui', default_value='true')
    headless = DeclareLaunchArgument('headless', default_value='false')
    world_arg = DeclareLaunchArgument('world', default_value='empty.sdf')
    verbose = DeclareLaunchArgument('verbose', default_value='false')
    nav = DeclareLaunchArgument('nav', default_value='false')
    nav_mode = DeclareLaunchArgument('nav_mode', default_value='odom')
    map_file = DeclareLaunchArgument('map_file', default_value='')
    

    world_path = PathJoinSubstitution([
        get_package_share_directory('create_gazebo'),
        LaunchConfiguration('world')
    ])
    
    # Start Gazebo Harmonic (gz sim)
    gz_sim = ExecuteProcess(
        cmd=['gz', 'sim', '-r', LaunchConfiguration('world')],
        output='screen',
        additional_env={
            'GZ_SIM_RESOURCE_PATH': os.path.join(
                get_package_share_directory('create_gazebo'),
                'models'
            )
        }
    )

    # ros_gz_bridge for essential topics
    bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        parameters=[{
            'config_file': os.path.join(
                get_package_share_directory('create_gazebo'),
                'config', 'ros_gz_bridge.yaml'
            ),
            'qos_overrides./tf.publisher.reliability': 'reliable',
            'qos_overrides./tf.publisher.durability': 'volatile',
        }],
        output='screen'
    )

    # Spawn robot
    spawn_robot = Node(
        package='ros_gz_sim',
        executable='create',
        arguments=[
            '-name', 'robot',
            '-topic', 'robot_description',
            '-x', '0', '-y', '0', '-z', '0.05'
        ],
        output='screen'
    )

    spawn_robot_delayed = TimerAction(
        period=5.0,
        actions=[spawn_robot]
    )

    # Include spawn_create_2 launch (converted to Python)
    spawn_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(get_package_share_directory('create_gazebo'), 'launch', 'spawn_create_2.launch.py')
        ),
        launch_arguments={
            'nav': LaunchConfiguration('nav'),
            'nav_mode': LaunchConfiguration('nav_mode'),
            'map_file': LaunchConfiguration('map_file'),
            'world': LaunchConfiguration('world')
        }.items()
    )

    return LaunchDescription([
        use_sim_time, gui, headless, world_arg, verbose, nav, nav_mode, map_file,

        gz_sim,
        bridge,

        spawn_launch,   # FIRST: publishes robot_description

        spawn_robot_delayed     # AFTER: consumes it
    ])