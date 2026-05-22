# Roomba Create Simulator

Simulation environment for the [iRobot Create](https://edu.irobot.com/what-we-offer/for-educators/create-program) platform (Roomba Create 2). The robot spawns in a maze world inside **Gazebo Harmonic**, can be driven over ROS 2, and is intended as a base for navigation and higher-level control experiments.

This repository was migrated from the original [create_simulator](https://github.com/nnarain/create_simulator) stack (ROS 1 + Gazebo Classic). Sub-repositories that originally targeted ROS 1 (`create_robot`, `libcreate`, `create_navigation`) have been ported or vendored for ROS 2.

## Status

| Component | State |
|-----------|--------|
| **ROS 2 Jazzy** on Ubuntu 24.04 | Tested |
| **Gazebo Harmonic** (`gz sim`) | Tested |
| Launch Create 2 in maze world | Working |
| Teleop via `/cmd_vel` | Working |
| Autonomous navigation (Nav2) | Present but not verified end-to-end |
| Hardware driver (`create_driver`) | Ported; simulation does not use the serial driver |

**Verified workflow:** build the workspace, launch the maze simulation, and move the robot by publishing `geometry_msgs/msg/Twist` on `/cmd_vel`.

## Requirements

- **OS:** Ubuntu (24.04 was used for testing)
- **ROS 2:** [Jazzy](https://docs.ros.org/en/jazzy/Installation/Ubuntu-Install-Debs.html)
- **Simulation:** [Gazebo Harmonic](https://gazebosim.org/docs/harmonic/install_ubuntu/) and `ros-jazzy-ros-gz` (bridge + `ros_gz_sim`)

Install packages:

```bash
sudo apt update
sudo apt install -y \
  ros-jazzy-desktop \
  ros-jazzy-ros-gz \
  ros-jazzy-robot-state-publisher \
  ros-jazzy-xacro \
  python3-colcon-common-extensions \
  python3-rosdep
```

Initialize `rosdep` once if you have not already:

```bash
sudo rosdep init   # skip if already done
rosdep update
```

## Workspace layout

Colcon workspace (example: `roomba_sim/`):

```
roomba_sim/
├── src/                    # this repository
│   ├── create_gazebo/      # Gazebo worlds, plugins, launch files, ros_gz bridge
│   ├── create_simulator/   # meta-package (depends on create_gazebo)
│   ├── create_robot/       # URDF, messages, bringup, hardware driver
│   ├── create_navigation/  # Nav2 configs and launch (WIP)
│   └── libcreate/          # C++ library for physical Create/Roomba (serial)
├── build/
└── install/
└── log/
```

### Packages

| Package | Role |
|---------|------|
| **create_gazebo** | Harmonic simulation: maze/empty worlds, custom Gazebo plugins (bumper, cliff, light), `ros_gz_bridge` config, spawn and sim launch files |
| **create_description** | Create 2 URDF/xacro and `robot_state_publisher` launch |
| **create_robot** | ROS 2 driver stack for a real robot (`create_driver` uses `libcreate`) |
| **create_navigation** | Nav2 bringup, costmaps, and point-cloud processing (from original ROS 1 stack; integration not fully tested) |
| **libcreate** | Low-level serial API for Create 1/2 and compatible Roombas |
| **create_simulator** | Convenience meta-package that pulls in `create_gazebo` |

## Build

```bash
cd ~/path/to/roomba_sim
rosdep install --from-paths src --ignore-src -r -y
colcon build --symlink-install
source install/setup.bash
```

Rebuild after changing URDF, launch files, or Gazebo plugins.

## Quick start (maze + cmd_vel)

**Terminal 1 — simulation**

```bash
source install/setup.bash
ros2 launch create_gazebo maze.launch.py nav:=false
```

`nav:=false` skips the Nav2 stack so only Gazebo, the bridge, and the robot are started (matches the tested setup). Omit or set `nav:=true` only when experimenting with autonomous navigation (not tested).

**Terminal 2 — drive forward**

```bash
source install/setup.bash
ros2 topic pub /cmd_vel geometry_msgs/msg/Twist \
  "{linear: {x: 0.2, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.0}}"
```

**Turn in place (example)**

```bash
ros2 topic pub /cmd_vel geometry_msgs/msg/Twist \
  "{linear: {x: 0.0, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.5}}"
```

Use `Ctrl+C` in the publisher terminal to stop sending velocity. The diff-drive plugin listens on the Gazebo `/cmd_vel` topic, bridged to ROS as `/cmd_vel`.

### Other launch entry points

| Launch file | Description |
|-------------|-------------|
| `create_gazebo maze.launch.py` | Maze world (default starter environment) |
| `create_gazebo empty_world.launch.py` | Empty world |
| `create_gazebo gazebo.launch.py` | Core sim: `gz sim`, bridge, spawn Create 2; pass `world:=...` |

Example — empty world:

```bash
ros2 launch create_gazebo empty_world.launch.py nav:=false
```

## ROS ↔ Gazebo topics

Bridging is defined in `create_gazebo/config/ros_gz_bridge.yaml`. Topics exposed to ROS include:

| Topic | Message | Notes |
|-------|---------|--------|
| `/cmd_vel` | `geometry_msgs/msg/Twist` | Velocity command (primary control interface in sim) |
| `/odom` | `nav_msgs/msg/Odometry` | Wheel odometry from diff-drive plugin |
| `/tf` | `tf2_msgs/msg/TFMessage` | `odom` → `base_footprint` |
| `/clock` | `rosgraph_msgs/msg/Clock` | Simulation time |
| `/imu/data` | `sensor_msgs/msg/Imu` | On-board IMU |
| `/sim/wall` | `sensor_msgs/msg/LaserScan` | Wall IR / lidar proxy |
| `/sim/*_cliff` | `std_msgs/msg/Bool` | Cliff sensors |
| `/bumper_contact` | `ros_gz_interfaces/msg/Contacts` | Bumper contacts |

Joint states are bridged separately in `create_description/launch/create_2.launch.py` for `robot_state_publisher`.

## Migration notes

- **ROS 1 → ROS 2:** Launch files are Python (`*.launch.py`); build uses `ament_cmake` / `colcon`. Legacy XML launch files under `create_gazebo/launch/` were removed.
- **Gazebo Classic → Harmonic:** Worlds are SDF 1.8; robot plugins use `gz-sim-*` system plugins (e.g. `DiffDrive`, `OdometryPublisher`). Custom plugins in `create_gazebo` target `gz-sim8` / `gz-transport13` / `gz-msgs10`.
- **Robot model:** `create_robot` (Autonomy Lab) provides URDF and messages; simulation uses Gazebo plugins in `create_base_gazebo.urdf.xacro`, not the serial `create_driver` node.

## Roadmap / known gaps

- End-to-end **Nav2** navigation in the maze (launch exists; not confirmed working on Jazzy + Harmonic).
- **Cliff model plugin** is commented out in `create_gazebo/CMakeLists.txt` pending full ROS 2 / Harmonic port.
- **Hardware bringup** (`create_bringup`, joy teleop) is available from upstream `create_robot` but is separate from the Gazebo workflow above.

## Upstream / credits

- Original simulator: [nnarain/create_simulator](https://github.com/nnarain/create_simulator)
- Navigation stack: [nnarain/create_navigation](https://github.com/nnarain/create_navigation)
- Robot driver and URDF: [AutonomyLab/create_robot](https://github.com/AutonomyLab/create_robot)
- Serial library: [AutonomyLab/libcreate](https://github.com/AutonomyLab/libcreate)

## License

BSD — see [LICENSE](./LICENSE)