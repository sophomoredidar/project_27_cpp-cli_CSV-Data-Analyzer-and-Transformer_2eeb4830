#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <memory>
#include "src/csv_parser.h"
#include "src/transformer.h"
#include "src/analyzer.h"

// Command line options structure
struct CommandLineOptions {
    std::string inputFile;
    std::string outputFile;
    std::vector<std::string> columnsToSelect;
    bool verbose = false;
    std::string operation = "";  // parse, transform, analyze, aggregate
    
    static CommandLineOptions fromArgs(int argc, char* argv[]) {
        CommandLineOptions options{};
        
        for (int i = 1; i < argc; ++i) {
            const std::string arg(argv[i]);
            
            if (arg == "--help" || arg == "-h") {
                printHelp();
                exit(0);
            } else if (arg == "--verbose" || arg == "-v") {
                options.verbose = true;
            } else if (!options.inputFile.empty() && !options.outputFile.empty()) {
                // Skip positional arguments for now, handled below
            } else if (arg.find("--operation=") != std::string::npos || 
                       arg.find("-o") == 0) {
                options.operation = extractValue(arg);
            } else if (!arg.empty() && !options.inputFile.empty()) {
                // Treat as input file argument
                break;
            } else if (arg.find("--select=") != std::string::npos || 
                       arg.find("-c") == 0) {
                options.columnsToSelect = parseColumns(arg);
            }
        }
        
        return options;
    }
    
private:
    static void printHelp() {
        std::cout << "CSV Data Analyzer and Transformer\n";
        std::cout << "=================================\n\n";
        std::cout << "Usage:\n";
        std::cout << "  csv-analyzer <input.csv> [options]\n\n";
        std::cout << "Options:\n";
        std::cout << "  --help, -h              Show this help message and exit\n";
        std::cout << "  --verbose, -v           Enable verbose output\n";
        std::cout << "  --operation=<op>        Operation to perform (parse|transform|analyze)\n";
        std::cout << "  --select=<cols>, -c     Comma-separated column names to select\n";
        std::cout << "\nExamples:\n";
        std::cout << "  csv-analyzer data.csv              # Parse and display CSV file\n";
        std::cout << "  csv-analyzer data.csv --verbose    # Verbose parsing output\n";
        std::cout << "  csv-analyzer data.csv -c name,age  # Select specific columns\n";
        std::cout << "  csv-analyzer data.csv --operation=analyze  # Statistical analysis\n";
    }
    
    static std::string extractValue(const std::string& arg) {
        size_t pos = arg.find('=');
        if (pos != std::string::npos) {
            return arg.substr(pos + 1);
        }
        return "";
    }
    
    static std::vector<std::string> parseColumns(const std::string& colSpec) {
        std::vector<std::string> columns;
        size_t start = 0, end = 0;
        
        while (end < colSpec.length()) {
            if (colSpec[end] == ',') {
                ++end;
            } else {
                auto nextComma = colSpec.find(',', end);
                if (nextComma != std::string::npos) {
                    end = nextComma + 1;
                } else {
                    end = colSpec.length();
                }
            }
            
            if (start < end) {
                columns.push_back(colSpec.substr(start, end - start));
            }
        }
        
        return columns;
    }
};

// Main application class
class CSVAnalyzerApp {
public:
    explicit CSVAnalyzerApp(const CommandLineOptions& options);
    
    int run();
    
private:
    CommandLineOptions m_options;
    
    void printHeader() const;
    void processFile();
    void parseAndDisplay();
    void transformData();
    void analyzeStatistics();
};

// Implementation of CSVAnalyzerApp methods

CSVAnalyzerApp::CSVAnalyzerApp(const CommandLineOptions& options) 
    : m_options(options) {}

int CSVAnalyzerApp::run() {
    printHeader();
    
    if (m_options.inputFile.empty()) {
        std::cerr << "Error: No input file specified\n";
        return 1;
    }
    
    // Check if input file exists
    std::ifstream test(m_options.inputFile);
    if (!test.is_open()) {
        std::cerr << "Error: Cannot open input file '" << m_options.inputFile 
                  << "'\n";
        return 1;
    }
    test.close();
    
    processFile();
    return 0;
}

