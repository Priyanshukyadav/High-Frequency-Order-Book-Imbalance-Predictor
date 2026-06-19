#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include <string>
#include <vector>
#include <deque>
#include <iomanip>
#include <stdexcept>
#include <cmath>

/**
 * @struct OrderBookSnapshot
 * @brief Represents a snapshot of the order book at a specific timestamp
 *
 * Contains bid/ask prices, volumes, and derived metrics for a single
 * point in time. This is the fundamental data structure for the OBI predictor.
 */
struct OrderBookSnapshot
{
    std::string timestamp;
    double bidPrice;
    double bidVolume;
    double askPrice;
    double askVolume;

    /**
     * @brief Calculate mid price: (bid + ask) / 2
     */
    double getMidPrice() const
    {
        return (bidPrice + askPrice) / 2.0;
    }

    /**
     * @brief Calculate bid-ask spread: ask - bid
     */
    double getSpread() const
    {
        return askPrice - bidPrice;
    }

    /**
     * @brief Validate the snapshot for data integrity
     */
    bool isValid() const
    {
        return bidPrice > 0.0 && bidVolume > 0.0 &&
               askPrice > 0.0 && askVolume > 0.0 &&
               askPrice > bidPrice && !timestamp.empty();
    }
};

/**
 * @class OrderBook
 * @brief Maintains and manages order book snapshots
 *
 * Stores historical order book data with efficient access patterns.
 * Provides utilities for calculating imbalances and statistics.
 */
class OrderBook
{
public:
    /**
     * @brief Add a new order book snapshot
     *
     * @param snapshot The order book snapshot to add
     * @throws std::invalid_argument if snapshot is invalid
     */
    void addSnapshot(const OrderBookSnapshot &snapshot);

    /**
     * @brief Calculate Order Book Imbalance (OBI)
     *
     * OBI = (bidVolume - askVolume) / (bidVolume + askVolume)
     * Returns 0 if total volume is 0 (division by zero protection)
     *
     * @param index The index of the snapshot to calculate OBI for
     * @return The OBI value in range [-1, 1]
     */
    double calculateOBI(size_t index) const;

    /**
     * @brief Get rolling average OBI over last N observations
     *
     * @param index The current index
     * @param window The rolling window size
     * @return The average OBI
     */
    double getRollingAverageOBI(size_t index, size_t window) const;

    /**
     * @brief Get the total bid volume across top N levels
     *
     * @param levels Number of levels to sum
     * @return Total bid volume
     */
    double getTopLevelBidVolume(size_t index, size_t levels = 5) const;

    /**
     * @brief Get the total ask volume across top N levels
     *
     * @param levels Number of levels to sum
     * @return Total ask volume
     */
    double getTopLevelAskVolume(size_t index, size_t levels = 5) const;

    /**
     * @brief Get a snapshot at specific index
     *
     * @param index The snapshot index
     * @return Reference to the snapshot
     * @throws std::out_of_range if index is invalid
     */
    const OrderBookSnapshot &getSnapshot(size_t index) const;

    /**
     * @brief Get the number of snapshots stored
     */
    size_t size() const { return snapshots.size(); }

    /**
     * @brief Clear all stored snapshots
     */
    void clear() { snapshots.clear(); }

    /**
     * @brief Check if order book is empty
     */
    bool isEmpty() const { return snapshots.empty(); }

private:
    std::deque<OrderBookSnapshot> snapshots;
};

#endif // ORDERBOOK_H
