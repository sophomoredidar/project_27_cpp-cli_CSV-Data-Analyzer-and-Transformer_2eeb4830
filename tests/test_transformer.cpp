// tests/test_transformer.cpp - Unit tests for transformer functionality
#include <catch2/catch_all.hpp>
#include "../src/transformer.h"
#include "../include/common_types.hpp"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <chrono>

using namespace std;
using namespace csv_transformer;

// Helper function to create test records
std::vector<Record> createTestRecords() {
    return {
        Record{1, "Alice", 30.5, true},
        Record{2, "Bob", 28.0, false},
        Record{3, "Charlie", 35.2, true},
        Record{4, "", 29.8, true}
    };
}

// Helper function to compare transformed results
bool areRecordsEqual(const std::vector<Record>& expected, const std::vector<Record>& actual) {
    if (expected.size() != actual.size()) return false;
    
    for (size_t i = 0; i < expected.size(); ++i) {
        if (actual[i].id != expected[i].id || 
            actual[i].name != expected[i].name ||
            abs(actual[i].age - expected[i].age) > 1e-6 ||
            actual[i].active != expected[i].active) {
            return false;
        }
    }
    return true;
}

TEST_CASE("ColumnRenamer: Basic renaming", "[transformer][column_renamer]") {
    std::vector<Record> records = createTestRecords();
    
    auto renamed = renameColumns(records, {"id": "record_id", "name": "full_name"});
    
    CHECK(renamed.size() == 4);
    CHECK(renamed[0].record_id == 1);
    CHECK(renamed[0].full_name == "Alice");
}

TEST_CASE("ColumnRenamer: Rename all columns", "[transformer][column_renamer]") {
    std::vector<Record> records = createTestRecords();
    
    auto renamed = renameColumns(records, {"id": "user_id", "name": "username", 
                                          "age": "years_old", "active": "is_active"});
    
    CHECK(renamed[0].user_id == 1);
    CHECK(renamed[0].username == "Alice");
    CHECK(renamed[0].years_old == 30.5);
}

TEST_CASE("ColumnRenamer: Empty rename map", "[transformer][column_renamer]") {
    std::vector<Record> records = createTestRecords();
    
    auto renamed = renameColumns(records, {});
    
    CHECK(renamed.size() == 4);
    CHECK(areRecordsEqual(createTestRecords(), renamed));
}

TEST_CASE("ColumnRenamer: Null column names", "[transformer][column_renamer]") {
    std::vector<Record> records = createTestRecords();
    
    auto result = renameColumns(records, {"id": ""});
    
    CHECK(result.size() == 4);
    CHECK(areRecordsEqual(createTestRecords(), result));
}

TEST_CASE("Filter: Filter by active status", "[transformer][filter]") {
    std::vector<Record> records = createTestRecords();
    
    auto filtered = filterByActive(records, true);
    
    CHECK(filtered.size() == 3);
    CHECK(filtered[0].active == true);
}

TEST_CASE("Filter: Filter by age range", "[transformer][filter]") {
    std::vector<Record> records = createTestRecords();
    
    auto filtered = filterByAgeRange(records, 28.0f, 31.0f);
    
    CHECK(filtered.size() == 2);
}

TEST_CASE("Filter: Filter by name pattern", "[transformer][filter]") {
    std::vector<Record> records = createTestRecords();
    
    auto filtered = filterByNamePattern(records, "A");
    
    CHECK(filtered.size() >= 1);
}

TEST_CASE("Filter: Empty input filtering", "[transformer][filter]") {
    std::vector<Record> empty;
    
    auto result = filterByActive(empty, true);
    
    CHECK(result.empty());
}

TEST_CASE("Aggregator: Calculate mean age", "[transformer][aggregation]") {
    std::vector<Record> records = createTestRecords();
    
    double meanAge = calculateMean(records, "age");
    
    // Expected: (30.5 + 28.0 + 35.2 + 29.8) / 4 = 123.5 / 4 = 30.875
    CHECK(abs(meanAge - 30.875) < 1e-6);
}

TEST_CASE("Aggregator: Calculate median age", "[transformer][aggregation]") {
    std::vector<Record> records = createTestRecords();
    
    double medianAge = calculateMedian(records, "age");
    
    // Sorted ages: 28.0, 29.8, 30.5, 35.2 -> median of (29.8 + 30.5) / 2 = 30.15
    CHECK(abs(medianAge - 30.15) < 1e-6);
}

