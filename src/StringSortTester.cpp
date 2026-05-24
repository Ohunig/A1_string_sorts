#include "StringSortTester.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace {

std::array<int, 256> makeAsciiRank() {
    std::array<int, 256> rank{};
    rank.fill(-1);

    std::string alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789"
        "!@#%:;^&*()-";
    std::sort(alphabet.begin(), alphabet.end());

    alphabet.erase(std::unique(alphabet.begin(), alphabet.end()), alphabet.end());
    for (std::size_t i = 0; i < alphabet.size(); ++i) {
        rank[static_cast<unsigned char>(alphabet[i])] = static_cast<int>(i) + 1;
    }

    return rank;
}

const std::array<int, 256>& asciiRank() {
    static const std::array<int, 256> rank = makeAsciiRank();
    return rank;
}

std::uint64_t roundedAverage(const std::vector<std::uint64_t>& values) {
    if (values.empty()) {
        return 0;
    }
    long double sum = 0.0;
    for (std::uint64_t value : values) {
        sum += static_cast<long double>(value);
    }
    return static_cast<std::uint64_t>(std::llround(sum / static_cast<long double>(values.size())));
}

}  // namespace

std::vector<StringSortTester::Algorithm> StringSortTester::algorithms() {
    return {
        Algorithm::StandardQuickSort,
        Algorithm::StandardMergeSort,
        Algorithm::TernaryStringQuickSort,
        Algorithm::LcpStringMergeSort,
        Algorithm::MsdRadixSort,
        Algorithm::MsdRadixSortWithQuickSwitch,
    };
}

std::string StringSortTester::algorithmName(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::StandardQuickSort:
            return "standard_quicksort";
        case Algorithm::StandardMergeSort:
            return "standard_mergesort";
        case Algorithm::TernaryStringQuickSort:
            return "ternary_string_quicksort";
        case Algorithm::LcpStringMergeSort:
            return "lcp_string_mergesort";
        case Algorithm::MsdRadixSort:
            return "msd_radix_sort";
        case Algorithm::MsdRadixSortWithQuickSwitch:
            return "msd_radix_sort_with_quicksort";
    }
    return "unknown";
}

bool StringSortTester::isSorted(const std::vector<std::string>& values) {
    return std::is_sorted(values.begin(), values.end());
}

void StringSortTester::sort(
    std::vector<std::string>& values,
    Algorithm algorithm,
    Metrics& metrics) const {
    if (values.empty()) {
        return;
    }

    switch (algorithm) {
        case Algorithm::StandardQuickSort:
            standardQuickSort(values, 0, static_cast<int>(values.size()) - 1, metrics);
            break;
        case Algorithm::StandardMergeSort: {
            std::vector<std::string> buffer(values.size());
            standardMergeSort(values, buffer, 0, static_cast<int>(values.size()) - 1, metrics);
            break;
        }
        case Algorithm::TernaryStringQuickSort:
            ternaryStringQuickSort(values, 0, static_cast<int>(values.size()) - 1, 0, metrics);
            break;
        case Algorithm::LcpStringMergeSort: {
            std::vector<LcpItem> items;
            items.reserve(values.size());
            for (const std::string& value : values) {
                items.push_back({value, 0});
            }

            std::vector<LcpItem> sorted =
                lcpMergeSortRecursive(items, 0, static_cast<int>(items.size()) - 1, metrics);

            for (std::size_t i = 0; i < values.size(); ++i) {
                values[i] = std::move(sorted[i].value);
            }
            break;
        }
        case Algorithm::MsdRadixSort: {
            std::vector<std::string> buffer(values.size());
            msdRadixSort(values, buffer, 0, static_cast<int>(values.size()) - 1, 0, false, metrics);
            break;
        }
        case Algorithm::MsdRadixSortWithQuickSwitch: {
            std::vector<std::string> buffer(values.size());
            msdRadixSort(values, buffer, 0, static_cast<int>(values.size()) - 1, 0, true, metrics);
            break;
        }
    }
}

