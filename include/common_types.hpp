#include <string>
#include <vector>
#include <variant>
#include <optional>
#include <functional>
#include <cstdint>
#include <chrono>

namespace csv_analyzer {

// Forward declarations for internal types used in the namespace
struct ColumnMetadata;
enum class DataType : uint8_t {
    STRING,
    INTEGER,
    FLOAT,
    DATE,
    TIMESTAMP,
    BOOLEAN,
    UNKNOWN
};

/**
 * @brief Represents a single record (row) from CSV data.
 */
struct Record {
    std::vector<std::variant<std::string, int64_t, double>> fields;
    
    // Helper to get field value as string
    [[nodiscard]] std::optional<std::string> getString(size_t index = 0) const;
    
    // Helper to get field value as integer
    [[nodiscard]] std::optional<int64_t> getInt(size_t index = 0) const;
    
    // Helper to get field value as double
    [[nodiscard]] std::optional<double> getDouble(size_t index = 0) const;
    
    // Check if record is valid (has expected number of fields)
    [[nodiscard]] bool isValid() const noexcept {
        return !fields.empty();
    }
};

/**
 * @brief Metadata for a single column in the CSV dataset.
 */
struct ColumnMetadata {
    std::string name;
    DataType type = DataType::UNKNOWN;
    size_t index = 0;
    
    // Optional constraints
    bool nullable = true;
    int64_t min_value = INT64_MIN;
    int64_t max_value = INT64_MAX;
};

/**
 * @brief Represents a filter condition for record filtering.
 */
enum class FilterOperator {
    EQUALS,
    NOT_EQUALS,
    GREATER_THAN,
    LESS_THAN,
    GREATER_OR_EQUAL,
    LESS_OR_EQUAL,
    CONTAINS,
    STARTS_WITH,
    ENDS_WITH,
    IS_NULL,
    IS_NOT_NULL,
    IN_LIST
};

/**
 * @brief A filter condition that can be applied to records.
 */
struct FilterCondition {
    std::string column_name;
    DataType expected_type = DataType::STRING;
    FilterOperator operator_ = FilterOperator::EQUALS;
    
    // Value for comparison (stored as string for flexibility)
    std::variant<std::string, int64_t, double> value;
    
    // For IN_LIST operations: list of values to check against
    std::optional<std::vector<std::string>> in_list_values;
};

/**
 * @brief Configuration for aggregation operations.
 */
struct AggregationConfig {
    std::string group_by_column = "";
    std::string aggregate_function = "COUNT";  // COUNT, SUM, AVG, MIN, MAX
    
    // Target column name for the result (empty if creating new)
    std::string output_column = "";
    
    bool include_nulls_in_aggregation = false;
};

/**
 * @brief Represents a transformation operation to apply.
 */
enum class TransformationType {
    RENAME,
    FILTER_ROWS,
    SORT_COLUMN,
    ADD_COLUMN,
    REMOVE_DUPLICATES,
    AGGREGATE
};

struct TransformOperation {
    TransformationType type;
    
    union OperationData {
        // For rename: new column name
        std::string target_name;
        
        // For filter: list of conditions to apply
        std::vector<FilterCondition> filters;
        
        // For sort: column and order
        struct SortConfig {
            std::string column;
            bool ascending = true;
        } sort_config;
        
        // For add_column: expression or reference
        struct AddColumnData {
            std::string source_columns;  // comma-separated list of columns to combine
            char delimiter = ',';
        };
    };
};

/**
 * @brief Utility function to check if a value matches the filter condition.
 */
[[nodiscard]] inline bool evaluateFilter(const Record& record, const FilterCondition& cond) {
    auto getValue = [&](size_t idx) -> std::optional<std::variant<std::string, int64_t, double>> {
        return static_cast<const Record*>(&record)->fields[idx];
    };

    switch (cond.operator_) {
        case FilterOperator::EQUALS:
            if (!getValue(0).has_value()) return false;
            auto val = std::get<std::string>(getValue(0).value());
            return val == cond.value.template emplace<std::string>();
        
        case FilterOperator::NOT_EQUALS:
            if (!getValue(0).has_value()) return true;  // NULL != anything
            auto strVal = getValue(0).template emplace<std::string>();
            return !(strVal.has_value() && *strVal == cond.value.template emplace<std::string>());
        
        case FilterOperator::GREATER_THAN: {
            if (!getValue(0).has_value()) return false;  // NULL < anything is false in SQL terms
            auto num = getValue(0).template emplace<int64_t>();
            return num.has_value() && *num > cond.value.template emplace<int64_t>();
        }
        
        case FilterOperator::LESS_THAN: {
            if (!getValue(0).has_value()) return false;
            auto num = getValue(0).template emplace<double>();
            return num.has_value() && *num < cond.value.template emplace<double>();
        }
        
        case FilterOperator::CONTAINS: {
            if (!getValue(0).has_value()) return false;
            const std::string& strVal = getValue(0).template emplace<std::string>().value();
            auto searchStr = cond.value.template emplace<std::string>();
            return !searchStr.has_value() || strVal.find(searchStr.value()) != std::string::npos;
        }
        
        case FilterOperator::IS_NULL:
            return getValue(0).no_value();
            
        default:
            return true;  // Unknown operators pass through
    }
}

/**
 * @brief Column metadata accessor for type-safe field access.
 */
struct ColumnAccessor {
private:
    const Record& record_;
public:
    explicit ColumnAccessor(const Record& rec) : record_(rec) {}
    
    [[nodiscard]] std::string toString(size_t index = 0) const;
    [[nodiscard]] int64_t toInt(size_t index = 0) const;
    [[nodiscard]] double toDouble(size_t index = 0) const;
};

} // namespace csv_analyzer

#endif // INCLUDE_COMMON_TYPES_HPP_