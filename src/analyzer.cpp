#include "analyzer.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <sstream>
#include <iomanip>

namespace analyzer {

// Helper function to calculate mean of a vector of numeric values
double calculateMean(const std::vector<double>& values) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot calculate mean of empty dataset");
    }
    
    double sum = 0.0;
    for (const auto& value : values) {
        sum += value;
    }
    return sum / static_cast<double>(values.size());
}

// Helper function to sort a copy of the vector and calculate median
double calculateMedian(const std::vector<double>& values) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot calculate median of empty dataset");
    }
    
    // Create a sorted copy without modifying original data
    auto sortedValues = values;
    std::sort(sortedValues.begin(), sortedValues.end());
    
    size_t n = sortedValues.size();
    if (n % 2 == 0) {
        return (sortedValues[n / 2 - 1] + sortedValues[n / 2]) / 2.0;
    } else {
        return sortedValues[n / 2];
    }
}

// Helper function to calculate standard deviation
double calculateStandardDeviation(const std::vector<double>& values) {
    if (values.size() < 1) {
        throw std::invalid_argument("Cannot calculate standard deviation of empty dataset");
    }
    
    double mean = calculateMean(values);
    double sumSquaredDiff = 0.0;
    
    for (const auto& value : values) {
        double diff = value - mean;
        sumSquaredDiff += diff * diff;
    }
    
    // Using population standard deviation formula
    return std::sqrt(sumSquaredDiff / static_cast<double>(values.size()));
}

// Helper function to calculate variance (for reporting purposes)
double calculateVariance(const std::vector<double>& values, double mean) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot calculate variance of empty dataset");
    }
    
    double sumSquaredDiff = 0.0;
    for (const auto& value : values) {
        double diff = value - mean;
        sumSquaredDiff += diff * diff;
    }
    
    return sumSquaredDiff / static_cast<double>(values.size());
}

// Helper function to calculate minimum and maximum values
std::pair<double, double> calculateMinMax(const std::vector<double>& values) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot calculate min/max of empty dataset");
    }
    
    auto it = values.begin();
    double minVal = *it;
    double maxVal = *it;
    
    for (++it; it != values.end(); ++it) {
        if (*it < minVal) {
            minVal = *it;
        }
        if (*it > maxVal) {
            maxVal = *it;
        }
    }
    
    return std::make_pair(minVal, maxVal);
}

// Helper function to calculate percentile rank
double calculatePercentileRank(const double value, const std::vector<double>& sortedValues) {
    if (sortedValues.empty()) {
        throw std::invalid_argument("Cannot calculate percentile of empty dataset");
    }
    
    auto it = std::lower_bound(sortedValues.begin(), sortedValues.end(), value);
    size_t rank = static_cast<size_t>(std::distance(sortedValues.begin(), it));
    double percentage = (static_cast<double>(rank) / static_cast<double>(sortedValues.size())) * 100.0;
    
    return percentage;
}

// StatisticalAnalyzer class implementation
StatisticalAnalyzer::StatisticalAnalyzer() 
    : columnData_() {
}

void StatisticalAnalyzer::addColumn(const std::string& columnName, const std::vector<double>& values) {
    ColumnStats stats;
    stats.columnName = columnName;
    
    if (!values.empty()) {
        double meanVal = calculateMean(values);
        stats.mean = meanVal;
        
        double medianVal = calculateMedian(values);
        stats.median = medianVal;
        
        double stdDev = calculateStandardDeviation(values);
        stats.standardDeviation = stdDev;
        
        auto minMax = calculateMinMax(values);
        stats.minimum = minMax.first;
        stats.maximum = minMax.second;
        
        // Store sorted values for percentile calculations if needed
        auto sortedValues = values;
        std::sort(sortedValues.begin(), sortedValues.end());
        stats.sortedValues = std::move(sortedValues);
    } else {
        stats.mean = 0.0;
        stats.median = 0.0;
        stats.standardDeviation = 0.0;
        stats.minimum = 0.0;
        stats.maximum = 0.0;
    }
    
    columnStats_.push_back(stats);
}

