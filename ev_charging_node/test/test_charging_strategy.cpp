#include <gtest/gtest.h>

#include <memory>

#include "ev_charging_node/charging_strategy.hpp"

using ev_charging_node::BalancedStrategy;
using ev_charging_node::ChargingStrategy;
using ev_charging_node::GridConditions;
using ev_charging_node::LoadSheddingStrategy;
using ev_charging_node::UnrestrictedStrategy;
using ev_charging_node::makeStrategy;
using ev_charging_node::pickStrategy;
using ev_charging_node::strictness;

TEST(ChargingStrategy, UnrestrictedIsFullRate)
{
  UnrestrictedStrategy s;
  GridConditions g;
  g.fullLoadKw = 500.0;
  EXPECT_DOUBLE_EQ(s.rateLimitPct(g), 100.0);
  EXPECT_EQ(s.name(), "Unrestricted");
}

TEST(ChargingStrategy, BalancedKeepsLoadUnderCap)
{
  BalancedStrategy s(250.0);
  GridConditions g;
  g.fullLoadKw = 500.0;
  EXPECT_DOUBLE_EQ(s.rateLimitPct(g), 50.0);
  g.fullLoadKw = 200.0;
  EXPECT_DOUBLE_EQ(s.rateLimitPct(g), 100.0);  // already under the cap
}

TEST(ChargingStrategy, LoadSheddingUsesFixedRate)
{
  LoadSheddingStrategy s(40.0);
  GridConditions g;
  g.fullLoadKw = 500.0;
  EXPECT_DOUBLE_EQ(s.rateLimitPct(g), 40.0);
}

TEST(ChargingStrategy, PickFromGridMode)
{
  GridConditions g;
  g.gridMode = "NORMAL";
  EXPECT_EQ(pickStrategy(g), "Unrestricted");   // T1
  g.gridMode = "STRESSED";
  EXPECT_EQ(pickStrategy(g), "Balanced");       // T2
  g.gridMode = "LOAD_SHEDDING";
  EXPECT_EQ(pickStrategy(g), "LoadShedding");   // T3
}

TEST(ChargingStrategy, DemandPeakMeansBalanced)
{
  GridConditions g;
  g.gridMode = "NORMAL";
  g.demandPeak = true;
  EXPECT_EQ(pickStrategy(g), "Balanced");
}

TEST(ChargingStrategy, StrictnessOrder)
{
  EXPECT_TRUE(strictness("Unrestricted") < strictness("Balanced"));
  EXPECT_TRUE(strictness("Balanced") < strictness("LoadShedding"));
}

TEST(ChargingStrategy, MakeStrategyByName)
{
  std::unique_ptr<ChargingStrategy> s = makeStrategy("Balanced", 250.0, 40.0);
  ASSERT_TRUE(s != nullptr);
  EXPECT_EQ(s->name(), "Balanced");
  EXPECT_TRUE(makeStrategy("Turbo", 250.0, 40.0) == nullptr);
}
