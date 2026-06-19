#include "OrderBook.h"
#include "CSVReader.h"
#include "FeatureExtractor.h"
#include "Predictor.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <cmath>
#include <algorithm>

/**
 * @struct BacktestResult
 * @brief Contains results from backtesting the predictor
 */
struct BacktestResult
{
    double totalPnL;
    double maxDrawdown;
    double maxPnL;
    double minPnL;
    double winRate;
    uint64_t totalTrades;
    uint64_t winningTrades;
    uint64_t losingTrades;
    std::vector<double> pnlPerTrade;
    std::vector<double> priceMovement;
};

/**
 * @brief Print formatted header
 */
void printHeader()
{
    std::cout << "\n============================================================================\n";
    std::cout << "  High-Frequency Order Book Imbalance Predictor - C++17\n";
    std::cout << "  Real-time Feature Extraction and Price Movement Prediction Engine\n";
    std::cout << "============================================================================\n\n";
}

/**
 * @brief Print analysis table header
 */
void printTableHeader()
{
    std::cout << "+============+===========+===========+===========+============+===========+===========+============+===========+\n";
    std::cout << "| Timestamp  | BidPrice  | AskPrice  |  Spread   | MidPrice   |    OBI    | Rolling   |  Momentum  |Prediction |\n";
    std::cout << "|            |           |           |           |            |           |   OBI     |            |           |\n";
    std::cout << "+============+===========+===========+===========+============+===========+===========+============+===========+\n";
}

/**
 * @brief Print a single row of analysis
 */
void printAnalysisRow(size_t index, const OrderBookSnapshot &snapshot,
                      const Features &features, const Prediction &prediction)
{
    std::cout << "| " << std::setw(10) << snapshot.timestamp << " | "
              << std::fixed << std::setprecision(2)
              << std::setw(9) << snapshot.bidPrice << " | "
              << std::setw(9) << snapshot.askPrice << " | "
              << std::setw(9) << features.spread << " | "
              << std::setw(10) << features.midPrice << " | "
              << std::setw(9) << features.obi << " | "
              << std::setw(9) << features.rollingAverageOBI << " | "
              << std::setw(10) << features.momentum << " | "
              << std::setw(9) << directionToString(prediction.direction) << " |\n";
}

/**
 * @brief Print table footer
 */
void printTableFooter()
{
    std::cout << "+============+===========+===========+===========+============+===========+===========+============+===========+\n";
}

/**
 * @brief Print statistics summary
 */
void printStatistics(const Predictor &predictor, const FeatureExtractor &extractor)
{
    auto stats = predictor.getStatistics();

    std::cout << "\n==============================================================\n";
    std::cout << "               PREDICTION STATISTICS SUMMARY                   \n";
    std::cout << "==============================================================\n\n";

    std::cout << "Total Predictions:        " << stats.totalPredictions << "\n";
    std::cout << "Correct Predictions:      " << stats.correctPredictions << "\n";
    std::cout << "Overall Accuracy:         " << std::fixed << std::setprecision(4)
              << (stats.accuracy * 100.0) << "%\n\n";

    std::cout << "Directional Breakdown:\n";
    std::cout << "  • UP predictions:       " << stats.upPredictions
              << " (Accuracy: " << std::fixed << std::setprecision(2)
              << (stats.upAccuracy * 100.0) << "%)\n";
    std::cout << "  • DOWN predictions:     " << stats.downPredictions
              << " (Accuracy: " << std::fixed << std::setprecision(2)
              << (stats.downAccuracy * 100.0) << "%)\n";
    std::cout << "  • NEUTRAL predictions:  " << stats.neutralPredictions << "\n\n";

    std::cout << "Thresholds:\n";
    std::cout << "  • OBI Threshold:        " << std::fixed << std::setprecision(4)
              << predictor.getOBIThreshold() << "\n";
    std::cout << "  • Momentum Threshold:   " << std::fixed << std::setprecision(6)
              << predictor.getMomentumThreshold() << "\n";
    std::cout << "  • Rolling Window:       " << extractor.getRollingWindow() << " observations\n\n";
}

/**
 * @brief Print confusion matrix
 */
