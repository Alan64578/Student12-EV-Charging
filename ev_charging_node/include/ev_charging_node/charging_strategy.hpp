#ifndef EV_CHARGING_NODE__CHARGING_STRATEGY_HPP_
#define EV_CHARGING_NODE__CHARGING_STRATEGY_HPP_

#include <memory>
#include <string>

namespace ev_charging_node
{
struct GridConditions
{
  std::string gridMode = "NORMAL";   // NORMAL, STRESSED or LOAD_SHEDDING
  bool demandPeak = false;           // true when Student 9 says PEAK
  double fullLoadKw = 0.0;
};

class ChargingStrategy
{
public:
  virtual ~ChargingStrategy() = default;

  // Rate limit to apply, 0 to 100 %
  virtual double rateLimitPct(const GridConditions & g) const = 0;

  virtual std::string name() const = 0;
};

// Normal grid: charge at full power
class UnrestrictedStrategy : public ChargingStrategy
{
public:
  double rateLimitPct(const GridConditions & g) const override;
  std::string name() const override;
};

// Stressed grid: keep the total load under a cap
class BalancedStrategy : public ChargingStrategy
{
public:
  explicit BalancedStrategy(double capKw);
  double rateLimitPct(const GridConditions & g) const override;
  std::string name() const override;

private:
  double capKw_;
};

// Overloaded grid: fixed low rate, e.g. 40 %
class LoadSheddingStrategy : public ChargingStrategy
{
public:
  explicit LoadSheddingStrategy(double ratePct);
  double rateLimitPct(const GridConditions & g) const override;
  std::string name() const override;

private:
  double ratePct_;
};

// Which strategy the grid and demand data call for
std::string pickStrategy(const GridConditions & g);

int strictness(const std::string & strategyName);

std::unique_ptr<ChargingStrategy> makeStrategy(
  const std::string & strategyName, double balancedCapKw, double sheddingPct);

}

#endif
