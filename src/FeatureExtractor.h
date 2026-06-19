#ifndef FEATUREEXTRACTOR_H
#define FEATUREEXTRACTOR_H

#include "OrderBook.h"
#include <vector>
#include <cmath>

/**
 * @struct Features
 * @brief Container for all extracted features from an order book snapshot
 */
struct Features
{
    double midPrice;
    double spread;
    double obi;
    double rollingAverageOBI;
    double momentum;
    double bidAskRatio;
    double volumeWeightedMidPrice;

    // High frequency trading features
    double microPrice;     // Weighted by volumes
    double imbalanceRatio; // OBI variant
};

/**
 * @class FeatureExtractor
 * @brief Extracts quantitative features from order book snapshots
 *
 * Computes technical indicators and features used for prediction:
 *   - Mid price and spread
 *   - Order Book Imbalance (OBI)
 *   - Rolling averages
 *   - Price momentum
 *   - Volume-weighted metrics
 *
 * All calculations include proper error handling for edge cases
 * (e.g., division by zero, insufficient history).
 */
class FeatureExtractor
{
public:
    /**
     * @brief Constructor
     *
     * @param rollingWindow Window size for rolling averages (default: 10)
     */
    explicit FeatureExtractor(size_t rollingWindow = 10);

    /**
     * @brief Extract all features for a snapshot at given index
     *
     * @param orderBook Reference to the order book
     * @param index Index of the snapshot to extract features for
     * @return Features structure containing all calculated features
     * @throws std::out_of_range if index is out of bounds
     */
    Features extractFeatures(const OrderBook &orderBook, size_t index) const;

    /**
     * @brief Extract features for multiple snapshots
     *
     * @param orderBook Reference to the order book
     * @return Vector of features for each snapshot
     */
    std::vector<Features> extractAllFeatures(const OrderBook &orderBook) const;

    /**
     * @brief Set the rolling window size
     *
     * @param window New window size
     */
    void setRollingWindow(size_t window) { rollingWindow = window; }

    /**
     * @brief Get the rolling window size
     */
    size_t getRollingWindow() const { return rollingWindow; }

private:
    size_t rollingWindow;

    /**
     * @brief Calculate mid price
     */
    double calculateMidPrice(const OrderBookSnapshot &snapshot) const;

    /**
     * @brief Calculate bid-ask spread
     */
    double calculateSpread(const OrderBookSnapshot &snapshot) const;

    /**
     * @brief Calculate Order Book Imbalance
     */
    double calculateOBI(const OrderBookSnapshot &snapshot) const;

    /**
     * @brief Calculate rolling average OBI
     */
    double calculateRollingAverageOBI(const OrderBook &orderBook, size_t index) const;

    /**
     * @brief Calculate price momentum (change from previous snapshot)
     */
    double calculateMomentum(const OrderBook &orderBook, size_t index) const;

    /**
     * @brief Calculate bid-ask volume ratio
     */
    double calculateBidAskRatio(const OrderBookSnapshot &snapshot) const;

    /**
     * @brief Calculate volume-weighted mid price
     */
    double calculateVolumeWeightedMidPrice(const OrderBookSnapshot &snapshot) const;

    /**
     * @brief Calculate micro price (volume-weighted spread)
     */
    double calculateMicroPrice(const OrderBookSnapshot &snapshot) const;

    /**
     * @brief Calculate imbalance ratio (alternative OBI)
     */
    double calculateImbalanceRatio(const OrderBookSnapshot &snapshot) const;
};

#endif // FEATUREEXTRACTOR_H
