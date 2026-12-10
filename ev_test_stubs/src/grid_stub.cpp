// AI-assisted (Claude, Opus 5.5) - see AI Usage section 'Test stand-ins for Students 8, 9 and 10' in the report
// Whole file. Test tool only, not part of the submitted node.
// grid_stub.cpp
// Test stand-in for Student 10 (power grid). Publishes /energy/grid_status every second.
// Mode works the same as ScenarioPublisher::publishGrid() in the scenario_publishers package.
// e.g. ros2 param set /grid_stub utilization 1150.0
#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "smart_city_common/topics.hpp"
#include "smart_city_interfaces/msg/grid_status.hpp"

using namespace std::chrono_literals;
using smart_city_interfaces::msg::GridStatus;

class GridStub : public rclcpp::Node
{
public:
  GridStub()
  : rclcpp::Node("grid_stub")
  {
    declare_parameter<bool>("enabled", true);
    declare_parameter<double>("capacity", 1000.0);
    declare_parameter<double>("utilization", 600.0);
    pub_ = create_publisher<GridStatus>(
      smart_city::topics::GRID_STATUS, smart_city::DEFAULT_QOS_DEPTH);
    timer_ = create_wall_timer(1s, [this]() {tick();});
  }

private:
  void tick()
  {
    if (!get_parameter("enabled").as_bool()) {
      return;
    }
    GridStatus msg;
    msg.stamp = now();
    msg.capacity = get_parameter("capacity").as_double();
    msg.utilization = get_parameter("utilization").as_double();
    msg.overload = msg.utilization > msg.capacity;
    msg.mode = msg.overload ? GridStatus::MODE_LOAD_SHEDDING :
      (msg.utilization > 0.85 * msg.capacity ? GridStatus::MODE_STRESSED :
      GridStatus::MODE_NORMAL);
    msg.shed_level = msg.overload ? 1 : 0;

    if (msg.mode != last_mode_) {
      RCLCPP_INFO(
        get_logger(), "Grid %s (%.0f / %.0f kW)", msg.mode.c_str(), msg.utilization,
        msg.capacity);
      last_mode_ = msg.mode;
    }
    pub_->publish(msg);
  }

  rclcpp::Publisher<GridStatus>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::string last_mode_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<GridStub>());
  rclcpp::shutdown();
  return 0;
}
