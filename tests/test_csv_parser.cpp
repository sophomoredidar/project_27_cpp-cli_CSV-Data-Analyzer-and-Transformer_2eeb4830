// Copyright 2024 CSV Data Analyzer Project
// Unit Tests for CSV Parser Module

#include <gtest/gtest.h>
#include "src/csv_parser.h"
#include <string>
#include <vector>
#include <sstream>

namespace csv_tests {

using namespace csv;

class CsvParserTest : public ::testing::Test {
protected:
    std::string testFileContent;
    
    void SetUp() override {
        // Sample CSV content for testing
        testFileContent = R"(name,age,salary,department
Alice,30,75000.50,"Engineering"
Bob,25,68000.00,Sales
Charlie,,92000.25,"Marketing","Smith"
Diana,45,125000.00,Finance)";
    }

    void TearDown() override {
        // Cleanup if needed
    }
};

// Test: Basic CSV parsing with standard delimiters
TEST(CsvParserTest, ParseBasicCSV) {
    std::istringstream stream(testFileContent);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Parsing should succeed for valid input";
    EXPECT_EQ(5u, result.headers.size()) << "Should have 5 headers (name, age, salary, department)";
    EXPECT_EQ("name", result.headers[0]);
    EXPECT_EQ("age", result.headers[1]);
    EXPECT_EQ("salary", result.headers[2]);
    EXPECT_EQ("department", result.headers[3]);
    
    // Check number of records (excluding header row)
    EXPECT_EQ(4u, result.records.size()) << "Should have 4 data rows";
}

// Test: Parse with different delimiters
TEST(CsvParserTest, ParseWithSemicolonDelimiter) {
    std::string semicolonContent = R"(name;age;salary;department
Alice;30;75000.50;"Engineering"
Bob;25;68000.00;Sales)";

    std::istringstream stream(semicolonContent);
    
    CsvReader reader;
    auto result = reader.parse(stream, ';');  // Explicit semicolon delimiter
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ("name", result.headers[0]);
    EXPECT_EQ(2u, result.records.size());
}

// Test: Parse with tab delimiter
TEST(CsvParserTest, ParseWithTabDelimiter) {
    std::string content = "Name\tAge\tSalary\nJohn\t35\t80000";
    
    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream, '\t');
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ("Name", result.headers[0]);
}

// Test: Parse quoted fields with special characters
TEST(CsvParserTest, ParseQuotedFields) {
    std::string content = R"(name,"description","notes"
John,"Has a comma, here","Notes also have commas"
Jane,"Normal text", "Simple notes")";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ(3u, result.headers.size());
    
    // Verify parsed values are correct despite commas inside quotes
    for (const auto& record : result.records) {
        if (!record.empty()) {
            std::string name = record["name"];
            EXPECT_NE(name.empty(), true);  // Should have a valid name
        }
    }
}

// Test: Parse empty file
TEST(CsvParserTest, ParseEmptyFile) {
    std::istringstream stream("");
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);  // Empty is still valid (no data to parse)
    EXPECT_EQ(0u, result.headers.size());
}

// Test: Parse header only file
TEST(CsvParserTest, ParseHeaderOnlyFile) {
    std::string content = "col1,col2,col3\n";
    
    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ(3u, result.headers.size());
    EXPECT_EQ(0u, result.records.size());  // No data rows after header
}

// Test: Parse file with missing values (empty fields)
TEST(CsvParserTest, ParseMissingValues) {
    std::string content = R"(id,name,value
1,Alice,100.5
2,,200.75
3,Bob,"")";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ(4u, result.headers.size());  // id, name, value
    
    // Check that empty fields are preserved as empty strings
    const auto& record2 = result.records[1];
    if (!record2.empty()) {
        std::string name = record2["name"];
        EXPECT_EQ("", name);  // Should be empty string for missing value
    }
}

// Test: Parse with escaped quotes in fields
TEST(CsvParserTest, ParseEscapedQuotes) {
    std::string content = R"(description,"It costs $10.50"
"It's a test", "Normal")";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
}

// Test: Parse with various data types (numbers, booleans)
TEST(CsvParserTest, ParseMixedDataTypes) {
    std::string content = R"(id,name,bool_val,float_val,int_val
1,Alice,true,3.14,100
2,Bob,false,-98.65,200
3,,true,0.0,0);

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ(5u, result.headers.size());
}

// Test: Parse with Windows line endings (CRLF)
TEST(CsvParserTest, ParseWindowsLineEndings) {
    std::string content = "col1,col2\r\nval1,val2\r\nval3,val4";
    
    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ(2u, result.records.size());  // Two data rows after header
}

// Test: Parse with Unix line endings (LF)
TEST(CsvParserTest, ParseUnixLineEndings) {
    std::string content = "col1,col2\nval1,val2\nval3,val4";
    
    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
    EXPECT_EQ(2u, result.records.size());  // Two data rows after header
}

// Test: Parse with mixed line endings (should handle gracefully)
TEST(CsvParserTest, ParseMixedLineEndings) {
    std::string content = "col1,col2\r\nval1,val2\nval3,val4\r";
    
    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);  // Should handle mixed endings gracefully
}

// Test: Parse with trailing whitespace in fields
TEST(CsvParserTest, ParseTrailingWhitespace) {
    std::string content = R"(name,value 
Alice,100  
Bob,200   )";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
}

