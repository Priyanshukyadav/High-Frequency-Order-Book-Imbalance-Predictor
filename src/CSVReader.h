#ifndef CSVREADER_H
#define CSVREADER_H

#include "OrderBook.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>

/**
 * @class CSVReader
 * @brief Reads and parses CSV files containing Level-2 order book data
 *
 * Expected CSV format:
 *   timestamp,bid_price,bid_volume,ask_price,ask_volume
 *   09:30:00.001,100.50,500,100.51,300
 *   ...
 *
 * Handles:
 *   - Missing files
 *   - Empty files
 *   - Invalid CSV rows
 *   - Malformed numeric values
 */
class CSVReader
{
public:
    /**
     * @brief Constructor
     *
     * @param filepath Path to the CSV file
     */
    explicit CSVReader(const std::string &filepath);

    /**
     * @brief Read all data from the CSV file into an OrderBook
     *
     * @param orderBook Reference to OrderBook to populate
     * @return Number of successfully parsed rows
     * @throws std::runtime_error if file cannot be opened
     */
    size_t readIntoOrderBook(OrderBook &orderBook);

    /**
     * @brief Get total number of rows processed
     */
    size_t getTotalRows() const { return totalRows; }

    /**
     * @brief Get number of invalid rows encountered
     */
    size_t getInvalidRows() const { return invalidRows; }

    /**
     * @brief Get validation errors encountered during parsing
     */
    const std::vector<std::string> &getErrors() const { return errors; }

private:
    std::string filepath;
    size_t totalRows;
    size_t invalidRows;
    std::vector<std::string> errors;

    /**
     * @brief Parse a single CSV line
     *
     * @param line The CSV line to parse
     * @return OrderBookSnapshot if valid, throws exception otherwise
     */
    OrderBookSnapshot parseLine(const std::string &line, size_t lineNumber);

    /**
     * @brief Split a string by delimiter
     *
     * @param str String to split
     * @param delimiter Character delimiter
     * @return Vector of tokens
     */
    std::vector<std::string> split(const std::string &str, char delimiter) const;

    /**
     * @brief Trim whitespace from string
     *
     * @param str String to trim
     * @return Trimmed string
     */
    std::string trim(const std::string &str) const;

    /**
     * @brief Convert string to double with error handling
     *
     * @param str String to convert
     * @return Converted double value
     * @throws std::invalid_argument if conversion fails
     */
    double parseDouble(const std::string &str) const;
};

#endif // CSVREADER_H