void CSVAnalyzerApp::printHeader() const {
    std::cout << "=========================================\n";
    std::cout << "   CSV Data Analyzer and Transformer\n";
    std::cout << "=========================================\n\n";
    
    if (m_options.verbose) {
        std::cout << "[DEBUG] Operation: " << m_options.operation << "\n";
        std::cout << "[DEBUG] Input file: " << m_options.inputFile << "\n";
        
        if (!m_options.columnsToSelect.empty()) {
            std::cout << "[DEBUG] Columns to select:\n";
            for (const auto& col : m_options.columnsToSelect) {
                std::cout << "    - " << col << "\n";
            }
        }
    }
}

void CSVAnalyzerApp::processFile() {
    if (!m_options.operation.empty()) {
        switch (m_options.operation[0]) {
            case 'p':  // parse
                std::cout << "[INFO] Performing parsing operation...\n";
                parseAndDisplay();
                break;
                
            case 't':  // transform
                std::cout << "[INFO] Performing transformation operations...\n";
                transformData();
                break;
                
            case 'a':  // analyze
                std::cout << "[INFO] Performing statistical analysis...\n";
                analyzeStatistics();
                break;
                
            default:
                std::cerr << "Error: Unknown operation '" 
                          << m_options.operation << "'\n\n";
                printHelpAndExit(1);
        }
    } else {
        // Default behavior: parse and display with optional column selection
        std::cout << "[INFO] Parsing CSV file...\n";
        parseAndDisplay();
        
        if (!m_options.columnsToSelect.empty()) {
            std::cout << "\n[INFO] Selected columns:\n";
            for (const auto& col : m_options.columnsToSelect) {
                std::cout << "    - " << col << "\n";
            }
        }
    }
}

void CSVAnalyzerApp::parseAndDisplay() {
    try {
        // Create a temporary file to store parsed data for display
        auto parser = std::make_unique<CSVParser>();
        
        if (!parser->loadFile(m_options.inputFile)) {
            throw std::runtime_error("Failed to load CSV file");
        }
        
        const auto& records = parser->getRecords();
        const auto& headers = parser->getHeaders();
        
        // Display header row
        std::cout << "\n[DATA] Header Row:\n";
        for (size_t i = 0; i < headers.size() && i < 100; ++i) {
            if (m_options.columnsToSelect.empty()) {
                std::cout << "   Column " << i + 1 << ": '" << headers[i] << "'\n";
            } else {
                // Find column index in selected columns
                auto it = std::find(m_options.columnsToSelect.begin(), 
                                   m_options.columnsToSelect.end(), headers[i]);
                if (it != m_options.columnsToSelect.end()) {
                    size_t idx = static_cast<size_t>(std::distance(
                        m_options.columnsToSelect.begin(), it));
                    std::cout << "   Selected Column " << idx + 1 
                              << ": '" << headers[i] << "'\n";
                } else if (m_options.verbose) {
                    std::cout << "   [SKIPPED] Column: '" << headers[i] << "'\n";
                }
            }
        }
        
        // Display first 10 data rows as sample
        size_t displayLimit = m_options.columnsToSelect.empty() ? 
                            static_cast<size_t>(std::min(records.size(), std::size_t(10))) : 
                            static_cast<size_t>(m_options.columnsToSelect.size());
        
        if (displayLimit > 0) {
            std::cout << "\n[DATA] Sample Data Rows:\n";
            
            for (auto it = records.begin(); 
                 it != records.end() && 
                 static_cast<ptrdiff_t>(std::distance(records.begin(), it)) < displayLimit;
                 ++it) {
                if (!m_options.columnsToSelect.empty()) {
                    // Display only selected columns
                    bool first = true;
                    for (const auto& colName : m_options.columnsToSelect) {
                        size_t idx = 0;
                        for (; idx < headers.size() && 
                               !headers[idx].compare(colName); ++idx);
                        
                        if (!first || m_options.verbose) std::cout << " | ";
                        first = false;
                        // Handle potential parsing issues gracefully
                        auto valIt = it->find(idx, std::string::npos);
                        if (valIt != it->end()) {
                            std::cout << *valIt;
                        } else {
                            std::cout << "<missing>";
                        }
                    }
                } else {
                    // Display all columns with limited width per column
                    bool first = true;
                    for (size_t i = 0; 
                         i < headers.size() && i < 100; ++i) {
                        if (!first || m_options.verbose) std::cout << " | ";
                        first = false;
                        
                        auto valIt = it->find(i, std::string::npos);
                        if (valIt != it->end()) {
                            // Truncate long values for display
                            const size_t maxLen = 40;
                            std::cout << (*valIt).substr(0, 
                                std::min((*valIt).length(), maxLen));
                            
                            if ((*valIt).length() > maxLen) {
                                std::cout << "...";
                            }
                        } else {
                            std::cout << "<missing>";
                        }
                    }
                }
                std::cout << "\n";
            }
        }
        
        // Summary statistics
        std::cout << "\n[SUMMARY] File Statistics:\n";
        std::cout << "    Total records:   " << records.size() << "\n";
        std::cout << "    Header columns:  " << headers.size() << "\n";
        
        if (!m_options.columnsToSelect.empty()) {
            size_t selectedCount = 0;
            for (const auto& col : m_options.columnsToSelect) {
                bool found = false;
                for (size_t i = 0; 
                     !found && i < headers.size(); ++i) {
                    if (!headers[i].compare(col)) {
                        selectedCount++;
                        found = true;
                        break;
                    }
                }
            }
            std::cout << "    Selected columns: " << selectedCount << "\n";
        }
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Failed to parse CSV file: " 
                  << e.what() << "\n\n";
        throw;
    }
}

