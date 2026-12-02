#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "ev_charging_node/charger.hpp"
#include "ev_charging_node/charging_network.hpp"

using ev_charging_node::Charger;
using ev_charging_node::ChargingNetwork;
using ev_charging_node::FastCharger;
using ev_charging_node::SlowCharger;
using ev_charging_node::UltraFastCharger;

TEST(Charger, RatedPowerMatchesSpec)
{
  EXPECT_DOUBLE_EQ(SlowCharger().ratedPowerKw(), 7.0);
  EXPECT_DOUBLE_EQ(FastCharger().ratedPowerKw(), 50.0);
  EXPECT_DOUBLE_EQ(UltraFastCharger().ratedPowerKw(), 150.0);
}

TEST(Charger, DeliverScalesWithRateLimit)
{
  FastCharger c;
  EXPECT_DOUBLE_EQ(c.deliverKw(100.0), 50.0);
  EXPECT_DOUBLE_EQ(c.deliverKw(40.0), 20.0);
  EXPECT_DOUBLE_EQ(c.deliverKw(0.0), 0.0);
}

TEST(Charger, RateLimitIsClamped)
{
  SlowCharger c;
  EXPECT_DOUBLE_EQ(c.deliverKw(150.0), 7.0);
  EXPECT_DOUBLE_EQ(c.deliverKw(-10.0), 0.0);
}

TEST(Charger, PolymorphicCallsThroughBasePointer)
{
  std::vector<std::unique_ptr<Charger>> chargers;
  chargers.push_back(std::make_unique<SlowCharger>());
  chargers.push_back(std::make_unique<FastCharger>());
  chargers.push_back(std::make_unique<UltraFastCharger>());

  double total = 0.0;
  for (unsigned int i = 0; i < chargers.size(); i++) {
    total += chargers[i]->deliverKw(100.0);
  }
  EXPECT_DOUBLE_EQ(total, 207.0);
  EXPECT_EQ(chargers[2]->name(), "UltraFastCharger");
}

TEST(Charger, TargetDependsOnChargerType)
{
  EXPECT_DOUBLE_EQ(SlowCharger().targetSocPct(), 100.0);
  EXPECT_DOUBLE_EQ(FastCharger().targetSocPct(), 90.0);
  EXPECT_DOUBLE_EQ(UltraFastCharger().targetSocPct(), 80.0);
}

TEST(ChargingNetwork, CountsAndMaxLoad)
{
  ChargingNetwork net(10, 4, 2, 60.0);
  EXPECT_EQ(net.chargerCount(), 16);
  EXPECT_DOUBLE_EQ(net.maxLoadKw(), 570.0);
  EXPECT_EQ(net.charger(0).name(), "UltraFastCharger");
  EXPECT_EQ(net.charger(15).name(), "SlowCharger");
}

TEST(ChargingNetwork, NoSessionsMeansNoLoad)
{
  ChargingNetwork net(10, 4, 2, 60.0);
  EXPECT_EQ(net.activeSessions(), 0);
  EXPECT_DOUBLE_EQ(net.totalLoadKw(100.0), 0.0);
  EXPECT_DOUBLE_EQ(net.averageSocPct(), 0.0);
}

TEST(ChargingNetwork, ArrivalsFillFastestFirst)
{
  ChargingNetwork net(2, 1, 1, 60.0);   // order: ultra-fast, fast, slow, slow
  EXPECT_EQ(net.addArrivals(3), 3);
  EXPECT_EQ(net.activeSessions(), 3);
  EXPECT_DOUBLE_EQ(net.totalLoadKw(100.0), 207.0);
  EXPECT_DOUBLE_EQ(net.totalLoadKw(50.0), 103.5);
  EXPECT_FALSE(net.session(3).active);
}

TEST(ChargingNetwork, ArrivalsStopWhenFull)
{
  ChargingNetwork net(1, 1, 1, 60.0);
  EXPECT_EQ(net.addArrivals(10), 3);
  EXPECT_EQ(net.activeSessions(), 3);
  EXPECT_FALSE(net.startSession(50.0));
}

TEST(ChargingNetwork, CarChargesThenLeaves)
{
  ChargingNetwork net(0, 1, 0, 60.0);   // one 50 kW charger
  ASSERT_TRUE(net.startSession(30.0));

  EXPECT_EQ(net.chargeFor(0.3, 100.0), 0);
  EXPECT_DOUBLE_EQ(net.session(0).socPct, 55.0);

  EXPECT_EQ(net.chargeFor(0.3, 100.0), 0);
  EXPECT_EQ(net.chargeFor(0.3, 100.0), 1);
  EXPECT_EQ(net.activeSessions(), 0);
  EXPECT_EQ(net.completedSessions(), 1);
}

TEST(ChargingNetwork, RateLimitSlowsCharging)
{
  ChargingNetwork net(0, 1, 0, 60.0);
  ASSERT_TRUE(net.startSession(30.0));
  net.chargeFor(0.3, 40.0);
  EXPECT_DOUBLE_EQ(net.session(0).socPct, 40.0);
}

TEST(ChargingNetwork, FreeChargerIsReused)
{
  ChargingNetwork net(0, 0, 1, 60.0);   // one 150 kW charger
  net.addArrivals(1);
  net.chargeFor(1.0, 100.0);
  EXPECT_EQ(net.activeSessions(), 0);
  EXPECT_EQ(net.addArrivals(1), 1);
  EXPECT_EQ(net.activeSessions(), 1);
}
