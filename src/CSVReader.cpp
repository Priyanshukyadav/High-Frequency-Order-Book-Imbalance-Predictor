#include "CSVReader.h"
#include <algorithm>
#include <cctype>

CSVReader::CSVReader(const std::string &filepath)
    : filepath(filepath), totalRows(0), invalidRows(0)
{
}

size_t CSVReader::readIntoOrderBook(OrderBook &orderBook)
{
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        throw std::runtime_error("Cannot open file: " + filepath);
    }

    std::string line;
    size_t lineNumber = 0;

    // Read header line
    if (!std::getline(file, line))
    {
        throw std::runtime_error("File is empty: " + filepath);
    }
    lineNumber++;

    // Process data lines
    while (std::getline(file, line))
    {
        lineNumber++;
        totalRows++;

        // Skip empty lines
        if (line.empty() || line.find_first_not_of(" \t\r\n") == std::string::npos)
        {
            continue;
        }

        try
        {
            OrderBookSnapshot snapshot = parseLine(line, lineNumber);
            orderBook.addSnapshot(snapshot);
        }
        catch (const std::exception &e)
        {
            invalidRows++;
            std::string errorMsg = "Line " + std::to_string(lineNumber) + ": " + e.what();
            errors.push_back(errorMsg);
        }
    }

    file.close();
    return totalRows - invalidRows;
}

OrderBookSnapshot CSVReader::parseLine(const std::string &line, size_t lineNumber)
{
    std::vector<std::string> tokens = split(line, ',');

    if (tokens.size() != 5)
    {
        throw std::invalid_argument("Expected 5 fields, got " + std::to_string(tokens.size()));
    }

    OrderBookSnapshot snapshot;
    try
    {
        snapshot.timestamp = trim(tokens[0]);
        snapshot.bidPrice = parseDouble(tokens[1]);
        snapshot.bidVolume = parseDouble(tokens[2]);
        snapshot.askPrice = parseDouble(tokens[3]);
        snapshot.askVolume = parseDouble(tokens[4]);

        if (!snapshot.isValid())
        {
            throw std::invalid_argument("Invalid snapshot values");
        }
    }
    catch (const std::exception &e)
    {
        throw std::invalid_argument(std::string("Parse error: ") + e.what());
    }

    return snapshot;
}

std::vector<std::string> CSVReader::split(const std::string &str, char delimiter) const
{
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;

    while (std::getline(ss, token, delimiter))
    {
        tokens.push_back(token);
    }

    return tokens;
}

std::string CSVReader::trim(const std::string &str) const
{
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
    {
        return "";
    }

    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

double CSVReader::parseDouble(const std::string &str) const
{
    std::string trimmed = trim(str);
    if (trimmed.empty())
    {
        throw std::invalid_argument("Empty numeric field");
    }

    try
    {
        size_t idx;
        double value = std::stod(trimmed, &idx);

        // Ensure the entire string was consumed
        if (idx != trimmed.length())
        {
            throw std::invalid_argument("Invalid numeric value: " + trimmed);
        }

        return value;
    }
    catch (const std::invalid_argument &e)
    {
        throw std::invalid_argument("Cannot convert to double: " + trimmed);
    }
    catch (const std::out_of_range &e)
    {
        throw std::invalid_argument("Numeric value out of range: " + trimmed);
    }
}
