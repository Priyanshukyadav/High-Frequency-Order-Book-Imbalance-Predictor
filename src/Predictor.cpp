#include "Predictor.h"
#include <cmath>
#include <stdexcept>

ConfusionMatrix::ConfusionMatrix()
{
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            matrix[i][j] = 0;
        }
    }
}

void ConfusionMatrix::addPrediction(Direction predicted, Direction actual)
{
    matrix[static_cast<int>(predicted)][static_cast<int>(actual)]++;
}

double ConfusionMatrix::getPrecision(Direction dir) const
{
    int dirIdx = static_cast<int>(dir);
    uint64_t truePositives = matrix[dirIdx][dirIdx];
    uint64_t predictedTotal = 0;

    for (int i = 0; i < 3; ++i)
    {
        predictedTotal += matrix[dirIdx][i];
    }

    if (predictedTotal == 0)
    {
        return 0.0;
    }

    return static_cast<double>(truePositives) / predictedTotal;
}

double ConfusionMatrix::getRecall(Direction dir) const
{
    int dirIdx = static_cast<int>(dir);
    uint64_t truePositives = matrix[dirIdx][dirIdx];
    uint64_t actualTotal = 0;

    for (int i = 0; i < 3; ++i)
    {
        actualTotal += matrix[i][dirIdx];
    }

    if (actualTotal == 0)
    {
        return 0.0;
    }

    return static_cast<double>(truePositives) / actualTotal;
}

double ConfusionMatrix::getF1Score(Direction dir) const
{
    double precision = getPrecision(dir);
    double recall = getRecall(dir);

    if (precision + recall == 0.0)
    {
        return 0.0;
    }

    return 2.0 * (precision * recall) / (precision + recall);
}

Predictor::Predictor(double obiThreshold, double momentumThreshold)
    : obiThreshold(obiThreshold),
      momentumThreshold(momentumThreshold),
      totalPredictions(0),
      correctPredictions(0),
      upPredictions(0),
      downPredictions(0),
      neutralPredictions(0)
{
}

Prediction Predictor::predict(const Features &features) const
{
    Direction direction = determineDirection(features);
    double confidence = calculateConfidence(features);

    std::string reason;
    if (direction == Direction::UP)
    {
        reason = "OBI > " + std::to_string(obiThreshold) + " and positive momentum";
    }
    else if (direction == Direction::DOWN)
    {
        reason = "OBI < -" + std::to_string(obiThreshold) + " and negative momentum";
    }
    else
    {
        reason = "Insufficient signal strength";
    }

    return {direction, confidence, reason};
}

void Predictor::recordResult(const Prediction &prediction, Direction actualMovement)
{
    totalPredictions++;

    if (prediction.direction == Direction::UP)
    {
        upPredictions++;
    }
    else if (prediction.direction == Direction::DOWN)
    {
        downPredictions++;
    }
    else
    {
        neutralPredictions++;
    }

    if (prediction.direction == actualMovement)
    {
        correctPredictions++;
    }

    confusionMatrix.addPrediction(prediction.direction, actualMovement);
}

PredictionStatistics Predictor::getStatistics() const
{
    PredictionStatistics stats;
    stats.totalPredictions = totalPredictions;
    stats.correctPredictions = correctPredictions;
    stats.upPredictions = upPredictions;
    stats.downPredictions = downPredictions;
    stats.neutralPredictions = neutralPredictions;

    if (totalPredictions > 0)
    {
        stats.accuracy = static_cast<double>(correctPredictions) / totalPredictions;
    }
    else
    {
        stats.accuracy = 0.0;
    }

    // Calculate directional accuracies
    uint64_t upCorrect = 0;
    uint64_t downCorrect = 0;

    for (int i = 0; i < 3; ++i)
    {
        upCorrect += confusionMatrix.matrix[0][i];
        downCorrect += confusionMatrix.matrix[1][i];
    }

    if (upPredictions > 0)
    {
        stats.upAccuracy = static_cast<double>(confusionMatrix.matrix[0][0]) / upPredictions;
    }
    else
    {
        stats.upAccuracy = 0.0;
    }

    if (downPredictions > 0)
    {
        stats.downAccuracy = static_cast<double>(confusionMatrix.matrix[1][1]) / downPredictions;
    }
    else
    {
        stats.downAccuracy = 0.0;
    }

    return stats;
}

void Predictor::resetStatistics()
{
    totalPredictions = 0;
    correctPredictions = 0;
    upPredictions = 0;
    downPredictions = 0;
    neutralPredictions = 0;
    confusionMatrix = ConfusionMatrix();
}

double Predictor::calculateConfidence(const Features &features) const
{
    // Confidence based on the strength of OBI signal
    // More extreme OBI → higher confidence
    double obiStrength = std::abs(features.obi);

    // Confidence also increased if rolling average OBI agrees with current OBI
    double avgOBIStrength = std::abs(features.rollingAverageOBI);

    // Simple confidence calculation: average of signal strengths
    double confidence = (obiStrength + avgOBIStrength) / 2.0;

    // Clamp to [0, 1]
    confidence = std::min(1.0, std::max(0.0, confidence));

    return confidence;
}

Direction Predictor::determineDirection(const Features &features) const
{
    // Strong bullish signal
    if (features.obi > obiThreshold && features.momentum > momentumThreshold)
    {
        return Direction::UP;
    }

    // Strong bearish signal
    if (features.obi < -obiThreshold && features.momentum < -momentumThreshold)
    {
        return Direction::DOWN;
    }

    // Neutral otherwise
    return Direction::NEUTRAL;
}

std::string directionToString(Direction dir)
{
    switch (dir)
    {
    case Direction::UP:
        return "UP";
    case Direction::DOWN:
        return "DOWN";
    case Direction::NEUTRAL:
        return "NEUTRAL";
    default:
        return "UNKNOWN";
    }
}

Direction stringToDirection(const std::string &str)
{
    if (str == "UP")
    {
        return Direction::UP;
    }
    else if (str == "DOWN")
    {
        return Direction::DOWN;
    }
    else
    {
        return Direction::NEUTRAL;
    }
}
