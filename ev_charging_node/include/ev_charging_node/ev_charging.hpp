#ifndef EV_CHARGING_NODE__EV_CHARGING_HPP_
#define EV_CHARGING_NODE__EV_CHARGING_HPP_

#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"

#include "smart_city_common/smart_city_component.hpp"
#include "smart_city_common/system_node.hpp"
#include "smart_city_common/system_services.hpp"
#include "smart_city_interfaces/msg/charging_load.hpp"
#include "smart_city_interfaces/msg/energy_demand.hpp"
#include "smart_city_interfaces/msg/grid_status.hpp"
#include "smart_city_interfaces/msg/parking_status.hpp"
#include "smart_city_interfaces/srv/get_status.hpp"
#include "smart_city_interfaces/srv/set_strategy.hpp"

#include "ev_charging_node/charging_network.hpp"
#include "ev_charging_node/charging_strategy.hpp"

namespace ev_charging_node
{
class EvChargingNode
  : public rclcpp::Node,
  public smart_city::SmartCityComponent,
  public smart_city::SystemNode
{
public:
  explicit EvChargingNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

  // SmartCityComponent
  void initialize() override;
  void update() override;
  void publishData() override;

  // SystemNode
  void registerNode() override;
  void publishHealth() override;

private:
  using ChargingLoad = smart_city_interfaces::msg::ChargingLoad;
  using GridStatus = smart_city_interfaces::msg::GridStatus;
  using EnergyDemand = smart_city_interfaces::msg::EnergyDemand;
  using ParkingStatus = smart_city_interfaces::msg::ParkingStatus;
  using GetStatus = smart_city_interfaces::srv::GetStatus;
  using SetStrategy = smart_city_interfaces::srv::SetStrategy;

  // Subscription callbacks (Observer)
  void onGridStatus(const GridStatus::ConstSharedPtr msg);
  void onEnergyDemand(const EnergyDemand::ConstSharedPtr msg);
  void onParkingStatus(const ParkingStatus::ConstSharedPtr msg);

  void onGetStatus(
    const std::shared_ptr<GetStatus::Request> request,
    std::shared_ptr<GetStatus::Response> response);
  void onSetStrategy(
    const std::shared_ptr<SetStrategy::Request> request,
    std::shared_ptr<SetStrategy::Response> response);
  rcl_interfaces::msg::SetParametersResult onParameters(
    const std::vector<rclcpp::Parameter> & parameters);

  // Steps done in update()
  void updateSessions();
  GridConditions currentConditions() const;
  void chooseStrategy(const GridConditions & g);
  void setStrategy(std::unique_ptr<ChargingStrategy> s);

  bool isFresh(bool received, const rclcpp::Time & when) const;

  // Parameters from config/ev_charging.yaml
  int student_id_ = 12;
  double publish_rate_hz_ = 1.0;
  int num_slow_ = 10;
  int num_fast_ = 4;
  int num_ultra_fast_ = 2;
  double balanced_cap_kw_ = 250.0;
  double load_shedding_pct_ = 40.0;
  double relax_delay_s_ = 5.0;
  double default_occupancy_pct_ = 30.0;
  double battery_kwh_ = 60.0;
  double sim_speed_ = 60.0;

  std::unique_ptr<ChargingNetwork> network_;
  std::unique_ptr<ChargingStrategy> strategy_;
  bool manual_override_ = false;
  bool waiting_to_relax_ = false;
  rclcpp::Time relax_start_{0, 0, RCL_ROS_TIME};
  double rate_limit_pct_ = 100.0;
  double total_load_kw_ = 0.0;

  // Latest messages from the other nodes
  GridStatus latest_grid_;
  EnergyDemand latest_demand_;
  ParkingStatus latest_parking_;
  bool have_grid_ = false;
  bool have_demand_ = false;
  bool have_parking_ = false;
  rclcpp::Time grid_time_{0, 0, RCL_ROS_TIME};
  rclcpp::Time demand_time_{0, 0, RCL_ROS_TIME};
  rclcpp::Time parking_time_{0, 0, RCL_ROS_TIME};
  rclcpp::Time last_update_{0, 0, RCL_ROS_TIME};

  rclcpp::Publisher<ChargingLoad>::SharedPtr load_pub_;
  rclcpp::Subscription<GridStatus>::SharedPtr grid_sub_;
  rclcpp::Subscription<EnergyDemand>::SharedPtr demand_sub_;
  rclcpp::Subscription<ParkingStatus>::SharedPtr parking_sub_;
  rclcpp::Service<GetStatus>::SharedPtr status_srv_;
  rclcpp::Service<SetStrategy>::SharedPtr strategy_srv_;
  rclcpp::TimerBase::SharedPtr update_timer_;
  rclcpp::TimerBase::SharedPtr heartbeat_timer_;
  rclcpp::node_interfaces::OnSetParametersCallbackHandle::SharedPtr param_cb_handle_;

  // Registration and heartbeat helper from smart_city_common
  std::unique_ptr<smart_city::SystemServices> system_;
};

}

#endif