void CSVAnalyzerApp::transformData() {
    try {
        auto parser = std::make_unique<CSVParser>();
        
        if (!parser->loadFile(m_options.inputFile)) {
            throw std::runtime_error("Failed to load CSV file");
        }
        
        const auto& headers = parser->getHeaders();
        size_t numColumns = headers.size();
        
        // Create transformed records with selected columns only
        if (!m_options.columnsToSelect.empty()) {
            std::vector<size_t> columnIndices;
            
            for (const auto& colName : m_options.columnsToSelect) {
                bool found = false;
                for (size_t i = 0; !found && i < numColumns; ++i) {
                    if (!headers[i].compare(colName)) {
                        columnIndices.push_back(i);
                        found = true;
                        break;
                    }
                }
            }
            
            // Create transformed records
            std::vector<std::string> transformedRecords;
            auto& originalRecords = parser->getRecords();
            
            for (const auto& record : originalRecords) {
                std::string rowStr;
                bool first = true;
                
                for (size_t idx : columnIndices) {
                    if (!first || m_options.verbose) rowStr += " | ";
                    first = false;
                    
                    auto valIt = record.find(idx, std::string::npos);
                    if (valIt != record.end()) {
                        // Escape quotes for CSV output
                        std::string value = *valIt;
                        size_t quotePos = 0;
                        
                        while ((quotePos = value.find('"', quotePos)) != std::string::npos) {
                            value.insert(quotePos, "\"\"");
                            ++quotePos;
                        }
                        
                        rowStr += "\"" + value + "\"";
                    } else if (m_options.verbose) {
                        rowStr += "<missing>";
                    }
                }
                
                transformedRecords.push_back(rowStr);
            }
            
            // Output transformed data to console or file
            std::cout << "\n[TRANSFORM] Transformed Data:\n";
            for (const auto& row : transformedRecords) {
                std::cout << row << "\n";
            }
        } else if (!m_options.outputFile.empty()) {
            // Output all data to file with proper CSV formatting
            std::ofstream outFile(m_options.outputFile);
            
            if (!outFile.is_open()) {
                throw std::runtime_error("Cannot open output file for writing");
            }
            
            auto& originalRecords = parser->getRecords();
            
            // Write header row
            bool first = true;
            for (size_t i = 0; 
                 !first && i < numColumns; ++i) {
                if (!headers[i].empty()) {
                    std::string escapedHeader = headers[i];
                    
                    // Escape quotes in header names
                    size_t quotePos = 0;
                    while ((quotePos = escapedHeader.find('"', quotePos)) != 
                           std::string::npos) {
                        escapedHeader.insert(quotePos, "\"\"");
                        ++quotePos;
                    }
                    
                    if (first || m_options.verbose) outFile << " | ";
                    first = false;
                    outFile << "\"" << escapedHeader << "\"";
                } else if (m_options.verbose) {
                    outFile << "<empty>";
                }
            }
            outFile << "\n";
            
            // Write data rows
            for (const auto& record : originalRecords) {
                bool first = true;
                
                for (size_t i = 0; 
                     !first && i < numColumns; ++i) {
                    if (!record.empty() && record.size() > static_cast<size_t>(i)) {
                        std::string value = *record.find(i, std::string::npos);
                        
                        // Escape quotes in values
                        size_t quotePos = 0;
                        while ((quotePos = value.find('"', quotePos)) !=