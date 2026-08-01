#include <vector>
#include <string>
#include <optional>

namespace csv_analyzer {

// Calculate the arithmetic mean of a collection of numeric values
double calculate_mean(const std::vector<double>& values);

// Calculate the median value from a sorted or unsorted collection
double calculate_median(std::vector<double> values);

// Calculate population standard deviation
double calculate_std_deviation(const std::vector<double>& values);

// Calculate sample variance (n-1 denominator)
double calculate_variance(const std::vector<double>& values);

// Get minimum value from a collection
std::optional<double> get_minimum(const std::vector<double>& values);

// Get maximum value from a collection
std::optional<double> get_maximum(const std::vector<double>& values);

// Count non-empty numeric entries in the dataset
size_t count_valid_entries(const std::vector<std::string>& column_data, 
                           const std::string& delimiter = ",");

// Calculate sum of all valid numeric entries
double calculate_sum(const std::vector<std::string>& column_data,
                     const std::string& delimiter = ",");

// Generate a summary statistics report string for a dataset
std::string generate_statistics_report(
    const std::vector<double>& values, 
    size_t count);

} // namespace csv_analyzer

#endif // SRC_ANALYZER_H_