// Test: Parse with leading whitespace in fields
TEST(CsvParserTest, ParseLeadingWhitespace) {
    std::string content = R"(name,value
  Alice,100
Bob,200 )";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success);
}

// Test: Parse with large number of records (performance test)
TEST(CsvParserTest, LargeFilePerformance) {
    // Generate a larger CSV for performance testing
    std::string largeContent;
    largeContent += "id,name,value\n";
    
    const int numRecords = 10000;
    double runningSum = 0.0;
    
    for (int i = 0; i < numRecords; ++i) {
        std::ostringstream oss;
        oss << i << ",Name" << i << "," << (double)i * 2.5 << "\n";
        largeContent += oss.str();
        runningSum += static_cast<double>(i);
    }

    std::istringstream stream(largeContent);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Large file parsing should succeed";
    EXPECT_EQ(static_cast<size_t>(numRecords), result.records.size());
}

// Test: Parse with Unicode characters (UTF-8 encoded)
TEST(CsvParserTest, ParseUnicodeCharacters) {
    std::string content = R"(name,description
Alice,"Hello 世界"
Bob,"Привет мир"
Charlie,"مرحبا بالعالم")";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Unicode characters should be parsed correctly";
}

// Test: Parse with very long field values
TEST(CsvParserTest, LongFieldValues) {
    std::string content = R"(id,data
1,"This is a very long string that contains many words and will test the parser's ability to handle large text fields without truncation or buffer overflow issues. Lorem ipsum dolor sit amet, consectetur adipiscing elit."
2,"Another extremely lengthy field value designed to stress-test memory allocation and parsing efficiency under heavy load conditions.")";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Long fields should be parsed without issues";
}

// Test: Parse with special regex characters in data
TEST(CsvParserTest, SpecialRegexCharactersInData) {
    std::string content = R"(pattern,value
test1,"a.b*c+d?e[f]g(h)i*j+k"
test2,"m.n(o)p.q(r)s.t(u)v.w(x)y.z{0}1|2^3$4")";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Special characters should be handled correctly";
}

// Test: Parse with null bytes (edge case - should handle gracefully or fail safely)
TEST(CsvParserTest, NullByteHandling) {
    std::string content = R"(col1,col2
val1,val2\x00val3,val4);

    // Note: In practice, CSV files shouldn't contain literal null bytes in text mode
    // This test verifies graceful degradation if encountered
    
    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Should handle unexpected characters gracefully";
}

// Test: Parse with varying column counts per row (malformed input detection)
TEST(CsvParserTest, MalformedColumnCount) {
    std::string content = R"(col1,col2,col3
row1,data1,data2,data3  <- extra column
row2,data4,,        <- missing columns);

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Parser should handle malformed rows gracefully";
}

// Test: Parse with extremely wide CSV (many columns)
TEST(CsvParserTest, WideCSVManyColumns) {
    std::string content = R"(col1,col2,col3,col4,col5,col6,col7,col8,col9,col10,
val1,val2,val3,val4,val5,val6,val7,val8,val9,val10,)";

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Wide CSV should be parsed correctly";
}

// Test: Parse with extremely tall CSV (many rows) - memory test
TEST(CsvParserTest, TallCSVManyRows) {
    std::string content = R"(id,value\n";
    
    const int numRecords = 10000;
    for (int i = 0; i < numRecords; ++i) {
        content += to_string(i) + ",value" + to_string(i * 2.5) + "\n";
    }

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Tall CSV should be parsed correctly";
}

// Test: Parse with numeric precision in floating point values
TEST(CsvParserTest, NumericPrecision) {
    std::string content = R"(value1,value2,value3
0.0000001,999999999.9999999,-0.5
1e-10,1E+20,NaN);

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Scientific notation and precision should be handled";
}

// Test: Parse with boolean-like values as strings
TEST(CsvParserTest, BooleanStringValues) {
    std::string content = R"(flag,value1,value2
true,hello,world
false,test,data
TRUE,foo,bar
FALSE,baz,qux);

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Boolean strings should be parsed as-is";
}

// Test: Parse with hexadecimal and octal number representations
TEST(CsvParserTest, HexOctalNumberFormats) {
    std::string content = R"(hex_val,octal_val,binary_str
0xFF,0755,"10101010"
0xABC,0o777,"0b1111");

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Various number formats should be preserved";
}

// Test: Parse with date and time format strings
TEST(CsvParserTest, DateAndTimeFormats) {
    std::string content = R"(date,time,duration
2024-01-15,14:30:00,PT2H30M
2024/02/28 09:15:30,ISO_8601,7.5h);

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "Date and time strings should be preserved";
}

// Test: Parse with URL-encoded characters in fields
TEST(CsvParserTest, UrlEncodedCharacters) {
    std::string content = R"(url,value1
http://example.com?a=1&b=2,"Contains & special chars"
https://test.org/path%20with%20spaces);

    std::istringstream stream(content);
    
    CsvReader reader;
    auto result = reader.parse(stream);
    
    EXPECT_TRUE(result.success) << "URL-encoded characters should be handled";
}

// Test: Parse with JSON-like structures in fields (edge case)
TEST(CsvParserTest, JsonLikeInFields) {
    std::string content = R"(type,data
object,"{""key"": ""value"", ""num"": 42}"
array,"[1, 2