std::vector<StringSortTester::BenchResult> StringSortTester::runBenchmarks(
    const std::map<std::string, std::vector<std::string>>& maxDataSets,
    const std::vector<std::size_t>& sizes,
    int repeats) const {
    if (repeats <= 0) {
        throw std::invalid_argument("repeats must be positive");
    }

    std::vector<BenchResult> results;

    for (const auto& [datasetName, maxValues] : maxDataSets) {
        for (std::size_t size : sizes) {
            if (size > maxValues.size()) {
                throw std::invalid_argument("requested size is larger than prepared data set");
            }

            std::vector<std::string> sample(maxValues.begin(), maxValues.begin() + static_cast<long>(size));

            for (Algorithm algorithm : algorithms()) {
                std::vector<double> timings;
                std::vector<std::uint64_t> comparisons;
                std::vector<std::uint64_t> inspections;
                timings.reserve(static_cast<std::size_t>(repeats));
                comparisons.reserve(static_cast<std::size_t>(repeats));
                inspections.reserve(static_cast<std::size_t>(repeats));

                bool sorted = true;
                for (int repeat = 0; repeat < repeats; ++repeat) {
                    std::vector<std::string> values = sample;
                    Metrics metrics;

                    const auto start = std::chrono::steady_clock::now();
                    sort(values, algorithm, metrics);
                    const auto finish = std::chrono::steady_clock::now();

                    const std::chrono::duration<double, std::milli> elapsed = finish - start;
                    timings.push_back(elapsed.count());
                    comparisons.push_back(metrics.charComparisons);
                    inspections.push_back(metrics.charInspections);
                    sorted = sorted && isSorted(values);
                }

                const double totalTime = std::accumulate(timings.begin(), timings.end(), 0.0);
                const auto [minIt, maxIt] = std::minmax_element(timings.begin(), timings.end());

                results.push_back({
                    datasetName,
                    size,
                    algorithmName(algorithm),
                    repeats,
                    totalTime / static_cast<double>(timings.size()),
                    *minIt,
                    *maxIt,
                    roundedAverage(comparisons),
                    roundedAverage(inspections),
                    sorted,
                });
            }
        }
    }

    return results;
}

void StringSortTester::writeCsv(const std::string& path, const std::vector<BenchResult>& results) {
    const std::filesystem::path outputPath(path);
    if (outputPath.has_parent_path()) {
        std::filesystem::create_directories(outputPath.parent_path());
    }

    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("failed to open CSV file: " + path);
    }

    output << "dataset,n,algorithm,repeats,time_ms_avg,time_ms_min,time_ms_max,"
           << "char_comparisons_avg,char_inspections_avg,sorted\n";
    output << std::fixed << std::setprecision(6);

    for (const BenchResult& result : results) {
        output << result.dataset << ','
               << result.size << ','
               << result.algorithm << ','
               << result.repeats << ','
               << result.avgMilliseconds << ','
               << result.minMilliseconds << ','
               << result.maxMilliseconds << ','
               << result.avgCharComparisons << ','
               << result.avgCharInspections << ','
               << (result.sorted ? "true" : "false") << '\n';
    }
}

int StringSortTester::compareStrings(
    const std::string& lhs,
    const std::string& rhs,
    Metrics& metrics) {
    const std::size_t limit = std::min(lhs.size(), rhs.size());

    for (std::size_t i = 0; i < limit; ++i) {
        ++metrics.charComparisons;
        metrics.charInspections += 2;

        const unsigned char left = static_cast<unsigned char>(lhs[i]);
        const unsigned char right = static_cast<unsigned char>(rhs[i]);
        if (left < right) {
            return -1;
        }
        if (left > right) {
            return 1;
        }
    }

    if (lhs.size() < rhs.size()) {
        return -1;
    }
    if (lhs.size() > rhs.size()) {
        return 1;
    }
    return 0;
}

