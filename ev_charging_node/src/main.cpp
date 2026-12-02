#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "ev_charging_node/ev_charging.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ev_charging_node::EvChargingNode>());
  rclcpp::shutdown();
  return 0;
}
