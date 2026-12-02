#include "ev_charging_node/ev_charging.hpp"

#include <chrono>
#include <functional>
#include <sstream>
#include <string>
#include <utility>

#include "smart_city_common/topics.hpp"
#include "smart_city_interfaces/msg/heartbeat.hpp"

using namespace std::chrono_literals;
using std::placeholders::_1;
using std::placeholders::_2;

namespace ev_charging_node
{
static const char kStatusService[] = "/ev_charging/get_status";
static const char kStrategyService[] = "/ev_charging/set_strategy";

EvChargingNode::EvChargingNode(const rclcpp::NodeOptions & options)
: rclcpp::Node("ev_charging", options)
{
  initialize();
  registerNode();
}

void EvChargingNode::initialize()
{
  // Parameters (values come from the yaml file)
  student_id_ = static_cast<int>(declare_parameter<int64_t>("student_id", 12));
  publish_rate_hz_ = declare_parameter<double>("publish_rate_hz", 1.0);
  num_slow_ = static_cast<int>(declare_parameter<int64_t>("num_slow_chargers", 10));
  num_fast_ = static_cast<int>(declare_parameter<int64_t>("num_fast_chargers", 4));
  num_ultra_fast_ = static_cast<int>(declare_parameter<int64_t>("num_ultra_fast_chargers", 2));
  balanced_cap_kw_ = declare_parameter<double>("balanced_cap_kw", 250.0);
  load_shedding_pct_ = declare_parameter<double>("load_shedding_pct", 40.0);
  relax_delay_s_ = declare_parameter<double>("relax_delay_s", 5.0);
  default_occupancy_pct_ = declare_parameter<double>("default_occupancy_pct", 30.0);
  battery_kwh_ = declare_parameter<double>("battery_kwh", 60.0);
  sim_speed_ = declare_parameter<double>("sim_speed", 60.0);

  if (publish_rate_hz_ <= 0.0) {
    RCLCPP_WARN(get_logger(), "publish_rate_hz must be > 0, using 1.0");
    publish_rate_hz_ = 1.0;
  }
  if (relax_delay_s_ < 0.0) {
    RCLCPP_WARN(get_logger(), "relax_delay_s can't be negative, using 5.0");
    relax_delay_s_ = 5.0;
  }
  if (sim_speed_ < 0.0) {
    RCLCPP_WARN(get_logger(), "sim_speed can't be negative, using 60.0");
    sim_speed_ = 60.0;
  }
  default_occupancy_pct_ = clampPercent(default_occupancy_pct_);
  param_cb_handle_ = add_on_set_parameters_callback(
    std::bind(&EvChargingNode::onParameters, this, _1));

  network_ = std::make_unique<ChargingNetwork>(
    num_slow_, num_fast_, num_ultra_fast_, battery_kwh_);
  strategy_ = std::make_unique<UnrestrictedStrategy>();

  load_pub_ = create_publisher<ChargingLoad>(
    smart_city::topics::CHARGING_LOAD, smart_city::DEFAULT_QOS_DEPTH);

  // Inputs from Students 10, 9 and 8 (Observer).
  grid_sub_ = create_subscription<GridStatus>(
    smart_city::topics::GRID_STATUS, smart_city::DEFAULT_QOS_DEPTH,
    std::bind(&EvChargingNode::onGridStatus, this, _1));
  demand_sub_ = create_subscription<EnergyDemand>(
    smart_city::topics::ENERGY_DEMAND, smart_city::DEFAULT_QOS_DEPTH,
    std::bind(&EvChargingNode::onEnergyDemand, this, _1));
  parking_sub_ = create_subscription<ParkingStatus>(
    smart_city::topics::PARKING_STATUS, smart_city::DEFAULT_QOS_DEPTH,
    std::bind(&EvChargingNode::onParkingStatus, this, _1));

  status_srv_ = create_service<GetStatus>(
    kStatusService, std::bind(&EvChargingNode::onGetStatus, this, _1, _2));
  strategy_srv_ = create_service<SetStrategy>(
    kStrategyService, std::bind(&EvChargingNode::onSetStrategy, this, _1, _2));

  last_update_ = now();
  const auto period = std::chrono::duration<double>(1.0 / publish_rate_hz_);
  update_timer_ = create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(period), [this]() {update();});
  heartbeat_timer_ = create_wall_timer(1s, [this]() {publishHealth();});

