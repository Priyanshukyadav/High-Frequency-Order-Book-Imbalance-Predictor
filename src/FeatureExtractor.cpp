#include "FeatureExtractor.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

FeatureExtractor::FeatureExtractor(size_t rollingWindow)
    : rollingWindow(rollingWindow)
{
}

Features FeatureExtractor::extractFeatures(const OrderBook &orderBook, size_t index) const
{
    if (index >= orderBook.size())
    {
        throw std::out_of_range("Feature extraction index out of bounds");
    }

    const OrderBookSnapshot &snapshot = orderBook.getSnapshot(index);

    Features features;
    features.midPrice = calculateMidPrice(snapshot);
    features.spread = calculateSpread(snapshot);
    features.obi = calculateOBI(snapshot);
    features.rollingAverageOBI = calculateRollingAverageOBI(orderBook, index);
    features.momentum = calculateMomentum(orderBook, index);
    features.bidAskRatio = calculateBidAskRatio(snapshot);
    features.volumeWeightedMidPrice = calculateVolumeWeightedMidPrice(snapshot);
    features.microPrice = calculateMicroPrice(snapshot);
    features.imbalanceRatio = calculateImbalanceRatio(snapshot);

    return features;
}

std::vector<Features> FeatureExtractor::extractAllFeatures(const OrderBook &orderBook) const
{
    std::vector<Features> allFeatures;
    allFeatures.reserve(orderBook.size());

    for (size_t i = 0; i < orderBook.size(); ++i)
    {
        try
        {
            allFeatures.push_back(extractFeatures(orderBook, i));
        }
        catch (const std::exception &e)
        {
            // Skip this snapshot and continue
            continue;
        }
    }

    return allFeatures;
}

double FeatureExtractor::calculateMidPrice(const OrderBookSnapshot &snapshot) const
{
    return snapshot.getMidPrice();
}

double FeatureExtractor::calculateSpread(const OrderBookSnapshot &snapshot) const
{
    return snapshot.getSpread();
}

double FeatureExtractor::calculateOBI(const OrderBookSnapshot &snapshot) const
{
    double totalVolume = snapshot.bidVolume + snapshot.askVolume;

    if (std::abs(totalVolume) < 1e-10)
    {
        return 0.0;
    }

    return (snapshot.bidVolume - snapshot.askVolume) / totalVolume;
}

double FeatureExtractor::calculateRollingAverageOBI(const OrderBook &orderBook, size_t index) const
{
    return orderBook.getRollingAverageOBI(index, rollingWindow);
}

double FeatureExtractor::calculateMomentum(const OrderBook &orderBook, size_t index) const
{
    if (index == 0)
    {
        return 0.0; // No previous price to compare
    }

    double currentMidPrice = orderBook.getSnapshot(index).getMidPrice();
    double previousMidPrice = orderBook.getSnapshot(index - 1).getMidPrice();

    return currentMidPrice - previousMidPrice;
}

double FeatureExtractor::calculateBidAskRatio(const OrderBookSnapshot &snapshot) const
{
    if (std::abs(snapshot.askVolume) < 1e-10)
    {
        return 0.0;
    }

    return snapshot.bidVolume / snapshot.askVolume;
}

double FeatureExtractor::calculateVolumeWeightedMidPrice(const OrderBookSnapshot &snapshot) const
{
    double totalVolume = snapshot.bidVolume + snapshot.askVolume;

    if (std::abs(totalVolume) < 1e-10)
    {
        return snapshot.getMidPrice();
    }

    return (snapshot.bidPrice * snapshot.askVolume + snapshot.askPrice * snapshot.bidVolume) / totalVolume;
}

double FeatureExtractor::calculateMicroPrice(const OrderBookSnapshot &snapshot) const
{
    double totalVolume = snapshot.bidVolume + snapshot.askVolume;

    if (std::abs(totalVolume) < 1e-10)
    {
        return snapshot.getMidPrice();
    }

    return (snapshot.bidPrice * snapshot.askVolume + snapshot.askPrice * snapshot.bidVolume) / totalVolume;
}

double FeatureExtractor::calculateImbalanceRatio(const OrderBookSnapshot &snapshot) const
{
    // Imbalance ratio: max(bid, ask) / min(bid, ask)
    double bidVol = snapshot.bidVolume;
    double askVol = snapshot.askVolume;

    double minVol = std::min(bidVol, askVol);
    double maxVol = std::max(bidVol, askVol);

    if (std::abs(minVol) < 1e-10)
    {
        return 1.0;
    }

    return maxVol / minVol;
}