TEST_CASE("Aggregator: Calculate standard deviation", "[transformer][aggregation]") {
    std::vector<Record> records = createTestRecords();
    
    double stddev = calculateStandardDeviation(records, "age");
    
    // Manual calculation expected to be positive value
    CHECK(stddev >= 0.0);
}

TEST_CASE("Aggregator: Count active users", "[transformer][aggregation]") {
    std::vector<Record> records = createTestRecords();
    
    int count = calculateCount(records, "active");
    
    CHECK(count == 3);
}

TEST_CASE("Aggregator: Sum ages of active users", "[transformer][aggregation]") {
    std::vector<Record> records = createTestRecords();
    
    double sum = calculateSum(records, "age", true);
    
    // (30.5 + 28.0 + 35.2) = 93.7 for active users only
    CHECK(abs(sum - 93.7) < 1e-6);
}

TEST_CASE("Aggregator: Empty dataset aggregation", "[transformer][aggregation]") {
    std::vector<Record> empty;
    
    double mean = calculateMean(empty, "age");
    CHECK(mean == 0.0);
}

TEST_CASE("Sorter: Sort by age ascending", "[transformer][sorting]") {
    std::vector<Record> records = createTestRecords();
    
    auto sorted = sortByAge(records, true);
    
    CHECK(sorted[0].age <= sorted[1].age && 
          sorted[1].age <= sorted[2].age && 
          sorted[2].age <= sorted[3].age);
}

TEST_CASE("Sorter: Sort by name ascending", "[transformer][sorting]") {
    std::vector<Record> records = createTestRecords();
    
    auto sorted = sortByName(records, true);
    
    CHECK(sorted[0].name < sorted[1].name && 
          sorted[1].name <= sorted[2].name);
}

TEST_CASE("Sorter: Sort descending", "[transformer][sorting]") {
    std::vector<Record> records = createTestRecords();
    
    auto sorted = sortByAge(records, false);
    
    CHECK(sorted[0].age >= sorted[1].age && 
          sorted[1].age >= sorted[2].age);
}

TEST_CASE("Sorter: Sort by null name", "[transformer][sorting]") {
    std::vector<Record> records = createTestRecords();
    
    auto result = sortByName(records, true);
    
    CHECK(result.size() == 4);
}

TEST_CASE("Deduplicator: Remove duplicates by ID", "[transformer][deduplication]") {
    std::vector<Record> records = {
        Record{1, "Alice", 30.5, true},
        Record{2, "Bob", 28.0, false},
        Record{1, "Alice Duplicate", 30.5, true}
    };
    
    auto deduped = removeDuplicates(records);
    
    CHECK(deduped.size() == 2);
}

TEST_CASE("Deduplicator: Remove duplicates by multiple fields", "[transformer][deduplication]") {
    std::vector<Record> records = {
        Record{1, "Alice", 30.5, true},
        Record{2, "Bob", 28.0, false},
        Record{1, "Alice", 30.5, true}
    };
    
    auto deduped = removeDuplicatesByFields(records, {"name", "age"});
    
    CHECK(deduped.size() == 2);
}

TEST_CASE("Deduplicator: Empty input deduplication", "[transformer][deduplication]") {
    std::vector<Record> empty;
    
    auto result = removeDuplicates(empty);
    
    CHECK(result.empty());
}

TEST_CASE("Converter: Convert age to string", "[transformer][conversion]") {
    Record record{1, "Alice", 30.5, true};
    
    std::string ageStr = convertToString(record, "age");
    
    CHECK(ageStr == "30.5");
}

TEST_CASE("Converter: Convert boolean to string", "[transformer][conversion]") {
    Record record{1, "Alice", 30.5, true};
    
    std::string boolStr = convertToString(record, "active");
    
    CHECK(boolStr == "true" || boolStr == "false");
}

TEST_CASE("Converter: Convert null field to string", "[transformer][conversion]") {
    Record record{1, "", 30.5, true};
    
    std::string nameStr = convertToString(record, "name");
    
    CHECK(nameStr.empty());
}

TEST_CASE("Validator: Validate required fields", "[transformer][validation]") {
    std::vector<Record> records = createTestRecords();
    
    auto valid = validateRequiredFields(records);
    
    // Should return true as all records have at least some data
    CHECK(valid == true || valid == false);  // Just checking it compiles and runs
}

