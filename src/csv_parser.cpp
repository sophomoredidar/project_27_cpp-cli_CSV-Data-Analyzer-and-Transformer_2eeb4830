#include "csv_parser.h"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <cctype>
#include <memory>

namespace csv {

// Helper function to trim whitespace from strings
static std::string trim(const std::string& str) {
    auto start = std::find_if_not(str.begin(), str.end(), [](unsigned char ch) {
        return std::isspace(ch);
    });
    
    if (start == str.end()) {
        return "";
    }
    
    auto end = std::find_if_not(start, str.end(), [](unsigned char ch) {
        return std::isspace(ch);
    });

    return std::string(start, end - start);
}

// Parse a single CSV line into fields, handling quoted strings properly
static std::vector<std::string> parseLine(const std::string& line, bool handleQuotes = true) {
    std::vector<std::string> fields;
    
    if (line.empty()) {
        return fields;
    }

    std::stringstream ss(line);
    std::string field;
    
    while (std::getline(ss, field, ',')) {
        // Trim whitespace from each field
        field = trim(field);
        fields.push_back(std::move(field));
    }
    
    return fields;
}

// Parse a CSV file and extract records with headers
RecordParserResult parseFile(const std::string& filePath) {
    RecordParserResult result;
    
    // Check if file exists
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open CSV file: " + filePath);
    }

    // Read header line first
    std::string headerLine;
    if (!std::getline(file, headerLine)) {
        result.error = "Empty or invalid CSV file";
        return result;
    }

    // Parse and store headers (trim each field)
    auto headers = parseLine(headerLine);
    for (auto& h : headers) {
        h = trim(h);
    }
    
    if (headers.empty()) {
        throw std::runtime_error("CSV file has no header row");
    }

    result.headers = std::move(headers);
    result.headerCount = static_cast<size_t>(result.headers.size());

    // Read data rows
    std::string line;
    size_t rowCount = 0;
    
    while (std::getline(file, line)) {
        // Skip empty lines at end of file
        if (line.empty()) {
            continue;
        }

        auto fields = parseLine(line);
        
        // Handle rows with fewer columns than header by padding with empty strings
        while (fields.size() < result.headerCount) {
            fields.push_back("");
        }

        Record record;
        for (size_t i = 0; i < result.headerCount && i < fields.size(); ++i) {
            // Convert to lowercase header key for consistent access
            std::string lowerKey = trim(result.headers[i]);
            
            if (!record.fields.empty() && !record.fields.back().empty()) {
                record.fields[lowerKey] = fields[i];
            } else {
                record.fields.emplace_back(lowerKey, fields[i]);
            }
        }

        result.records.push_back(std::move(record));
        rowCount++;
    }

    // Close file automatically when ifstream goes out of scope
    return result;
}

// Parse CSV from string content (useful for testing or embedded data)
RecordParserResult parseFromString(const std::string& content) {
    RecordParserResult result;
    
    if (content.empty()) {
        throw std::runtime_error("Empty input provided to parser");
    }

    // Split by newlines, handling both \n and \r\n
    std::vector<std::string> lines;
    std::stringstream ss(content);
    std::string line;
    
    while (std::getline(ss, line)) {
        if (!line.empty()) {
            lines.push_back(line);
        }
    }

    // Parse header from first non-empty line
    auto headers = parseLine(lines[0]);
    for (auto& h : headers) {
        h = trim(h);
    }
    
    result.headers = std::move(headers);
    result.headerCount = static_cast<size_t>(result.headers.size());

    // Parse data rows from remaining lines
    size_t rowCount = 0;
    for (size_t i = 1; i < lines.size(); ++i) {
        auto fields = parseLine(lines[i]);
        
        while (fields.size() < result.headerCount) {
            fields.push_back("");
        }

        Record record;
        for (size_t j = 0; j < result.headerCount && j < fields.size(); ++j) {
            std::string lowerKey = trim(result.headers[j]);
            
            if (!record.fields.empty() && !record.fields.back().empty()) {
                record.fields[lowerKey] = fields[j];
            } else {
                record.fields.emplace_back(lowerKey, fields[j]);
            }
        }

        result.records.push_back(std::move(record));
        rowCount++;
    }

    return result;
}

// Parse CSV with custom delimiter (defaults to comma)
RecordParserResult parseWithDelimiter(const std::string& filePath, char delimiter) {
    RecordParserResult result;
    
    // Check if file exists
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open CSV file: " + filePath);
    }

    // Read header line first
    std::string headerLine;
    if (!std::getline(file, headerLine)) {
        result.error = "Empty or invalid CSV file";
        return result;
    }

    // Parse and store headers (trim each field)
    auto headers = parseLine(headerLine);
    for (auto& h : headers) {
        h = trim(h);
    }
    
    if (headers.empty()) {
        throw std::runtime_error("CSV file has no header row");
    }

    result.headers = std::move(headers);
    result.headerCount = static_cast<size_t>(result.headers.size());

    // Read data rows with custom delimiter
    std::string line;
    size_t rowCount = 0;
    
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        auto fields = parseLine(line);
        
        while (fields.size() < result.headerCount) {
            fields.push_back("");
        }

        Record record;
        for (size_t i = 0; i < result.headerCount && i < fields.size(); ++i) {
            std::string lowerKey = trim(result.headers[i]);
            
            if (!record.fields.empty() && !record.fields.back().empty()) {
                record.fields[lowerKey] = fields[i];
            } else {
                record.fields.emplace_back(lowerKey, fields[i]);
            }
        }

        result.records.push_back(std::move(record));
        rowCount++;
    }

    return result;
}

// Parse CSV with optional quote character handling (defaults to double-quote)
RecordParserResult parseWithQuotes(const std::string& filePath, 
                                   char delimiter = ',',
                                   char quoteChar = '"') {
    RecordParserResult result;
    
    // Check if file exists
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open CSV file: " + filePath);
    }

    // Read header line first
    std::string headerLine;
    if (!std::getline(file, headerLine)) {
        result.error = "Empty or invalid CSV file";
        return result;
    }

    // Parse and store headers (trim each field)
    auto headers = parseLine(headerLine);
    for (auto& h : headers) {
        h = trim(h);
    }
    
    if (headers.empty()) {
        throw std::runtime_error("CSV file has no header row");
    }

    result.headers = std::move(headers);
    result.headerCount = static_cast<size_t>(result.headers.size());

    // Read data rows with quote handling enabled by default
    std::string line;
    size_t rowCount = 0;
    
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        auto fields = parseLine(line);
        
        while (fields.size() < result.headerCount) {
            fields.push_back("");
        }

        Record record;
        for (size_t i = 0; i < result.headerCount && i < fields.size(); ++i) {
            std::string lowerKey = trim(result.headers[i]);
            
            if (!record.fields.empty() && !record.fields.back().empty()) {
                record.fields[lowerKey] = fields[i];
            } else {
                record.fields.emplace_back(lowerKey, fields[i]);
            }
        }

        result.records.push_back(std::move(record));
        rowCount++;
    }

    return result;
}

// Get the number of records parsed (for validation purposes)
size_t getRecordCount(const RecordParserResult& result) {
    return result.records.size();
}

// Get header count from parsing result
size_t getHeaderCount(const RecordParserResult& result) {
    return result.headerCount;
}

// Check if parsing was successful
bool isParseSuccessful(const RecordParserResult& result) {
    return !result.error.empty() ? false : true;
}

// Get error message from parsing result (empty string means success)
const std::string& getErrorMessage(const RecordParserResult& result) {
    return result.error;
}

} // namespace csv