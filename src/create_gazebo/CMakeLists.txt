cmake_minimum_required(VERSION 3.5)
project(create_gazebo)

add_compile_options(-std=c++17 -Wall -Wextra)

find_package(ament_cmake REQUIRED)
find_package(create_msgs REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)

# Gazebo Harmonic (Ignition) packages
find_package(ros_gz REQUIRED)          # provides ros_gz_bridge, ros_gz-sim8
find_package(gz-sim8 REQUIRED)
find_package(gz-transport13 REQUIRED)
find_package(gz-msgs10 REQUIRED)

# Include directories – only local include, headers from dependencies are pulled via target_link
include_directories(include)

#-----------------------------------------------------------------------------
# Gazebo plugins
#-----------------------------------------------------------------------------
# Bumper plugin
add_library(create_bumper_model_plugin SHARED
    src/plugins/bumper_model_plugin.cpp
)
ament_target_dependencies(create_bumper_model_plugin
    "rclcpp"
    "create_msgs"
    "std_msgs"
    "nav_msgs"
    "gz-sim8"
    "gz-transport13"
    "gz-msgs10"
    "tf2"
    "tf2_geometry_msgs"
)

# Cliff sensor plugin
add_library(create_cliff_sensor_plugin SHARED
    src/plugins/cliff_sensor_plugin.cpp
)
ament_target_dependencies(create_cliff_sensor_plugin
    "rclcpp"
    "std_msgs"
    "gz-sim8"
    "gz-transport13"
    "gz-msgs10"
)

# Light sensor plugin
add_library(create_light_sensor_plugin SHARED
    src/plugins/light_sensor_plugin.cpp
)
ament_target_dependencies(create_light_sensor_plugin
    "rclcpp"
    "std_msgs"
    "gz-sim8"
    "gz-transport13"
    "gz-msgs10"
)

# TODO: Cliff model plugin (not yet ported to ROS2 – uncomment when ready)
# add_library(create_cliff_model_plugin SHARED
#     src/plugins/cliff_model_plugin.cpp
# )
# ament_target_dependencies(create_cliff_model_plugin
#     "rclcpp"
#     "create_msgs"
#     "std_msgs"
#     "gz-sim8"
#     "gz-transport13"
#     "gz-msgs10"
# )

#-----------------------------------------------------------------------------
# Install targets and resources
#-----------------------------------------------------------------------------
install(
    TARGETS
        create_bumper_model_plugin
        create_cliff_sensor_plugin
        create_light_sensor_plugin
        # create_cliff_model_plugin   # uncomment when ready
    DESTINATION lib/${PROJECT_NAME}
)

install(
    DIRECTORY
        config
        launch
        worlds
        models
        maps
    DESTINATION share/${PROJECT_NAME}
)

ament_package()