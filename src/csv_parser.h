#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include "common_types.hpp"

namespace csv_parser {

/**
 * @brief Parse a complete CSV file and extract all records with headers.
 * 
 * Handles various edge cases including:
 * - Quoted fields containing commas or newlines (basic support)
 * - Different line endings (\n, \r\n, \r)
 * - Empty lines at end of file
 * - Missing values represented as empty strings
 * 
 * @param filepath Path to the CSV file to parse
 * @return std::optional<CSVResult> containing parsed data on success,
 *         or an error message if parsing fails (file not found, invalid format)
 */
std::optional<CSVResult> parseFile(const std::string& filepath);

/**
 * @brief Parse a single CSV line into individual field values.
 * 
 * This is the core parsing logic that handles quoted fields and escapes.
 * 
 * @param line A single line from the CSV file (without trailing newline)
 * @return Vector of field strings, empty if line cannot be parsed
 */
std::vector<std::string> parseLine(const std::string& line);

/**
 * @brief Extract column headers from a header row string.
 * 
 * The first non-empty line in the CSV file is treated as headers.
 * 
 * @param headerRow The header line content (without newline characters)
 * @return Vector of column names, empty if parsing fails
 */
std::vector<std::string> extractHeaders(const std::string& headerRow);

/**
 * @brief Get the number of columns in a parsed record.
 * 
 * @param record The CSVRecord to query
 * @return Number of fields/columns in the record, 0 if invalid
 */
[[nodiscard]] uint32_t getColumnCount(const Record& record) noexcept;

/**
 * @brief Check if a record has valid data (non-empty).
 * 
 * A record is considered empty if all field values are empty strings.
 * 
 * @param record The CSVRecord to check
 * @return true if the record contains at least one non-empty value, false otherwise
 */
[[nodiscard]] bool hasValidData(const Record& record) noexcept;

/**
 * @brief Get a specific column's value from a record by index.
 * 
 * Returns empty string if index is out of bounds or record is invalid.
 * 
 * @param record The CSVRecord to query
 * @param columnIndex Zero-based column index (0 = first column)
 * @return Column value as string, empty on failure
 */
[[nodiscard]] std::string getColumnValue(const Record& record, uint32_t columnIndex);

/**
 * @brief Get a specific column's value from a record by name.
 * 
 * Performs case-insensitive lookup against header names if available.
 * Falls back to positional access if headers are not stored with the record.
 * 
 * @param record The CSVRecord to query
 * @param columnName Name of the column (case-insensitive)
 * @return Column value as string, empty on failure
 */
[[nodiscard]] std::string getColumnByName(const Record& record, const std::string& columnName);

/**
 * @brief Validate that a file exists and is readable.
 * 
 * Performs basic validation before attempting to parse.
 * 
 * @param filepath Path to the CSV file
 * @return true if file exists and is accessible for reading, false otherwise
 */
[[nodiscard]] bool validateFile(const std::string& filepath) noexcept;

/**
 * @brief Read entire file content into a string buffer.
 * 
 * Uses efficient memory allocation with automatic cleanup via RAII.
 * 
 * @param filepath Path to the CSV file
 * @return Optional containing file contents on success, error message otherwise
 */
std::optional<std::string> readFileContent(const std::string& filepath);

/**
 * @brief Normalize line endings in a string (convert \r\n and \r to \n).
 * 
 * This ensures consistent parsing regardless of source file format.
 * 
 * @param content String with mixed line ending formats
 * @return Content with normalized Unix-style line endings
 */
std::string normalizeLineEndings(const std::string& content);

/**
 * @brief Calculate the expected number of records from a CSV header row.
 * 
 * This is useful for pre-allocation and validation purposes.
 * 
 * @param headers The header names extracted from first line
 * @return Number of columns in the dataset, 0 if empty or invalid input
 */
[[nodiscard]] uint32_t getExpectedColumnCount(const std::vector<std::string>& headers) noexcept;

/**
 * @brief Create an empty record with specified column count.
 * 
 * Useful for pre-allocating records when processing large files in batches.
 * 
 * @param numColumns Number of columns to initialize the record with
 * @return Empty CSVRecord ready to be populated, or nullopt on failure
 */
std::optional<Record> createEmptyRecord(uint32_t numColumns);

/**
 * @brief Clear all data from a record.
 * 
 * Resets field values and metadata without deallocating memory.
 * 
 * @param record The CSVRecord to clear
 */
void clearRecord(Record& record) noexcept;

} // namespace csv_parser

#endif // CSV_PARSER_H