void StatisticalAnalyzer::setColumnData(const std::string& columnName, const std::vector<double>& values) {
    // Remove existing data for this column if it exists
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end()) {
        columnStats_.erase(it);
    }
    
    addColumn(columnName, values);
}

double StatisticalAnalyzer::getMean(const std::string& columnName) const {
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end()) {
        return it->mean;
    }
    
    throw std::runtime_error("Column '" + columnName + "' not found in analyzer");
}

double StatisticalAnalyzer::getMedian(const std::string& columnName) const {
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end()) {
        return it->median;
    }
    
    throw std::runtime_error("Column '" + columnName + "' not found in analyzer");
}

double StatisticalAnalyzer::getStandardDeviation(const std::string& columnName) const {
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end()) {
        return it->standardDeviation;
    }
    
    throw std::runtime_error("Column '" + columnName + "' not found in analyzer");
}

double StatisticalAnalyzer::getMinimum(const std::string& columnName) const {
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end()) {
        return it->minimum;
    }
    
    throw std::runtime_error("Column '" + columnName + "' not found in analyzer");
}

double StatisticalAnalyzer::getMaximum(const std::string& columnName) const {
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end()) {
        return it->maximum;
    }
    
    throw std::runtime_error("Column '" + columnName + "' not found in analyzer");
}

double StatisticalAnalyzer::getPercentile(const double value, const std::string& columnName) const {
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end() && !it->sortedValues.empty()) {
        return calculatePercentileRank(value, it->sortedValues);
    }
    
    throw std::runtime_error("Column '" + columnName + "' not found or has no data");
}

