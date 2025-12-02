#include <gtest/gtest.h>
#include "nanoex/risk/risk_manager.hpp"

using namespace nanoex;

TEST(RiskManagerTest, PositionLimit) {
    RiskManager::Config config;
    config.max_position_long = 1.0;
    config.max_position_short = -1.0;

    RiskManager risk(config);

    Position pos("BTCUSDT");
    pos.quantity = 0.9;  // Already near long limit

    // This order would exceed long limit
    auto cmd = OrderCommand::new_limit_order(
        1, "BTCUSDT", 50000.0, 0.2, Side::BUY, 1000000);

    auto violation = risk.validate_order(cmd, pos, 50000.0);
    ASSERT_TRUE(violation.has_value());
    EXPECT_EQ(violation->type, RiskManager::RiskViolation::Type::POSITION_LIMIT);
}

TEST(RiskManagerTest, OrderSizeLimit) {
    RiskManager::Config config;
    config.max_order_size = 0.5;

    RiskManager risk(config);
    Position pos("BTCUSDT");

    auto cmd = OrderCommand::new_limit_order(
        1, "BTCUSDT", 50000.0, 1.0, Side::BUY, 1000000);

    auto violation = risk.validate_order(cmd, pos, 50000.0);
    ASSERT_TRUE(violation.has_value());
    EXPECT_EQ(violation->type, RiskManager::RiskViolation::Type::ORDER_SIZE_LIMIT);
}

TEST(RiskManagerTest, ValidOrder) {
    RiskManager::Config config;
    config.max_position_long = 10.0;
    config.max_order_size = 1.0;

    RiskManager risk(config);
    Position pos("BTCUSDT");

    auto cmd = OrderCommand::new_limit_order(
        1, "BTCUSDT", 50000.0, 0.5, Side::BUY, 1000000);

    auto violation = risk.validate_order(cmd, pos, 50000.0);
    EXPECT_FALSE(violation.has_value());
}
