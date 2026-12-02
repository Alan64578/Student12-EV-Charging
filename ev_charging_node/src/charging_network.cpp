#include "ev_charging_node/charging_network.hpp"

namespace ev_charging_node
{
ChargingNetwork::ChargingNetwork(int numSlow, int numFast, int numUltraFast, double batteryKwh)
{
  // Fastest first, since drivers go for those first
  for (int i = 0; i < numUltraFast; i++) {
    chargers_.push_back(std::make_unique<UltraFastCharger>());
  }
  for (int i = 0; i < numFast; i++) {
    chargers_.push_back(std::make_unique<FastCharger>());
  }
  for (int i = 0; i < numSlow; i++) {
    chargers_.push_back(std::make_unique<SlowCharger>());
  }
  // One empty session slot per charger
  Session empty;
  for (unsigned int i = 0; i < chargers_.size(); i++) {
    sessions_.push_back(empty);
  }

  if (batteryKwh > 0.0) {
    batteryKwh_ = batteryKwh;
  }
}

int ChargingNetwork::chargerCount() const
{
  return static_cast<int>(chargers_.size());
}

int ChargingNetwork::activeSessions() const
{
  int count = 0;
  for (unsigned int i = 0; i < sessions_.size(); i++) {
    if (sessions_[i].active) {
      count++;
    }
  }
  return count;
}

int ChargingNetwork::completedSessions() const
{
  return completed_;
}

bool ChargingNetwork::startSession(double socPct)
{
  for (unsigned int i = 0; i < sessions_.size(); i++) {
    if (!sessions_[i].active) {
      sessions_[i].active = true;
      sessions_[i].socPct = clampPercent(socPct);
      return true;
    }
  }
  return false;
}

int ChargingNetwork::addArrivals(int carsWanted)
{
  int arrived = 0;
  while (activeSessions() < carsWanted) {
    const double soc = 10.0 + (arrivals_ % 5) * 10.0;
    if (!startSession(soc)) {
      break;   // every charger is busy
    }
    arrivals_++;
    arrived++;
  }
  return arrived;
}

int ChargingNetwork::chargeFor(double hours, double rateLimitPct)
{
  int left = 0;
  for (unsigned int i = 0; i < sessions_.size(); i++) {
    if (sessions_[i].active) {
      const double kwh = chargers_[i]->deliverKw(rateLimitPct) * hours;
      sessions_[i].socPct += kwh / batteryKwh_ * 100.0;

      if (sessions_[i].socPct >= chargers_[i]->targetSocPct()) {
        sessions_[i].active = false;
        completed_++;
        left++;
      }
    }
  }
  return left;
}

double ChargingNetwork::totalLoadKw(double rateLimitPct) const
{
  double total = 0.0;
  for (unsigned int i = 0; i < chargers_.size(); i++) {
    if (sessions_[i].active) {
      total += chargers_[i]->deliverKw(rateLimitPct);
    }
  }
  return total;
}

double ChargingNetwork::maxLoadKw() const
{
  double total = 0.0;
  for (unsigned int i = 0; i < chargers_.size(); i++) {
    total += chargers_[i]->ratedPowerKw();
  }
  return total;
}

double ChargingNetwork::averageSocPct() const
{
  double total = 0.0;
  int count = 0;
  for (unsigned int i = 0; i < sessions_.size(); i++) {
    if (sessions_[i].active) {
      total += sessions_[i].socPct;
      count++;
    }
  }
  if (count == 0) {
    return 0.0;
  }
  return total / count;
}

const Charger & ChargingNetwork::charger(int index) const
{
  return *chargers_[index];
}

const Session & ChargingNetwork::session(int index) const
{
  return sessions_[index];
}

}
