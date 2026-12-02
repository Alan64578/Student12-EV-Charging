# EV Charging Network (Student 12)

ROS 2 node `ev_charging_node` for the ELX4 Object Programming Smart City assignment. C++17, ROS 2 Lyrical.

## Contents

- `ev_charging_node/` - the package (headers, source, unit tests, config, launch file)
- `smart_city_bringup/config/ev_charging.yaml` - parameters used by the group and master launch files

## Build and test

Copy both folders into `~/smart_city_ws/src/smart_city/`, replacing the placeholder `ev_charging_node` folder, then:

```bash
cd ~/smart_city_ws
colcon build --packages-up-to ev_charging_node
colcon test --packages-select ev_charging_node
colcon test-result --verbose
source install/setup.bash
```

## Run

```bash
ros2 launch ev_charging_node ev_charging.launch.py      # standalone
ros2 launch smart_city_bringup utilities.launch.py      # Group C
ros2 launch smart_city_bringup master.launch.py         # whole city
```

## Interfaces

- Publishes `/charging/load` (ChargingLoad, 1 Hz)
- Subscribes `/energy/grid_status`, `/energy/demand`, `/parking/status`
- Services `/ev_charging/get_status`, `/ev_charging/set_strategy`
