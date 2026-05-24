#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

class StringSortTester {
public:
    enum class Algorithm {
        StandardQuickSort,
        StandardMergeSort,
        TernaryStringQuickSort,
        LcpStringMergeSort,
        MsdRadixSort,
        MsdRadixSortWithQuickSwitch
    };

    struct Metrics {
        std::uint64_t charComparisons = 0;
        std::uint64_t charInspections = 0;
    };

    struct BenchResult {
        std::string dataset;
        std::size_t size = 0;
        std::string algorithm;
        int repeats = 0;
        double avgMilliseconds = 0.0;
        double minMilliseconds = 0.0;
        double maxMilliseconds = 0.0;
        std::uint64_t avgCharComparisons = 0;
        std::uint64_t avgCharInspections = 0;
        bool sorted = false;
    };

    static std::vector<Algorithm> algorithms();
    static std::string algorithmName(Algorithm algorithm);
    static bool isSorted(const std::vector<std::string>& values);

    void sort(std::vector<std::string>& values, Algorithm algorithm, Metrics& metrics) const;

    std::vector<BenchResult> runBenchmarks(
        const std::map<std::string, std::vector<std::string>>& maxDataSets,
        const std::vector<std::size_t>& sizes,
        int repeats) const;

    static void writeCsv(const std::string& path, const std::vector<BenchResult>& results);

private:
    static constexpr int kAlphabetSize = 74;

    struct LcpItem {
        std::string value;
        std::size_t lcpWithPrevious = 0;
    };

    static int compareStrings(const std::string& lhs, const std::string& rhs, Metrics& metrics);
    static int compareStringsFrom(
        const std::string& lhs,
        const std::string& rhs,
        std::size_t start,
        Metrics& metrics,
        std::size_t* lcpOut);
    static std::size_t lcpFrom(
        const std::string& lhs,
        const std::string& rhs,
        std::size_t start,
        Metrics& metrics);

    static int charAt(const std::string& value, std::size_t depth, Metrics& metrics);
    static int compareChars(int lhs, int rhs, Metrics& metrics);

    static void standardQuickSort(
        std::vector<std::string>& values,
        int left,
        int right,
        Metrics& metrics);
    static void standardMergeSort(
        std::vector<std::string>& values,
        std::vector<std::string>& buffer,
        int left,
        int right,
        Metrics& metrics);
    static void merge(
        std::vector<std::string>& values,
        std::vector<std::string>& buffer,
        int left,
        int middle,
        int right,
        Metrics& metrics);

    static void ternaryStringQuickSort(
        std::vector<std::string>& values,
        int left,
        int right,
        std::size_t depth,
        Metrics& metrics);

    static std::vector<LcpItem> lcpMergeSortRecursive(
        const std::vector<LcpItem>& values,
        int left,
        int right,
        Metrics& metrics);
    static std::vector<LcpItem> mergeLcpRuns(
        const std::vector<LcpItem>& leftRun,
        const std::vector<LcpItem>& rightRun,
        Metrics& metrics);

    static void msdRadixSort(
        std::vector<std::string>& values,
        std::vector<std::string>& buffer,
        int left,
        int right,
        std::size_t depth,
        bool switchToQuickSort,
        Metrics& metrics);
    static int rankAt(const std::string& value, std::size_t depth, Metrics& metrics);
};