  RCLCPP_INFO(
    get_logger(), "%s started (student %d, %.1f Hz, %d chargers, max %.0f kW)",
    get_name(), student_id_, publish_rate_hz_, network_->chargerCount(),
    network_->maxLoadKw());
}

void EvChargingNode::update()
{
  updateSessions();

  GridConditions g = currentConditions();
  if (!manual_override_) {
    chooseStrategy(g);
  }

  rate_limit_pct_ = strategy_->rateLimitPct(g);
  total_load_kw_ = network_->totalLoadKw(rate_limit_pct_);

  last_update_ = now();
  publishData();
}

void EvChargingNode::updateSessions()
{
  const double hours = (1.0 / publish_rate_hz_) * sim_speed_ / 3600.0;
  const int left = network_->chargeFor(hours, rate_limit_pct_);
  if (left > 0) {
    RCLCPP_INFO(
      get_logger(), "%d car(s) finished charging, %d done so far", left,
      network_->completedSessions());
  }

  double occupancy = default_occupancy_pct_;
  if (isFresh(have_parking_, parking_time_)) {
    occupancy = clampPercent(latest_parking_.occupancy_pct);
  }
  const int wanted = static_cast<int>(occupancy / 100.0 * network_->chargerCount() + 0.5);
  network_->addArrivals(wanted);
}

GridConditions EvChargingNode::currentConditions() const
{
  GridConditions g;
  if (isFresh(have_grid_, grid_time_)) {
    g.gridMode = latest_grid_.mode;
    // GridStatus.msg says to key on the overload flag
    if (latest_grid_.overload) {
      g.gridMode = GridStatus::MODE_LOAD_SHEDDING;
    }
  }
  g.demandPeak = isFresh(have_demand_, demand_time_) &&
    latest_demand_.trend == EnergyDemand::TREND_PEAK;
  g.fullLoadKw = network_->totalLoadKw(100.0);
  return g;
}

void EvChargingNode::chooseStrategy(const GridConditions & g)
{
  const std::string wanted = pickStrategy(g);
  const std::string current = strategy_->name();

  if (wanted == current) {
    waiting_to_relax_ = false;
    return;
  }

  if (strictness(wanted) > strictness(current)) {
    setStrategy(makeStrategy(wanted, balanced_cap_kw_, load_shedding_pct_));
    waiting_to_relax_ = false;
    return;
  }

  if (!waiting_to_relax_) {
    waiting_to_relax_ = true;
    relax_start_ = now();
    return;
  }
  if ((now() - relax_start_).seconds() >= relax_delay_s_) {
    setStrategy(makeStrategy(wanted, balanced_cap_kw_, load_shedding_pct_));
    waiting_to_relax_ = false;
  }
}

void EvChargingNode::setStrategy(std::unique_ptr<ChargingStrategy> s)
{
  if (!s) {
    return;
  }
  RCLCPP_INFO(
    get_logger(), "Strategy: %s -> %s", strategy_->name().c_str(), s->name().c_str());
  strategy_ = std::move(s);
}

void EvChargingNode::publishData()
{
  ChargingLoad msg;
  msg.stamp = now();
  msg.active_sessions = static_cast<unsigned int>(network_->activeSessions());
  msg.total_load_kw = total_load_kw_;
  msg.rate_limit_pct = rate_limit_pct_;
  msg.strategy = strategy_->name();
  load_pub_->publish(msg);
}

void EvChargingNode::registerNode()
{
  smart_city::NodeDescription description;
  description.node_name = get_name();
  description.student_id = student_id_;
  description.published_topics = {smart_city::topics::CHARGING_LOAD};
  description.subscribed_topics = {
    smart_city::topics::GRID_STATUS,
    smart_city::topics::ENERGY_DEMAND,
    smart_city::topics::PARKING_STATUS};

  system_ = std::make_unique<smart_city::SystemServices>(this, std::move(description));
  system_->startRegistration();
}

void EvChargingNode::publishHealth()
{
  using smart_city_interfaces::msg::Heartbeat;
  std::string status = Heartbeat::STATUS_DEGRADED;
  if (isFresh(have_grid_, grid_time_)) {
    status = Heartbeat::STATUS_OK;
  }
  system_->publishHeartbeat(status);
}

void EvChargingNode::onGridStatus(const GridStatus::ConstSharedPtr msg)
{
  // Only log when the mode changes, not every second
  if (!have_grid_ || latest_grid_.mode != msg->mode) {
    RCLCPP_INFO(get_logger(), "Grid mode: %s", msg->mode.c_str());
  }
  latest_grid_ = *msg;
  have_grid_ = true;
  grid_time_ = now();
}