void printConfusionMatrix(const Predictor &predictor)
{
    auto confMatrix = predictor.getConfusionMatrix();

    std::cout << "==============================================================\n";
    std::cout << "                  CONFUSION MATRIX (3x3)                       \n";
    std::cout << "==============================================================\n\n";

    std::cout << "                  Actual UP   Actual DOWN  Actual NEUTRAL\n";
    std::cout << "Predicted UP       " << std::setw(6) << confMatrix.matrix[0][0]
              << "       " << std::setw(6) << confMatrix.matrix[0][1]
              << "         " << std::setw(6) << confMatrix.matrix[0][2] << "\n";
    std::cout << "Predicted DOWN     " << std::setw(6) << confMatrix.matrix[1][0]
              << "       " << std::setw(6) << confMatrix.matrix[1][1]
              << "         " << std::setw(6) << confMatrix.matrix[1][2] << "\n";
    std::cout << "Predicted NEUTRAL  " << std::setw(6) << confMatrix.matrix[2][0]
              << "       " << std::setw(6) << confMatrix.matrix[2][1]
              << "         " << std::setw(6) << confMatrix.matrix[2][2] << "\n\n";

    // Precision, Recall, F1-Score
    std::cout << "Performance Metrics:\n";
    for (int i = 0; i < 3; ++i)
    {
        Direction dir = static_cast<Direction>(i);
        double precision = confMatrix.getPrecision(dir);
        double recall = confMatrix.getRecall(dir);
        double f1 = confMatrix.getF1Score(dir);

        std::cout << "  " << directionToString(dir) << ":\n";
        std::cout << "    • Precision: " << std::fixed << std::setprecision(4) << precision << "\n";
        std::cout << "    • Recall:    " << std::fixed << std::setprecision(4) << recall << "\n";
        std::cout << "    • F1-Score:  " << std::fixed << std::setprecision(4) << f1 << "\n";
    }
    std::cout << "\n";
}

/**
 * @brief Simulate next price movement based on threshold
 *
 * For backtesting purposes, we simulate actual price movement
 * based on whether the imbalance was actually predictive
 */
Direction simulateActualMovement(const OrderBook &orderBook, size_t index)
{
    if (index + 1 >= orderBook.size())
    {
        return Direction::NEUTRAL;
    }

    double currentMid = orderBook.getSnapshot(index).getMidPrice();
    double nextMid = orderBook.getSnapshot(index + 1).getMidPrice();
    double movement = nextMid - currentMid;

    // Threshold for significant movement
    if (movement > 0.001)
        return Direction::UP;
    if (movement < -0.001)
        return Direction::DOWN;
    return Direction::NEUTRAL;
}

/**
 * @brief Run backtesting and generate PnL
 */
BacktestResult backtest(const OrderBook &orderBook,
                        const FeatureExtractor &extractor,
                        Predictor &predictor,
                        double positionSize = 1.0)
{
    BacktestResult result{};
    result.totalPnL = 0.0;
    result.maxDrawdown = 0.0;
    result.maxPnL = 0.0;
    result.minPnL = 0.0;
    result.winRate = 0.0;
    result.totalTrades = 0;
    result.winningTrades = 0;
    result.losingTrades = 0;
    double currentPnL = 0.0;
    double maxRunup = 0.0;
    double runupFromPeak = 0.0;

    for (size_t i = 0; i < orderBook.size() - 1; ++i)
    {
        try
        {
            const Features &features = extractor.extractFeatures(orderBook, i);
            const Prediction &prediction = predictor.predict(features);
            Direction actual = simulateActualMovement(orderBook, i);

            predictor.recordResult(prediction, actual);

            // PnL calculation
            double midPrice = orderBook.getSnapshot(i).getMidPrice();
            double nextMidPrice = orderBook.getSnapshot(i + 1).getMidPrice();
            double priceChange = nextMidPrice - midPrice;

            double tradePnL = 0.0;
            if (prediction.direction == Direction::UP && actual == Direction::UP)
            {
                tradePnL = priceChange * positionSize;
                result.winningTrades++;
            }
            else if (prediction.direction == Direction::DOWN && actual == Direction::DOWN)
            {
                tradePnL = -priceChange * positionSize;
                result.winningTrades++;
            }
            else if (prediction.direction != Direction::NEUTRAL)
            {
                tradePnL = (prediction.direction == Direction::UP ? 1.0 : -1.0) * priceChange * positionSize * -0.5; // Penalty for wrong prediction
                result.losingTrades++;
            }

            currentPnL += tradePnL;
            result.totalPnL = currentPnL;
            result.pnlPerTrade.push_back(tradePnL);
            result.priceMovement.push_back(priceChange);
            result.totalTrades++;

            // Track maximum drawdown
            if (currentPnL > maxRunup)
            {
                maxRunup = currentPnL;
            }
            runupFromPeak = maxRunup - currentPnL;
            if (runupFromPeak > result.maxDrawdown)
            {
                result.maxDrawdown = runupFromPeak;
            }

            // Track max/min PnL
            if (tradePnL > result.maxPnL)
                result.maxPnL = tradePnL;
            if (tradePnL < result.minPnL)
                result.minPnL = tradePnL;
        }
        catch (const std::exception &e)
        {
            continue;
        }
    }

    if (result.totalTrades > 0)
    {
        result.winRate = static_cast<double>(result.winningTrades) / result.totalTrades;
    }

    return result;
}

/**
 * @brief Print backtest results
 */
