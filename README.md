# EV Charging Network (Student 12)

## Contents

- `ev_charging_node/` - the package (headers, source, unit tests, config, launch file)
- `smart_city_bringup/config/ev_charging.yaml` - parameters used by the group and master launch files

## Design

- `Charger` is an abstract base class with `SlowCharger` (7 kW), `FastCharger` (50 kW) and `UltraFastCharger` (150 kW). Each one gives its own power rating and target battery level.
- `ChargingNetwork` holds 16 chargers in a `std::vector<std::unique_ptr<Charger>>` and works out the total load through the base pointer.
- `ChargingStrategy` is an interface with `UnrestrictedStrategy`, `BalancedStrategy` (250 kW cap) and `LoadSheddingStrategy` (40%).
- `EvChargingNode` inherits from `rclcpp::Node`, `SmartCityComponent` and `SystemNode`. It owns the network and the active strategy and does all the ROS 2 work.
- The domain classes have no ROS 2 code, so they are built as a separate library and unit tested with GoogleTest.

## UML Class Diagram

![UML class diagram](uml/ev_charging_uml.drawio.png)

Source file: [`uml/ev_charging_uml.drawio`](uml/ev_charging_uml.drawio.png)

## Pattern justification

- **Observer:** the node subscribes to `/energy/grid_status`, `/energy/demand` and `/parking/status`. Each callback only stores the latest message. The timer then combines them once a second, so a callback never blocks.
- **Strategy:** the charging policy changes at run time with the grid. The node holds the active policy in a `std::unique_ptr<ChargingStrategy>` and only calls `rateLimitPct()`, so a new policy is one new class and `update()` stays the same. A stricter policy is applied straight away and a less strict one only after 5 s, so the strategy does not flip back and forth.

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