void EvChargingNode::onEnergyDemand(const EnergyDemand::ConstSharedPtr msg)
{
  if (!have_demand_ || latest_demand_.trend != msg->trend) {
    RCLCPP_INFO(get_logger(), "Demand trend: %s", msg->trend.c_str());
  }
  latest_demand_ = *msg;
  have_demand_ = true;
  demand_time_ = now();
}

void EvChargingNode::onParkingStatus(const ParkingStatus::ConstSharedPtr msg)
{
  if (!have_parking_ || latest_parking_.availability != msg->availability) {
    RCLCPP_INFO(
      get_logger(), "Parking: %s (%.0f%% full)", msg->availability.c_str(),
      msg->occupancy_pct);
  }
  latest_parking_ = *msg;
  have_parking_ = true;
  parking_time_ = now();
}

void EvChargingNode::onGetStatus(
  const std::shared_ptr<GetStatus::Request> /*request*/,
  std::shared_ptr<GetStatus::Response> response)
{
  std::string grid = "none";
  std::string demand = "none";
  std::string parking = "none";
  if (isFresh(have_grid_, grid_time_)) {
    grid = latest_grid_.mode;
  }
  if (isFresh(have_demand_, demand_time_)) {
    demand = latest_demand_.trend;
  }
  if (isFresh(have_parking_, parking_time_)) {
    parking = latest_parking_.availability;
  }

  std::ostringstream text;
  text << "sessions=" << network_->activeSessions() << "/" << network_->chargerCount()
    << ", finished=" << network_->completedSessions()
    << ", avg_soc=" << static_cast<int>(network_->averageSocPct()) << "%"
    << ", load=" << total_load_kw_ << " kW"
    << ", rate_limit=" << rate_limit_pct_ << "%"
    << ", strategy=" << strategy_->name()
    << (manual_override_ ? " (manual)" : " (auto)")
    << ", grid=" << grid << ", demand=" << demand << ", parking=" << parking
    << ", registered=" << (system_ && system_->isRegistered() ? "yes" : "no");

  response->node_name = get_name();
  response->healthy = true;
  response->status_text = text.str();
  response->last_update = last_update_;
}

void EvChargingNode::onSetStrategy(
  const std::shared_ptr<SetStrategy::Request> request,
  std::shared_ptr<SetStrategy::Response> response)
{
  if (request->strategy_name == "Auto") {
    manual_override_ = false;
    response->success = true;
    response->active_strategy = strategy_->name();
    RCLCPP_INFO(get_logger(), "Manual override off");
    return;
  }

  std::unique_ptr<ChargingStrategy> s =
    makeStrategy(request->strategy_name, balanced_cap_kw_, load_shedding_pct_);
  if (!s) {
    response->success = false;
    response->active_strategy = strategy_->name();
    RCLCPP_WARN(
      get_logger(), "Unknown strategy '%s' (use Unrestricted, Balanced, LoadShedding or Auto)",
      request->strategy_name.c_str());
    return;
  }

  manual_override_ = true;
  setStrategy(std::move(s));
  response->success = true;
  response->active_strategy = strategy_->name();
}

rcl_interfaces::msg::SetParametersResult EvChargingNode::onParameters(
  const std::vector<rclcpp::Parameter> & parameters)
{
  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;
  for (const auto & p : parameters) {
    const std::string name = p.get_name();
    if ((name == "relax_delay_s" || name == "sim_speed") && p.as_double() < 0.0) {
      result.successful = false;
      result.reason = name + " can't be negative";
    } else if (name == "relax_delay_s") {
      relax_delay_s_ = p.as_double();
    } else if (name == "default_occupancy_pct") {
      default_occupancy_pct_ = clampPercent(p.as_double());
    } else if (name == "sim_speed") {
      sim_speed_ = p.as_double();
    } else if (name == "student_id" || name == "publish_rate_hz" ||
      name == "num_slow_chargers" || name == "num_fast_chargers" ||
      name == "num_ultra_fast_chargers" || name == "balanced_cap_kw" ||
      name == "load_shedding_pct" || name == "battery_kwh")
    {
      result.successful = false;
      result.reason = name + " can only be set at start-up";
    }
  }
  return result;
}

bool EvChargingNode::isFresh(bool received, const rclcpp::Time & when) const
{
  return received && (now() - when).seconds() <= smart_city::STALE_AFTER_S;
}

}
