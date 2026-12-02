#ifndef EV_CHARGING_NODE__CHARGER_HPP_
#define EV_CHARGING_NODE__CHARGER_HPP_

#include <string>

namespace ev_charging_node
{
// Abstract base class for all chargers
class Charger
{
public:
  virtual ~Charger() = default;

  // Max power in kW
  virtual double ratedPowerKw() const = 0;

  virtual double deliverKw(double rateLimitPct) const = 0;

  virtual double targetSocPct() const = 0;

  virtual std::string name() const = 0;

protected:
  double scaledKw(double rateLimitPct) const;
};

// 7 kW
class SlowCharger : public Charger
{
public:
  double ratedPowerKw() const override;
  double deliverKw(double rateLimitPct) const override;
  double targetSocPct() const override;
  std::string name() const override;
};

// 50 kW
class FastCharger : public Charger
{
public:
  double ratedPowerKw() const override;
  double deliverKw(double rateLimitPct) const override;
  double targetSocPct() const override;
  std::string name() const override;
};

// 150 kW
class UltraFastCharger : public Charger
{
public:
  double ratedPowerKw() const override;
  double deliverKw(double rateLimitPct) const override;
  double targetSocPct() const override;
  std::string name() const override;
};

// Keeps a percentage between 0 and 100
double clampPercent(double pct);

}

#endif
