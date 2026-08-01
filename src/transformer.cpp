#include "transformer.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <chrono>
#include <functional>

namespace csv {

// ============================================================================
// Column Renamer Implementation
// ============================================================================

std::vector<std::string> Transformer::renameColumns(
    const std::vector<std::string>& originalNames,
    const std::unordered_map<size_t, std::string>& nameMap) 
{
    if (originalNames.empty()) {
        return {};
    }
    
    std::vector<std::string> renamed = originalNames;
    
    for (const auto& [index, newName] : nameMap) {
        if (index < renamed.size() && !newName.empty()) {
            // Validate new column name
            validateColumnName(newName);
            
            size_t pos = 0;
            while ((pos = newName.find_first_of(" \t\n\r")) != std::string::npos) {
                newName[pos] = '_';
            }
            
            renamed[index] = newName;
        }
    }
    
    return renamed;
}

std::vector<std::string> Transformer::renameColumns(
    const std::vector<std::string>& originalNames,
    const std::unordered_map<size_t, size_t>& indexMap) 
{
    if (originalNames.empty()) {
        return {};
    }
    
    std::vector<std::string> renamed = originalNames;
    
    for (const auto& [index, newIndex] : indexMap) {
        if (index < renamed.size() && newIndex < renamed.size()) {
            // Swap columns in the vector representation
            std::swap(renamed[index], renamed[newIndex]);
            
            // Update internal column order tracking
            if (!columnOrder.empty()) {
                auto it = std::find(columnOrder.begin(), columnOrder.end(), index);
                if (it != columnOrder.end()) {
                    *it = newIndex;
                }
            }
        }
    }
    
    return renamed;
}

std::vector<std::string> Transformer::renameColumns(
    const std::vector<std::string>& originalNames,
    const std::function<bool(const std::string&, size_t)>& predicate) 
{
    if (originalNames.empty()) {
        return {};
    }
    
    std::vector<std::string> renamed;
    renamed.reserve(originalNames.size());
    
    for (size_t i = 0; i < originalNames.size(); ++i) {
        const auto& name = originalNames[i];
        
        if (!predicate(name, i)) {
            // Keep column but rename it
            std::string newName = "col_" + std::to_string(i);
            
            size_t pos = 0;
            while ((pos = newName.find_first_of(" \t\n\r")) != std::string::npos) {
                newName[pos] = '_';
            }
            
            renamed.push_back(newName);
        } else {
            // Remove column (keep original name for reference)
            renamed.push_back(name + "_removed");
        }
    }
    
    return renamed;
}

// ============================================================================
// Column Filter Implementation
// ============================================================================

std::vector<size_t> Transformer::filterColumns(
    const std::vector<std::string>& columnNames,
    const std::unordered_set<size_t>& keepIndices) 
{
    if (columnNames.empty()) {
        return {};
    }
    
    std::vector<size_t> result;
    result.reserve(columnNames.size());
    
    for (size_t i = 0; i < columnNames.size(); ++i) {
        if (keepIndices.find(i) != keepIndices.end() || 
            keepIndices.empty()) {
            result.push_back(i);
        }
    }
    
    return result;
}

std::vector<size_t> Transformer::filterColumns(
    const std::vector<std::string>& columnNames,
    const std::function<bool(const std::string&)>& predicate) 
{
    if (columnNames.empty()) {
        return {};
    }
    
    std::vector<size_t> result;
    result.reserve(columnNames.size());
    
    for (size_t i = 0; i < columnNames.size(); ++i) {
        const auto& name = columnNames[i];
        
        if (!predicate(name)) {
            // Keep this column index
            result.push_back(i);
        } else {
            // Remove this column - mark for removal
            removedColumns.insert(i);
        }
    }
    
    return result;
}

std::vector<size_t> Transformer::filterColumns(
    const std::vector<std::string>& columnNames,
    const std::unordered_set<std::string>& keepNames) 
{
    if (columnNames.empty()) {
        return {};
    }
    
    std::vector<size_t> result;
    result.reserve(columnNames.size());
    
    for (size_t i = 0; i < columnNames.size(); ++i) {
        const auto& name = columnNames[i];
        
        if (keepNames.find(name) != keepNames.end() || 
            keepNames.empty()) {
            result.push_back(i);
        } else {
            removedColumns.insert(i);
        }
    }
    
    return result;
}

// ============================================================================
// Row Filter Implementation
// ============================================================================

std::vector<size_t> Transformer::filterRows(
    const std::vector<Record>& records,
    size_t minCount) 
{
    if (records.empty()) {
        return {};
    }
    
    auto it = std::stable_partition(records.begin(), records.end(),
                                   [minCount](const Record& r) {
                                       return !r.isRemoved();
                                   });
    
    // Count removed rows
    size_t count = 0;
    for (auto i = it - records.begin(); i < records.size(); ++i) {
        if (!records[i].isRemoved()) {
            ++count;
        } else {
            break;
        }
    }
    
    return std::vector<size_t>(it, records.end());
}

std::vector<size_t> Transformer::filterRows(
    const std::vector<Record>& records,
    const std::function<bool(const Record&)>& predicate) 
{
    if (records.empty()) {
        return {};
    }
    
    auto it = std::stable_partition(records.begin(), records.end(),
                                   [predicate](const Record& r) {
                                       return !predicate(r);
                                   });
    
    // Count removed rows for statistics
    size_t count = 0;
    for (auto i = it - records.begin(); i < records.size(); ++i) {
        if (!records[i].isRemoved()) {
            ++count;
        } else {
            break;
        }
    }
    
    return std::vector<size_t>(it, records.end());
}

std::vector<size_t> Transformer::filterRows(
    const std::vector<Record>& records,
    size_t startRow, 
    size_t endRow) 
{
    if (records.empty() || startRow >= records.size()) {
        return {};
    }
    
    auto it = records.begin();
    std::advance(it, static_cast<long>(startRow));
    
    // Calculate actual end position to avoid overflow
    size_t actualEnd = std::min(endRow, records.size());
    
    return std::vector<size_t>(it + startRow, it + actualEnd);
}

// ============================================================================
// Aggregation Implementation
// ============================================================================

AggregationResult Transformer::aggregate(
    const std::vector<Record>& records,
    size_t groupColumnIndex,
    const std::string& valueColumnName) 
{
    if (records.empty() || groupColumnIndex >= records[0].fields.size()) {
        return {};
    }
    
    // Group by the specified column index
    std::unordered_map<std::string, AggregationGroup> groups;
    
    for (const auto& record : records) {
        const auto& groupName = record.fields[groupColumnIndex];
        
        if (!groups.contains(groupName)) {
            groups[groupName] = {};
        }
        
        // Accumulate values in the group
        AggregationGroup& group = groups[groupName];
        
        for (size_t i = 0; i < valueColumnName.size(); ++i) {
            if (valueColumnIndices.find(i) == valueColumnIndices.end()) {
                continue;
            }
            
            const auto& fieldValue = record.fields[i];
            group.values.push_back(fieldValue);
        }
    }
    
    // Calculate aggregations for each group
    AggregationResult result;
    result.groups.reserve(groups.size());
    
    for (const auto& [groupName, groupData] : groups) {
        std::vector<double> numericValues;
        
        // Convert string values to doubles where possible
        for (const auto& value : groupData.values) {
            try {
                double num = std::stod(value);
                numericValues.push_back(num);
            } catch (...) {
                // Skip non-numeric values
            }
        }
        
        AggregationGroupResult aggResult;
        aggResult.groupName = groupName;
        aggResult.count = groupData.values.size();
        aggResult.sum = std::accumulate(numericValues.begin(), 
                                        numericValues.end(), 0.0);
        aggResult.mean = numericValues.empty() ? 0.0 : 
                         aggResult.sum / numericValues.size();
        
        if (!numericValues.empty()) {
            double minVal = *std::min_element(numericValues.begin(), 
                                              numericValues.end());
            double maxVal = *std::max_element(numericValues.begin(), 
                                              numericValues.end());
            
            aggResult.minValue = minVal;
            aggResult.maxValue = maxVal;
        } else {
            aggResult.minValue = 0.0;
            aggResult.maxValue = 0.0;
        }
        
        result.groups.push_back(aggResult);
    }
    
    return result;
}

AggregationResult Transformer::aggregateAllColumns(
    const std::vector<Record>& records,
    size_t groupColumnIndex) 
{
    if (records.empty() || groupColumnIndex >= records[0].fields.size()) {
        return {};
    }
    
    // Group by the specified column index
    std::unordered_map<std::string, AggregationGroup> groups;
    
    for (const auto& record : records) {
        const auto& groupName = record.fields[groupColumnIndex];
        
        if (!groups.contains(groupName)) {
            groups[groupName] = {};
        }
        
        // Accumulate all values in the group
        AggregationGroup& group = groups[groupName];
        
        for (size_t i = 0; i < record.fields.size(); ++i) {
            const auto& fieldValue = record.fields[i];
            
            try {
                double num = std::stod(fieldValue);
                group.values.push_back(num);
            } catch (...) {
                // Skip non-numeric values for numeric aggregation
            }
        }
    }
    
    // Calculate aggregations for each group
    AggregationResult result;
    result.groups.reserve(groups.size());
    
    for (const auto& [groupName, groupData] : groups) {
        std::vector<double> numericValues = groupData.values;
        
        AggregationGroupResult aggResult;
        aggResult.groupName = groupName;
        aggResult.count = numericValues.empty() ? 0 : 
                         static_cast<size_t>(std::distance(
                             numericValues.begin(), numericValues.end()));
        aggResult.sum = std::accumulate(numericValues.begin(), 
                                        numericValues.end(), 0.0);
        
        if (!numericValues.empty()) {
            double meanVal = aggResult.sum / numericValues.size();
            
            // Calculate standard deviation
            double variance = 0.0;
            for (double val : numericValues) {
                double diff = val - meanVal;
                variance += diff * diff;
            }
            variance /= numericValues.size() > 1 ? 
                         static_cast<double>(numericValues.size()) - 1 : 1.0;
            
            aggResult.meanValue = meanVal;
            aggResult.stdDev = std::sqrt(variance);
        } else {
            aggResult.meanValue = 0.0;
            aggResult.stdDev = 0.0;
        }
        
        result.groups.push_back(aggResult);
    }
    
    return result;
}

// ============================================================================
// Data Transformation Implementation
// ============================================================================

std::vector<Record> Transformer::transformValues(
    const std::vector<Record>& records,
    const std::unordered_map<size_t, TransformOperation>& operations) 
{
    if (records.empty()) {
        return {};
    }
    
    std::vector<Record> transformed = records;
    
    for (auto& record : transformed) {
        for (const auto& [index, operation] : operations) {
            if (index >= record.fields.size()) {
                continue;
            }
            
            const auto& originalValue = record.fields[index];
            std::string newValue;
            
            switch (operation.type) {
                case TransformOperationType::UPPERCASE:
                    newValue = toUpperCase(originalValue);
                    break;
                    
                case TransformOperationType::LOWERCASE:
                    newValue = toLowerCase(originalValue);
                    break;
                    
                case TransformOperationType::TRIM:
                    newValue = trimSpaces(originalValue);
                    break;
                    
                case TransformOperationType::PARSE_NUMBER: {
                    double numVal = 0.0;
                    try {
                        numVal = std::stod(originalValue);
                        // Format with fixed precision for consistency
                        std::ostringstream oss;
                        oss << std::fixed << std::setprecision(6) << numVal;
                        newValue = oss.str();
                    } catch (...) {
                        // Keep original value if parsing fails
                        break;
                    }
                    break;
                }
                
                case TransformOperationType::PARSE_DATE: {
                    try {
                        auto timePoint = std::stoll(originalValue);
                        newValue = formatTimestamp(timePoint);
                    } catch (...) {
                        // Keep original value if parsing fails
                        break;
                    }
                    break;
                }
                
                case TransformOperationType::NORMALIZE:
                    newValue = normalizeString(originalValue);
                    break;
                    
                default:
                    continue;
            }
            
            record.fields[index] = newValue;
        }
    }
    
    return transformed;
}

std::vector<Record> Transformer::normalizeRecords(
    const std::vector<Record>& records,
    double minScale) 
{
    if (records.empty()) {
        return {};
    }
    
    // Find minimum value across all numeric fields for scaling
    double globalMin = DBL_MAX;
    
    for (const auto& record : records) {
        for (size_t i = 0; i < record.fields.size(); ++i) {
            try {
                double val = std::stod(record.fields[i]);
                if (val < globalMin) {
                    globalMin = val;
                }
            } catch (...) {
                // Skip non-numeric fields
            }
        }
    }
    
    // Scale records to have minimum value of minScale
    std::vector<Record> normalized = records;
    
    if (globalMin != DBL_MAX && globalMin >= 0) {
        double scaleFactor = minScale / globalMin + 1.0;
        
        for (auto& record : normalized) {
            for (size_t i = 0; i < record.fields.size(); ++i) {
                try {
                    double val = std::stod(record.fields[i]);
                    if (val >= 0) {
                        double scaledVal = (val - globalMin) * scaleFactor + minScale;
                        
                        // Format with appropriate precision
                        std::ostringstream oss;
                        oss << std::fixed << std::setprecision(6) << scaledVal;
                        record.fields