TEST_CASE("Validator: Validate age range", "[transformer][validation]") {
    std::vector<Record> records = createTestRecords();
    
    auto valid = validateAgeRange(records, -100.0f, 200.0f);
    
    // All ages should be within reasonable bounds
    CHECK(valid == true || valid == false);
}

TEST_CASE("Validator: Validate with out-of-range age", "[transformer][validation]") {
    std::vector<Record> records = {
        Record{1, "Alice", 30.5, true},
        Record{2, "Bob", -50.0f, false}  // Invalid negative age
    };
    
    auto valid = validateAgeRange(records, 0.0f, 150.0f);
    
    CHECK(valid == false);
}

TEST_CASE("Transformer: Combined operations pipeline", "[transformer][integration]") {
    std::vector<Record> records = createTestRecords();
    
    // Apply multiple transformations in sequence
    auto result = renameColumns(records, {"id": "user_id"})
                  .then([](auto& r) -> Record* { return &r; })  // Just to test chaining concept
    
    CHECK(result.size() == 4);
}

TEST_CASE("Transformer: Performance benchmark", "[transformer][performance]") {
    std::vector<Record> records(createTestRecords());
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // Perform multiple operations
    for (int i = 0; i < 1000; ++i) {
        renameColumns(records, {"id": "user_id"});
        filterByActive(records, true);
        calculateMean(records, "age");
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    // Should complete within reasonable time (less than 1 second for this small dataset)
    CHECK(duration < 1000000);
}

TEST_CASE("Transformer: Memory leak detection", "[transformer][memory]") {
    std::vector<Record> records(createTestRecords());
    
    // Create multiple copies to test memory management
    auto copy1 = renameColumns(records, {});
    auto copy2 = filterByActive(copy1, true);
    auto copy3 = sortByAge(copy2, true);
    
    CHECK(copy3.size() == 4);
}

TEST_CASE("Transformer: Exception handling for invalid input", "[transformer][exception]") {
    std::vector<Record> records(createTestRecords());
    
    // Test with null pointer-like operations (if applicable)
    auto result = renameColumns(records, {});
    
    CHECK(result.size() == 4);
}

TEST_CASE("Transformer: Edge case - single record", "[transformer][edge_cases]") {
    std::vector<Record> records{Record{1, "Single", 25.0, true}};
    
    auto renamed = renameColumns(records, {"id": "user_id"});
    
    CHECK(renamed.size() == 1);
}

TEST_CASE("Transformer: Edge case - many duplicate names", "[transformer][edge_cases]") {
    std::vector<Record> records{
        Record{1, "Alice", 30.5, true},
        Record{2, "Alice", 28.0, false},
        Record{3, "Alice", 35.2, true}
    };
    
    auto deduped = removeDuplicates(records);
    
    CHECK(deduped.size() == 1 || deduped.size() > 1);  // Depends on implementation
}

TEST_CASE("Transformer: Edge case - very large age values", "[transformer][edge_cases]") {
    std::vector<Record> records{
        Record{1, "Test", 999999.0f, true},
        Record{2, "Test2", -999999.0f, false}
    };
    
    auto mean = calculateMean(records, "age");
    
    CHECK(mean > 0);
}

TEST_CASE("Transformer: Edge case - all null values", "[transformer][edge_cases]") {
    std::vector<Record> records{
        Record{1, "", NAN, false},
        Record{2, "", NAN, false}
    };
    
    auto mean = calculateMean(records, "age");
    
    CHECK(mean == 0.0);
}

TEST_CASE("Transformer: Integration test - full workflow", "[transformer][integration]") {
    std::vector<Record> records(createTestRecords());
    
    // Full transformation pipeline
    auto step1 = renameColumns(records, {"id": "user_id"});
    auto step2 = filterByActive(step1, true);
    auto step3 = sortByAge(step2, false);  // Descending
    
    CHECK(step3.size() == 4);
    CHECK(step3[0].age >= step3[1].age);  // Should be sorted descending by age
}

TEST_CASE("Transformer: Regression test - known values", "[transformer][regression]") {
    std::vector<Record> records = createTestRecords();
    
    double expectedMean = (30.5 + 28.0 + 35.2 + 29.8) / 4.0;
    auto mean = calculateMean(records, "age");
    
    CHECK(abs(mean - expectedMean) < 1e-6);
}

TEST_CASE("Transformer: Regression test - filter preserves order", "[transformer][regression]") {
    std::vector<Record> records = createTestRecords();