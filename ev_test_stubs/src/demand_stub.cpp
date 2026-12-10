// AI-assisted (Claude, Opus 5.5) - see AI Usage section 'Test stand-ins for Students 8, 9 and 10' in the report
// Whole file. Test tool only, not part of the submitted node.
// demand_stub.cpp
// Test stand-in for Student 9 (energy demand). Publishes /energy/demand every second.
// e.g. ros2 param set /demand_stub trend PEAK
#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "smart_city_common/topics.hpp"
#include "smart_city_interfaces/msg/energy_demand.hpp"

using namespace std::chrono_literals;
using smart_city_interfaces::msg::EnergyDemand;

class DemandStub : public rclcpp::Node
{
public:
  DemandStub()
  : rclcpp::Node("demand_stub")
  {
    declare_parameter<bool>("enabled", true);
    declare_parameter<double>("current_demand_kw", 600.0);
    declare_parameter<double>("predicted_demand_kw", 650.0);
    declare_parameter<int64_t>("horizon_min", 15);
    declare_parameter<std::string>("trend", EnergyDemand::TREND_STABLE);
    pub_ = create_publisher<EnergyDemand>(
      smart_city::topics::ENERGY_DEMAND, smart_city::DEFAULT_QOS_DEPTH);
    timer_ = create_wall_timer(1s, [this]() {tick();});
  }

private:
  void tick()
  {
    if (!get_parameter("enabled").as_bool()) {
      return;
    }
    EnergyDemand msg;
    msg.stamp = now();
    msg.current_demand_kw = get_parameter("current_demand_kw").as_double();
    msg.predicted_demand_kw = get_parameter("predicted_demand_kw").as_double();
    msg.horizon_min = static_cast<uint32_t>(get_parameter("horizon_min").as_int());
    msg.trend = get_parameter("trend").as_string();
    msg.strategy = "stub";

    if (msg.trend != last_trend_) {
      RCLCPP_INFO(get_logger(), "Demand trend %s", msg.trend.c_str());
      last_trend_ = msg.trend;
    }
    pub_->publish(msg);
  }

  rclcpp::Publisher<EnergyDemand>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::string last_trend_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<DemandStub>());
  rclcpp::shutdown();
  return 0;
}