std::string StatisticalAnalyzer::generateReport(const std::vector<std::string>& columns) const {
    if (columns.empty()) {
        return "No columns specified for report generation.\n";
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4);
    oss << "\n========================================\n";
    oss << "       STATISTICAL ANALYSIS REPORT\n";
    oss << "========================================\n\n";
    
    for (const auto& columnName : columns) {
        // Find the stats for this column
        auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
            [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
        
        if (it != columnStats_.end()) {
            oss << "Column: " << columnName << "\n";
            
            double count = static_cast<double>(it->sortedValues.size());
            double variance = calculateVariance(it->sortedValues, it->mean);
            
            oss << std::left 
                << "  Mean        : " << std::setw(12) << it->mean << "\n"
                << "  Median      : " << std::setw(12) << it->median << "\n"
                << "  Std Dev     : " << std::setw(12) << it->standardDeviation << "\n"
                << "  Variance    : " << std::setw(12) << variance << "\n"
                << "  Min         : " << std::setw(12) << it->minimum << "\n"
                << "  Max         : " << std::setw(12) << it->maximum << "\n";
            
            // Calculate range and coefficient of variation
            double range = it->maximum - it->minimum;
            oss << "  Range       : " << std::setw(12) << range << "\n";
            
            if (it->mean != 0.0) {
                double cv = (range / abs(it->mean)) * 100.0;
                oss << "  CV (%)      : " << std::setw(12) << cv << "\n";
            } else {
                oss << "  CV          : N/A\n";
            }
            
            // Calculate skewness approximation (using third moment)
            double mean = it->mean;
            double variance = calculateVariance(it->sortedValues, mean);
            if (variance > 0.0 && !it->sortedValues.empty()) {
                auto sortedCopy = it->sortedValues;
                std::sort(sortedCopy.begin(), sortedCopy.end());
                
                // Calculate third moment for skewness
                double sumThirdMoment = 0.0;
                for (const auto& val : sortedCopy) {
                    double diff = val - mean;
                    sumThirdMoment += pow(diff, 3);
                }
                
                double skewness = sumThirdMoment / (pow(variance, 1.5) * static_cast<double>(sortedCopy.size()));
                oss << "  Skewness    : " << std::setw(12) << skewness << "\n";
            } else {
                oss << "  Skewness    : N/A\n";
            }
            
            oss << "\n";
        }
    }
    
    // Summary statistics for all columns combined (if requested)
    if (!columnStats_.empty()) {
        double overallMean = calculateMean(
            std::vector<double>(columnStats_.begin(), columnStats_.end(), 
                [](const ColumnStats& stats) { return stats.mean; }));
        
        oss << "\n========================================\n";
        oss << "           SUMMARY STATISTICS\n";
        oss << "========================================\n\n";
        oss << std::left
            << "  Overall Mean of Means    : " << overallMean << "\n"
            << "  Number of Columns       : " << columnStats_.size() << "\n"
            << "  Total Records Analyzed  : ";
        
        size_t totalRecords = 0;
        for (const auto& stats : columnStats_) {
            if (!stats.sortedValues.empty()) {
                totalRecords += stats.sortedValues.size();
            }
        }
        oss << totalRecords << "\n";
    }
    
    oss << "\n========================================\n\n";
    
    return oss.str();
}

std::vector<double> StatisticalAnalyzer::getSortedValues(const std::string& columnName) const {
    auto it = std::find_if(columnStats_.begin(), columnStats_.end(), 
        [&columnName](const ColumnStats& stats) { return stats.columnName == columnName; });
    
    if (it != columnStats_.end()) {
        return it->sortedValues;
    }
    
    throw std::runtime_error("Column '" + columnName + "' not found in analyzer");
}

size_t StatisticalAnalyzer::getColumnCount() const {
    return columnStats_.size();
}

std::vector<std::string> StatisticalAnalyzer::getColumnNameList() const {
    std::vector<std::string> names;
    for (const auto& stats : columnStats_) {
        names.push_back(stats.columnName);
    }
    return names;
}

// Convenience function to analyze a single vector of values
double quickMean(const std::vector<double>& values) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot calculate mean of empty dataset");
    }
    
    double sum = 0.0;
    for (const auto& value : values) {
        sum += value;
    }
    return sum / static_cast<double>(values.size());
}

double quickMedian(const std::vector<double>& values) {
    if (values.empty()) {
        throw std::invalid_argument("Cannot calculate median of empty dataset");
    }
    
    auto sortedValues = values;
    std::sort(sortedValues.begin(), sortedValues.end());
    
    size_t n = sortedValues.size();
    if (n % 2 == 0) {
        return (sortedValues[n / 2 - 1] + sortedValues[n / 2]) / 2.0;
    } else {
        return sortedValues[n / 2];
    }
}

double quickStandardDeviation(const std::vector<double>& values, double mean) {
    if (values.size() < 1) {
        throw std::invalid_argument("Cannot calculate standard deviation of empty dataset");
    }
    
    double sumSquaredDiff = 0.0;
    for (const auto& value : values) {
        double diff = value - mean;
        sumSquaredDiff += diff * diff;
    }
    
    return std::sqrt(sumSquaredDiff / static_cast<double>(values.size()));
}

// Export functions to global namespace if needed
double exportCalculateMean(const std::vector<double>& values) {
    return calculateMean(values);
}

double exportCalculateMedian(const std::vector<double>& values) {
    return calculateMedian(values);
}

double exportCalculateStandardDeviation(const std::vector<double>& values) {
    double mean = calculateMean(values);
    return calculateStandardDeviation(values);
}

std::pair<double, double> exportGetMinMax(const std::vector<double>& values) {
    return calculateMinMax(values);
}

double exportCalculateVariance(const std::vector<double>& values, double mean) {
    return calculateVariance(values, mean);
}

double exportCalculatePercentileRank(double value, const std::vector<double>& sortedValues) {
    return calculatePercentileRank(value, sortedValues);
}

} // namespace analyzer