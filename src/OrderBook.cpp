#include "OrderBook.h"
#include <algorithm>
#include <stdexcept>
#include <cmath>

void OrderBook::addSnapshot(const OrderBookSnapshot &snapshot)
{
    if (!snapshot.isValid())
    {
        throw std::invalid_argument("Invalid order book snapshot: prices must be positive "
                                    "and ask > bid");
    }
    snapshots.push_back(snapshot);
}

double OrderBook::calculateOBI(size_t index) const
{
    if (index >= snapshots.size())
    {
        throw std::out_of_range("Snapshot index out of range");
    }

    const auto &snapshot = snapshots[index];
    double totalVolume = snapshot.bidVolume + snapshot.askVolume;

    // Protect against division by zero
    if (std::abs(totalVolume) < 1e-10)
    {
        return 0.0;
    }

    return (snapshot.bidVolume - snapshot.askVolume) / totalVolume;
}

double OrderBook::getRollingAverageOBI(size_t index, size_t window) const
{
    if (index >= snapshots.size())
    {
        throw std::out_of_range("Snapshot index out of range");
    }

    if (window == 0)
    {
        throw std::invalid_argument("Window size must be greater than 0");
    }

    // Calculate the starting index for the window
    size_t startIdx = (index >= window - 1) ? (index - window + 1) : 0;
    size_t actualWindow = index - startIdx + 1;

    double sum = 0.0;
    for (size_t i = startIdx; i <= index; ++i)
    {
        sum += calculateOBI(i);
    }

    return sum / actualWindow;
}

double OrderBook::getTopLevelBidVolume(size_t index, size_t levels) const
{
    if (index >= snapshots.size())
    {
        throw std::out_of_range("Snapshot index out of range");
    }

    // In this simplified version, we only have one level of bid/ask
    // In a real scenario, we'd have multiple price levels
    const auto &snapshot = snapshots[index];
    return snapshot.bidVolume;
}

double OrderBook::getTopLevelAskVolume(size_t index, size_t levels) const
{
    if (index >= snapshots.size())
    {
        throw std::out_of_range("Snapshot index out of range");
    }

    // In this simplified version, we only have one level of bid/ask
    const auto &snapshot = snapshots[index];
    return snapshot.askVolume;
}

const OrderBookSnapshot &OrderBook::getSnapshot(size_t index) const
{
    if (index >= snapshots.size())
    {
        throw std::out_of_range("Snapshot index out of range");
    }
    return snapshots[index];
}