void printBacktestResults(const BacktestResult &result)
{
    std::cout << "==============================================================\n";
    std::cout << "                  BACKTESTING RESULTS                          \n";
    std::cout << "==============================================================\n\n";

    std::cout << "Performance Metrics:\n";
    std::cout << "  • Total P&L:            " << std::fixed << std::setprecision(6)
              << result.totalPnL << "\n";
    std::cout << "  • Max Drawdown:         " << std::fixed << std::setprecision(6)
              << result.maxDrawdown << "\n";
    std::cout << "  • Max Trade P&L:        " << std::fixed << std::setprecision(6)
              << result.maxPnL << "\n";
    std::cout << "  • Min Trade P&L:        " << std::fixed << std::setprecision(6)
              << result.minPnL << "\n";
    std::cout << "  • Win Rate:             " << std::fixed << std::setprecision(4)
              << (result.winRate * 100.0) << "%\n";
    std::cout << "  • Total Trades:         " << result.totalTrades << "\n";
    std::cout << "  • Winning Trades:       " << result.winningTrades << "\n";
    std::cout << "  • Losing Trades:        " << result.losingTrades << "\n\n";

    if (result.totalTrades > 0)
    {
        double avgTradePnL = result.totalPnL / result.totalTrades;
        std::cout << "  • Average Trade P&L:    " << std::fixed << std::setprecision(6)
                  << avgTradePnL << "\n";
    }

    std::cout << "\n";
}

/**
 * @brief Print top-5 OBI analysis
 */
void printTopOBIAnalysis(const OrderBook &orderBook, const FeatureExtractor &extractor)
{
    std::cout << "==============================================================\n";
    std::cout << "              TOP 5 EXTREME OBI OBSERVATIONS                   \n";
    std::cout << "==============================================================\n\n";

    std::vector<std::pair<double, size_t>> obiValues;

    for (size_t i = 0; i < orderBook.size(); ++i)
    {
        try
        {
            const Features &features = extractor.extractFeatures(orderBook, i);
            obiValues.push_back({std::abs(features.obi), i});
        }
        catch (const std::exception &)
        {
            continue;
        }
    }

    // Sort by absolute OBI (descending)
    std::sort(obiValues.begin(), obiValues.end(),
              [](const auto &a, const auto &b)
              { return a.first > b.first; });

    std::cout << std::setfill(' ');
    std::cout << std::left;
    std::cout << "Rank | " << std::setw(10) << "Timestamp" << " | "
              << std::setw(8) << "OBI" << " | "
              << std::setw(12) << "MidPrice" << " | "
              << std::setw(10) << "Spread\n";
    std::cout << "-----+-----+-----+-----+-----+-----+-----+-----+-----+-----\n";

    for (size_t i = 0; i < std::min(size_t(5), obiValues.size()); ++i)
    {
        const OrderBookSnapshot &snap = orderBook.getSnapshot(obiValues[i].second);
        const Features &feat = extractor.extractFeatures(orderBook, obiValues[i].second);

        std::cout << " " << (i + 1) << "   | " << std::setw(10) << snap.timestamp << " | "
                  << std::fixed << std::setprecision(4) << std::setw(8) << obiValues[i].first << " | "
                  << std::setw(12) << feat.midPrice << " | "
                  << std::setw(10) << feat.spread << "\n";
    }

    std::cout << "\n";
}

/**
 * @brief Main function
 */
int main()
{
    try
    {
        printHeader();

        // Configuration
        const std::string csvFile = "data/orderbook.csv";
        const double OBI_THRESHOLD = 0.2;
        const double MOMENTUM_THRESHOLD = 0.0;
        const size_t ROLLING_WINDOW = 10;

        // Initialize components
        OrderBook orderBook;
        CSVReader reader(csvFile);
        FeatureExtractor extractor(ROLLING_WINDOW);
        Predictor predictor(OBI_THRESHOLD, MOMENTUM_THRESHOLD);

        // Read data
        std::cout << "Loading order book data from: " << csvFile << "\n\n";
        size_t successfulReads = reader.readIntoOrderBook(orderBook);

        if (orderBook.isEmpty())
        {
            std::cerr << "Error: Order book is empty after reading CSV\n";
            return 1;
        }

        std::cout << "Successfully loaded " << successfulReads << " snapshots\n";
        if (reader.getInvalidRows() > 0)
        {
            std::cout << "Warning: " << reader.getInvalidRows() << " invalid rows encountered\n";
        }
        std::cout << "\n";

        // Extract features and make predictions
        printTableHeader();

        std::vector<Prediction> predictions;
        for (size_t i = 0; i < orderBook.size(); ++i)
        {
            try
            {
                const OrderBookSnapshot &snapshot = orderBook.getSnapshot(i);
                const Features &features = extractor.extractFeatures(orderBook, i);
                const Prediction &prediction = predictor.predict(features);

                printAnalysisRow(i, snapshot, features, prediction);
                predictions.push_back(prediction);
            }
            catch (const std::exception &e)
            {
                continue;
            }
        }

        printTableFooter();

        // Backtesting
        BacktestResult backTestResult = backtest(orderBook, extractor, predictor, 1.0);
        printBacktestResults(backTestResult);

        // Statistics and Analysis
        printStatistics(predictor, extractor);
        printConfusionMatrix(predictor);
        printTopOBIAnalysis(orderBook, extractor);

        // Final summary
        std::cout << "\n==============================================================\n";
        std::cout << "                    ANALYSIS COMPLETE                          \n";
        std::cout << "==============================================================\n\n";

        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Fatal Error: " << e.what() << "\n";
        return 1;
    }
}
