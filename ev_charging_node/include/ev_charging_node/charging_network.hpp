#ifndef EV_CHARGING_NODE__CHARGING_NETWORK_HPP_
#define EV_CHARGING_NODE__CHARGING_NETWORK_HPP_

#include <memory>
#include <vector>

#include "ev_charging_node/charger.hpp"

namespace ev_charging_node
{
// One car on one charger
struct Session
{
  bool active = false;
  double socPct = 0.0;   // battery state of charge
};

class ChargingNetwork
{
public:
  // Ultra-fast chargers go in first, then fast, then slow
  ChargingNetwork(int numSlow, int numFast, int numUltraFast, double batteryKwh);

  int chargerCount() const;
  int activeSessions() const;
  int completedSessions() const;

  bool startSession(double socPct);

  int addArrivals(int carsWanted);

  int chargeFor(double hours, double rateLimitPct);

  double totalLoadKw(double rateLimitPct) const;

  double maxLoadKw() const;

  double averageSocPct() const;

  const Charger & charger(int index) const;
  const Session & session(int index) const;

private:
  std::vector<std::unique_ptr<Charger>> chargers_;
  std::vector<Session> sessions_;   // sessions_[i] is the car on chargers_[i]
  double batteryKwh_ = 60.0;
  int arrivals_ = 0;
  int completed_ = 0;
};

}

#endif