int StringSortTester::compareStringsFrom(
    const std::string& lhs,
    const std::string& rhs,
    std::size_t start,
    Metrics& metrics,
    std::size_t* lcpOut) {
    std::size_t index = start;
    const std::size_t limit = std::min(lhs.size(), rhs.size());

    while (index < limit) {
        ++metrics.charComparisons;
        metrics.charInspections += 2;

        const unsigned char left = static_cast<unsigned char>(lhs[index]);
        const unsigned char right = static_cast<unsigned char>(rhs[index]);
        if (left < right) {
            if (lcpOut != nullptr) {
                *lcpOut = index;
            }
            return -1;
        }
        if (left > right) {
            if (lcpOut != nullptr) {
                *lcpOut = index;
            }
            return 1;
        }
        ++index;
    }

    if (lcpOut != nullptr) {
        *lcpOut = index;
    }

    if (lhs.size() < rhs.size()) {
        return -1;
    }
    if (lhs.size() > rhs.size()) {
        return 1;
    }
    return 0;
}

std::size_t StringSortTester::lcpFrom(
    const std::string& lhs,
    const std::string& rhs,
    std::size_t start,
    Metrics& metrics) {
    std::size_t lcp = start;
    const std::size_t limit = std::min(lhs.size(), rhs.size());

    while (lcp < limit) {
        ++metrics.charComparisons;
        metrics.charInspections += 2;

        if (lhs[lcp] != rhs[lcp]) {
            return lcp;
        }
        ++lcp;
    }

    return lcp;
}

int StringSortTester::charAt(const std::string& value, std::size_t depth, Metrics& metrics) {
    if (depth >= value.size()) {
        return -1;
    }

    ++metrics.charInspections;
    return static_cast<unsigned char>(value[depth]);
}

int StringSortTester::compareChars(int lhs, int rhs, Metrics& metrics) {
    ++metrics.charComparisons;

    if (lhs < rhs) {
        return -1;
    }
    if (lhs > rhs) {
        return 1;
    }
    return 0;
}

void StringSortTester::standardQuickSort(
    std::vector<std::string>& values,
    int left,
    int right,
    Metrics& metrics) {
    int i = left;
    int j = right;
    const std::string pivot = values[left + (right - left) / 2];

    while (i <= j) {
        while (i <= right && compareStrings(values[static_cast<std::size_t>(i)], pivot, metrics) < 0) {
            ++i;
        }
        while (j >= left && compareStrings(values[static_cast<std::size_t>(j)], pivot, metrics) > 0) {
            --j;
        }
        if (i <= j) {
            std::swap(values[static_cast<std::size_t>(i)], values[static_cast<std::size_t>(j)]);
            ++i;
            --j;
        }
    }

    if (left < j) {
        standardQuickSort(values, left, j, metrics);
    }
    if (i < right) {
        standardQuickSort(values, i, right, metrics);
    }
}

void StringSortTester::standardMergeSort(
    std::vector<std::string>& values,
    std::vector<std::string>& buffer,
    int left,
    int right,
    Metrics& metrics) {
    if (left >= right) {
        return;
    }

    const int middle = left + (right - left) / 2;
    standardMergeSort(values, buffer, left, middle, metrics);
    standardMergeSort(values, buffer, middle + 1, right, metrics);
    merge(values, buffer, left, middle, right, metrics);
}

