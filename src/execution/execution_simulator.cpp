#include "nanoex/execution/execution_simulator.hpp"
#include "nanoex/utils/logger.hpp"
#include "nanoex/utils/timestamp.hpp"

namespace nanoex {

ExecutionSimulator::ExecutionSimulator(Config config)
    : config_(std::move(config)) {
    LOG_INFO("ExecutionSimulator: Created with fill_model={}",
             static_cast<int>(config_.fill_model));
}

void ExecutionSimulator::on_order_command(const OrderCommand& cmd) {
    switch (cmd.type) {
        case OrderCommand::Type::NEW:
            process_new_order(cmd);
            break;
        case OrderCommand::Type::CANCEL:
            process_cancel_order(cmd);
            break;
        case OrderCommand::Type::MODIFY:
            process_modify_order(cmd);
            break;
    }
}

void ExecutionSimulator::process_new_order(const OrderCommand& cmd) {
    SimulatedOrder order;
    order.command = cmd;
    order.remaining_qty = cmd.quantity;
    order.submit_time_ns = cmd.timestamp_ns;
    order.status = OrderStatus::ACCEPTED;

    active_orders_[cmd.client_order_id] = order;

    LOG_DEBUG("ExecutionSimulator: Order {} accepted - {} {} @ {}",
              cmd.client_order_id, to_string(cmd.side), cmd.quantity, cmd.price);
}

void ExecutionSimulator::process_cancel_order(const OrderCommand& cmd) {
    auto it = active_orders_.find(cmd.client_order_id);
    if (it != active_orders_.end()) {
        active_orders_.erase(it);
        LOG_DEBUG("ExecutionSimulator: Order {} cancelled", cmd.client_order_id);
    }
}

void ExecutionSimulator::process_modify_order(const OrderCommand& cmd) {
    auto it = active_orders_.find(cmd.client_order_id);
    if (it != active_orders_.end()) {
        // Simple implementation: update price/quantity
        it->second.command.price = cmd.price;
        it->second.command.quantity = cmd.quantity;
        it->second.remaining_qty = cmd.quantity;

        LOG_DEBUG("ExecutionSimulator: Order {} modified", cmd.client_order_id);
    }
}

void ExecutionSimulator::on_trade(const TradeEvent& trade) {
    check_fills_on_trade(trade);
}

void ExecutionSimulator::on_book_update(const OrderBook& book) {
    check_fills_on_book_update(book);
}

void ExecutionSimulator::check_fills_on_trade(const TradeEvent& trade) {
    for (auto it = active_orders_.begin(); it != active_orders_.end(); ) {
        auto& [order_id, sim_order] = *it;
        const auto& cmd = sim_order.command;

        bool should_fill = false;

        // Check if trade price crosses our order
        if (cmd.side == Side::BUY && trade.price <= cmd.price) {
            // Our buy order would be filled
            should_fill = true;
        } else if (cmd.side == Side::SELL && trade.price >= cmd.price) {
            // Our sell order would be filled
            should_fill = true;
        }

        if (should_fill) {
            Quantity fill_qty = sim_order.remaining_qty;

            // For realistic model, partial fill based on trade size
            if (config_.fill_model == FillModel::REALISTIC) {
                fill_qty = std::min(fill_qty, trade.quantity * 0.5);
            }

            generate_fill(order_id, trade.price, fill_qty);

            // Update remaining quantity
            sim_order.remaining_qty -= fill_qty;

            if (sim_order.remaining_qty <= 0.0) {
                sim_order.status = OrderStatus::FILLED;
                it = active_orders_.erase(it);
                continue;
            } else {
                sim_order.status = OrderStatus::PARTIAL_FILL;
            }
        }

        ++it;
    }
}

void ExecutionSimulator::check_fills_on_book_update(const OrderBook& book) {
    if (config_.fill_model == FillModel::CONSERVATIVE) {
        return;  // Only fill on actual trades
    }

    auto best_bid = book.best_bid_price();
    auto best_ask = book.best_ask_price();

    if (!best_bid || !best_ask) {
        return;
    }

    for (auto it = active_orders_.begin(); it != active_orders_.end(); ) {
        auto& [order_id, sim_order] = *it;
        const auto& cmd = sim_order.command;

        bool should_fill = false;
        Price fill_price = cmd.price;

        // Aggressive fill model: fill if we would be inside the spread
        if (config_.fill_model == FillModel::AGGRESSIVE) {
            if (cmd.side == Side::BUY && cmd.price >= *best_ask) {
                should_fill = true;
                fill_price = *best_ask;
            } else if (cmd.side == Side::SELL && cmd.price <= *best_bid) {
                should_fill = true;
                fill_price = *best_bid;
            }
        }

        if (should_fill) {
            Quantity fill_qty = sim_order.remaining_qty;
            generate_fill(order_id, fill_price, fill_qty);

            sim_order.status = OrderStatus::FILLED;
            it = active_orders_.erase(it);
            continue;
        }

        ++it;
    }
}

void ExecutionSimulator::generate_fill(OrderId order_id, Price fill_price, Quantity fill_qty) {
    auto it = active_orders_.find(order_id);
    if (it == active_orders_.end()) {
        return;
    }

    const auto& sim_order = it->second;
    const auto& cmd = sim_order.command;

    // Determine if this is a maker or taker fill
    // Simplified: assume passive orders are maker fills
    bool is_maker = (cmd.order_type == OrderType::LIMIT);

    // Calculate fees
    double fee = calculate_fee(fill_price, fill_qty, is_maker);
    total_fees_paid_ += fee;

    FillEvent fill(
        order_id,
        cmd.symbol,
        fill_price,
        fill_qty,
        cmd.side,
        TimestampUtil::now_ns(),
        sim_order.remaining_qty - fill_qty
    );

    emit_fill(fill);
    total_fills_++;

    LOG_INFO("ExecutionSimulator: Fill - order {} - {} {} @ {} (fee: {:.4f})",
             order_id, to_string(cmd.side), fill_qty, fill_price, fee);
}

double ExecutionSimulator::calculate_fee(Price price, Quantity qty, bool is_maker) const {
    double fee_bps = is_maker ? config_.maker_fee_bps : config_.taker_fee_bps;
    return (price * qty) * (fee_bps / 10000.0);
}

void ExecutionSimulator::emit_fill(const FillEvent& fill) {
    if (fill_callback_) {
        fill_callback_(fill);
    }
}

} // namespace nanoex
