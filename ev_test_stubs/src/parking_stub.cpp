// AI-assisted (Claude, Opus 5.5) - see AI Usage section 'Test stand-ins for Students 8, 9 and 10' in the report
// Whole file. Test tool only, not part of the submitted node.
// parking_stub.cpp
// Test stand-in for Student 8 (parking). Publishes /parking/status every second.
// e.g. ros2 param set /parking_stub occupancy_pct 100.0
#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "smart_city_common/topics.hpp"
#include "smart_city_interfaces/msg/parking_status.hpp"

using namespace std::chrono_literals;
using smart_city_interfaces::msg::ParkingStatus;

class ParkingStub : public rclcpp::Node
{
public:
  ParkingStub()
  : rclcpp::Node("parking_stub")
  {
    declare_parameter<bool>("enabled", true);
    declare_parameter<int64_t>("total_spaces", 200);
    declare_parameter<double>("occupancy_pct", 50.0);
    pub_ = create_publisher<ParkingStatus>(
      smart_city::topics::PARKING_STATUS, smart_city::DEFAULT_QOS_DEPTH);
    timer_ = create_wall_timer(1s, [this]() {tick();});
  }

private:
  void tick()
  {
    if (!get_parameter("enabled").as_bool()) {
      return;
    }
    double pct = get_parameter("occupancy_pct").as_double();
    if (pct < 0.0) {
      pct = 0.0;
    }
    if (pct > 100.0) {
      pct = 100.0;
    }
    const auto total = static_cast<uint32_t>(get_parameter("total_spaces").as_int());

    ParkingStatus msg;
    msg.stamp = now();
    msg.total_spaces = total;
    msg.occupancy_pct = pct;
    msg.available_spaces = static_cast<uint32_t>(total * (100.0 - pct) / 100.0 + 0.5);
    if (pct >= 100.0) {
      msg.availability = ParkingStatus::AVAILABILITY_FULL;
    } else if (pct >= 85.0) {
      msg.availability = ParkingStatus::AVAILABILITY_LOW;
    } else if (pct >= 50.0) {
      msg.availability = ParkingStatus::AVAILABILITY_MEDIUM;
    } else {
      msg.availability = ParkingStatus::AVAILABILITY_HIGH;
    }

    if (msg.availability != last_availability_) {
      RCLCPP_INFO(
        get_logger(), "Parking %s (%.0f%% occupied, %u free)", msg.availability.c_str(), pct,
        msg.available_spaces);
      last_availability_ = msg.availability;
    }
    pub_->publish(msg);
  }

  rclcpp::Publisher<ParkingStatus>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::string last_availability_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ParkingStub>());
  rclcpp::shutdown();
  return 0;
}