void StringSortTester::merge(
    std::vector<std::string>& values,
    std::vector<std::string>& buffer,
    int left,
    int middle,
    int right,
    Metrics& metrics) {
    for (int index = left; index <= right; ++index) {
        buffer[static_cast<std::size_t>(index)] = values[static_cast<std::size_t>(index)];
    }

    int leftIndex = left;
    int rightIndex = middle + 1;
    int target = left;

    while (leftIndex <= middle && rightIndex <= right) {
        if (compareStrings(
                buffer[static_cast<std::size_t>(leftIndex)],
                buffer[static_cast<std::size_t>(rightIndex)],
                metrics) <= 0) {
            values[static_cast<std::size_t>(target)] = buffer[static_cast<std::size_t>(leftIndex)];
            ++leftIndex;
        } else {
            values[static_cast<std::size_t>(target)] = buffer[static_cast<std::size_t>(rightIndex)];
            ++rightIndex;
        }
        ++target;
    }

    while (leftIndex <= middle) {
        values[static_cast<std::size_t>(target)] = buffer[static_cast<std::size_t>(leftIndex)];
        ++leftIndex;
        ++target;
    }

    while (rightIndex <= right) {
        values[static_cast<std::size_t>(target)] = buffer[static_cast<std::size_t>(rightIndex)];
        ++rightIndex;
        ++target;
    }
}

void StringSortTester::ternaryStringQuickSort(
    std::vector<std::string>& values,
    int left,
    int right,
    std::size_t depth,
    Metrics& metrics) {
    if (left >= right) {
        return;
    }

    const int pivot = charAt(values[static_cast<std::size_t>(left + (right - left) / 2)], depth, metrics);
    int less = left;
    int greater = right;
    int index = left;

    while (index <= greater) {
        const int current = charAt(values[static_cast<std::size_t>(index)], depth, metrics);
        const int relation = compareChars(current, pivot, metrics);

        if (relation < 0) {
            std::swap(values[static_cast<std::size_t>(less)], values[static_cast<std::size_t>(index)]);
            ++less;
            ++index;
        } else if (relation > 0) {
            std::swap(values[static_cast<std::size_t>(index)], values[static_cast<std::size_t>(greater)]);
            --greater;
        } else {
            ++index;
        }
    }

    ternaryStringQuickSort(values, left, less - 1, depth, metrics);
    if (pivot >= 0) {
        ternaryStringQuickSort(values, less, greater, depth + 1, metrics);
    }
    ternaryStringQuickSort(values, greater + 1, right, depth, metrics);
}

std::vector<StringSortTester::LcpItem> StringSortTester::lcpMergeSortRecursive(
    const std::vector<LcpItem>& values,
    int left,
    int right,
    Metrics& metrics) {
    if (left == right) {
        return {values[static_cast<std::size_t>(left)]};
    }

    const int middle = left + (right - left) / 2;
    std::vector<LcpItem> leftRun = lcpMergeSortRecursive(values, left, middle, metrics);
    std::vector<LcpItem> rightRun = lcpMergeSortRecursive(values, middle + 1, right, metrics);
    return mergeLcpRuns(leftRun, rightRun, metrics);
}

