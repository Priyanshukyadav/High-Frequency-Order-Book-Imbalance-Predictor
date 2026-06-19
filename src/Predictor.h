#ifndef PREDICTOR_H
#define PREDICTOR_H

#include "FeatureExtractor.h"
#include <vector>
#include <cstdint>
#include <string>
#include <map>

/**
 * @enum Direction
 * @brief Prediction direction for price movement
 */
enum class Direction : std::uint8_t
{
    UP = 0,
    DOWN = 1,
    NEUTRAL = 2
};

/**
 * @struct Prediction
 * @brief Contains prediction result and confidence
 */
struct Prediction
{
    Direction direction;
    double confidence; // Confidence score [0, 1]
    std::string reason;
};

/**
 * @struct PredictionStatistics
 * @brief Statistics about prediction performance
 */
struct PredictionStatistics
{
    uint64_t totalPredictions;
    uint64_t correctPredictions;
    uint64_t upPredictions;
    uint64_t downPredictions;
    uint64_t neutralPredictions;
    double accuracy;
    double upAccuracy;
    double downAccuracy;
};

/**
 * @struct ConfusionMatrix
 * @brief 3x3 confusion matrix for predictions (UP, DOWN, NEUTRAL)
 *
 * Layout:
 *   [predicted][actual]
 *   [0,0] = UP predicted, UP actual
 *   [0,1] = UP predicted, DOWN actual
 *   [0,2] = UP predicted, NEUTRAL actual
 *   etc.
 */
struct ConfusionMatrix
{
    uint64_t matrix[3][3];

    ConfusionMatrix();
    void addPrediction(Direction predicted, Direction actual);
    double getPrecision(Direction dir) const;
    double getRecall(Direction dir) const;
    double getF1Score(Direction dir) const;
};

/**
 * @class Predictor
 * @brief Predicts short-term price movements based on OBI and momentum
 *
 * Prediction Logic:
 *   - If OBI > 0.2 and momentum > 0: predict UP
 *   - If OBI < -0.2 and momentum < 0: predict DOWN
 *   - Otherwise: predict NEUTRAL
 *
 * Supports accuracy tracking and backtesting.
 */
class Predictor
{
public:
    /**
     * @brief Constructor
     *
     * @param obiThreshold Threshold for strong imbalance (default: 0.2)
     * @param momentumThreshold Threshold for momentum signal (default: 0.0)
     */
    Predictor(double obiThreshold = 0.2, double momentumThreshold = 0.0);

    /**
     * @brief Make a prediction based on extracted features
     *
     * @param features Extracted features from order book
     * @return Prediction with direction and confidence
     */
    Prediction predict(const Features &features) const;

    /**
     * @brief Record actual market movement for accuracy tracking
     *
     * @param prediction The prediction that was made
     * @param actualMovement The actual price movement
     */
    void recordResult(const Prediction &prediction, Direction actualMovement);

    /**
     * @brief Get current prediction statistics
     *
     * @return PredictionStatistics struct
     */
    PredictionStatistics getStatistics() const;

    /**
     * @brief Get confusion matrix
     *
     * @return ConfusionMatrix struct
     */
    const ConfusionMatrix &getConfusionMatrix() const { return confusionMatrix; }

    /**
     * @brief Reset all statistics
     */
    void resetStatistics();

    /**
     * @brief Set OBI threshold
     *
     * @param threshold New threshold value
     */
    void setOBIThreshold(double threshold) { obiThreshold = threshold; }

    /**
     * @brief Set momentum threshold
     *
     * @param threshold New threshold value
     */
    void setMomentumThreshold(double threshold) { momentumThreshold = threshold; }

    /**
     * @brief Get OBI threshold
     */
    double getOBIThreshold() const { return obiThreshold; }

    /**
     * @brief Get momentum threshold
     */
    double getMomentumThreshold() const { return momentumThreshold; }

    /**
     * @brief Calculate confidence score for a prediction
     *
     * @param features Features used for prediction
     * @return Confidence score [0, 1]
     */
    double calculateConfidence(const Features &features) const;

private:
    double obiThreshold;
    double momentumThreshold;
    uint64_t totalPredictions;
    uint64_t correctPredictions;
    uint64_t upPredictions;
    uint64_t downPredictions;
    uint64_t neutralPredictions;
    ConfusionMatrix confusionMatrix;

    /**
     * @brief Helper to determine direction from features
     */
    Direction determineDirection(const Features &features) const;
};

/**
 * @brief Helper function to convert Direction to string
 */
std::string directionToString(Direction dir);

/**
 * @brief Helper function to convert string to Direction
 */
Direction stringToDirection(const std::string &str);

#endif // PREDICTOR_H
