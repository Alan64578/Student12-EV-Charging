#include "ev_charging_node/charger.hpp"

namespace ev_charging_node
{
double clampPercent(double pct)
{
  if (pct < 0.0) {
    return 0.0;
  }
  if (pct > 100.0) {
    return 100.0;
  }
  return pct;
}

double Charger::scaledKw(double rateLimitPct) const
{
  return ratedPowerKw() * clampPercent(rateLimitPct) / 100.0;
}

double SlowCharger::ratedPowerKw() const
{
  return 7.0;
}

double SlowCharger::deliverKw(double rateLimitPct) const
{
  return scaledKw(rateLimitPct);
}

double SlowCharger::targetSocPct() const
{
  return 100.0;
}

std::string SlowCharger::name() const
{
  return "SlowCharger";
}

double FastCharger::ratedPowerKw() const
{
  return 50.0;
}

double FastCharger::deliverKw(double rateLimitPct) const
{
  return scaledKw(rateLimitPct);
}

double FastCharger::targetSocPct() const
{
  return 90.0;
}

std::string FastCharger::name() const
{
  return "FastCharger";
}

double UltraFastCharger::ratedPowerKw() const
{
  return 150.0;
}

double UltraFastCharger::deliverKw(double rateLimitPct) const
{
  return scaledKw(rateLimitPct);
}

double UltraFastCharger::targetSocPct() const
{
  return 80.0;
}

std::string UltraFastCharger::name() const
{
  return "UltraFastCharger";
}

}
