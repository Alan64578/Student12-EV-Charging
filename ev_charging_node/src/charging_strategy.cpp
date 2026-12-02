#include "ev_charging_node/charging_strategy.hpp"

#include "ev_charging_node/charger.hpp"

namespace ev_charging_node
{
double UnrestrictedStrategy::rateLimitPct(const GridConditions & /*g*/) const
{
  return 100.0;
}

std::string UnrestrictedStrategy::name() const
{
  return "Unrestricted";
}

BalancedStrategy::BalancedStrategy(double capKw)
: capKw_(capKw)
{
}

double BalancedStrategy::rateLimitPct(const GridConditions & g) const
{
  if (g.fullLoadKw <= capKw_) {
    return 100.0;
  }
  return clampPercent(capKw_ / g.fullLoadKw * 100.0);
}

std::string BalancedStrategy::name() const
{
  return "Balanced";
}

LoadSheddingStrategy::LoadSheddingStrategy(double ratePct)
: ratePct_(clampPercent(ratePct))
{
}

double LoadSheddingStrategy::rateLimitPct(const GridConditions & /*g*/) const
{
  return ratePct_;
}

std::string LoadSheddingStrategy::name() const
{
  return "LoadShedding";
}

std::string pickStrategy(const GridConditions & g)
{
  if (g.gridMode == "LOAD_SHEDDING") {
    return "LoadShedding";
  }
  if (g.gridMode == "STRESSED" || g.demandPeak) {
    return "Balanced";
  }
  return "Unrestricted";
}

int strictness(const std::string & strategyName)
{
  if (strategyName == "LoadShedding") {
    return 2;
  }
  if (strategyName == "Balanced") {
    return 1;
  }
  return 0;
}

std::unique_ptr<ChargingStrategy> makeStrategy(
  const std::string & strategyName, double balancedCapKw, double sheddingPct)
{
  if (strategyName == "Unrestricted") {
    return std::make_unique<UnrestrictedStrategy>();
  }
  if (strategyName == "Balanced") {
    return std::make_unique<BalancedStrategy>(balancedCapKw);
  }
  if (strategyName == "LoadShedding") {
    return std::make_unique<LoadSheddingStrategy>(sheddingPct);
  }
  return nullptr;
}

}