std::vector<StringSortTester::LcpItem> StringSortTester::mergeLcpRuns(
    const std::vector<LcpItem>& leftRun,
    const std::vector<LcpItem>& rightRun,
    Metrics& metrics) {
    std::vector<LcpItem> result;
    result.reserve(leftRun.size() + rightRun.size());

    std::size_t leftIndex = 0;
    std::size_t rightIndex = 0;
    std::size_t leftLcpWithPrevious = 0;
    std::size_t rightLcpWithPrevious = 0;

    while (leftIndex < leftRun.size() && rightIndex < rightRun.size()) {
        int comparison = 0;
        std::size_t lcpBetweenCandidates = 0;

        if (!result.empty() && leftLcpWithPrevious < rightLcpWithPrevious) {
            comparison = 1;
            lcpBetweenCandidates = leftLcpWithPrevious;
        } else if (!result.empty() && leftLcpWithPrevious > rightLcpWithPrevious) {
            comparison = -1;
            lcpBetweenCandidates = rightLcpWithPrevious;
        } else {
            comparison = compareStringsFrom(
                leftRun[leftIndex].value,
                rightRun[rightIndex].value,
                result.empty() ? 0 : leftLcpWithPrevious,
                metrics,
                &lcpBetweenCandidates);
        }

        if (comparison <= 0) {
            result.push_back({
                leftRun[leftIndex].value,
                result.empty() ? 0 : leftLcpWithPrevious,
            });
            ++leftIndex;
            leftLcpWithPrevious =
                leftIndex < leftRun.size() ? leftRun[leftIndex].lcpWithPrevious : 0;
            rightLcpWithPrevious = lcpBetweenCandidates;
        } else {
            result.push_back({
                rightRun[rightIndex].value,
                result.empty() ? 0 : rightLcpWithPrevious,
            });
            ++rightIndex;
            rightLcpWithPrevious =
                rightIndex < rightRun.size() ? rightRun[rightIndex].lcpWithPrevious : 0;
            leftLcpWithPrevious = lcpBetweenCandidates;
        }
    }

    while (leftIndex < leftRun.size()) {
        result.push_back({
            leftRun[leftIndex].value,
            result.empty() ? 0 : leftLcpWithPrevious,
        });
        ++leftIndex;
        leftLcpWithPrevious =
            leftIndex < leftRun.size() ? leftRun[leftIndex].lcpWithPrevious : 0;
    }

    while (rightIndex < rightRun.size()) {
        result.push_back({
            rightRun[rightIndex].value,
            result.empty() ? 0 : rightLcpWithPrevious,
        });
        ++rightIndex;
        rightLcpWithPrevious =
            rightIndex < rightRun.size() ? rightRun[rightIndex].lcpWithPrevious : 0;
    }

    return result;
}

void StringSortTester::msdRadixSort(
    std::vector<std::string>& values,
    std::vector<std::string>& buffer,
    int left,
    int right,
    std::size_t depth,
    bool switchToQuickSort,
    Metrics& metrics) {
    if (left >= right) {
        return;
    }

    const int size = right - left + 1;
    if (switchToQuickSort && size < kAlphabetSize) {
        ternaryStringQuickSort(values, left, right, depth, metrics);
        return;
    }

    constexpr int bucketCount = kAlphabetSize + 1;
    std::vector<int> count(bucketCount + 1, 0);
    std::vector<int> keys(static_cast<std::size_t>(size), 0);

    for (int index = left; index <= right; ++index) {
        const int key = rankAt(values[static_cast<std::size_t>(index)], depth, metrics);
        keys[static_cast<std::size_t>(index - left)] = key;
        ++count[static_cast<std::size_t>(key + 1)];
    }

    for (int bucket = 0; bucket < bucketCount; ++bucket) {
        count[static_cast<std::size_t>(bucket + 1)] += count[static_cast<std::size_t>(bucket)];
    }

    const std::vector<int> starts = count;
    std::vector<int> positions = count;
    for (int index = left; index <= right; ++index) {
        const int key = keys[static_cast<std::size_t>(index - left)];
        const int position = positions[static_cast<std::size_t>(key)]++;
        buffer[static_cast<std::size_t>(left + position)] = std::move(values[static_cast<std::size_t>(index)]);
    }

    for (int index = left; index <= right; ++index) {
        values[static_cast<std::size_t>(index)] = std::move(buffer[static_cast<std::size_t>(index)]);
    }

    for (int bucket = 1; bucket < bucketCount; ++bucket) {
        const int bucketLeft = left + starts[static_cast<std::size_t>(bucket)];
        const int bucketRight = left + starts[static_cast<std::size_t>(bucket + 1)] - 1;
        if (bucketLeft < bucketRight) {
            msdRadixSort(values, buffer, bucketLeft, bucketRight, depth + 1, switchToQuickSort, metrics);
        }
    }
}

int StringSortTester::rankAt(const std::string& value, std::size_t depth, Metrics& metrics) {
    if (depth >= value.size()) {
        return 0;
    }

    ++metrics.charInspections;
    const int rank = asciiRank()[static_cast<unsigned char>(value[depth])];
    if (rank < 0) {
        throw std::runtime_error("input contains a character outside the configured alphabet");
    }
    return rank;
}
