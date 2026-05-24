#pragma once

#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <vector>

class StringGenerator {
public:
    static constexpr int kMinLength = 10;
    static constexpr int kMaxLength = 200;
    static constexpr int kDefaultMaxArraySize = 3000;

    explicit StringGenerator(std::uint64_t seed = 20260524);

    static const std::string& alphabet();

    std::string randomString();
    std::vector<std::string> randomArray(std::size_t size);
    std::vector<std::string> reversedSortedArray(std::size_t size);
    std::vector<std::string> nearlySortedArray(std::size_t size, std::size_t swapsCount = 0);
    std::vector<std::string> commonPrefixArray(std::size_t size, std::size_t prefixLength = 80);

    std::map<std::string, std::vector<std::string>> makeMaxDataSets(
        std::size_t maxSize = kDefaultMaxArraySize,
        bool includeCommonPrefix = true);

private:
    std::mt19937_64 rng_;
    std::uniform_int_distribution<int> lengthDistribution_;
    std::uniform_int_distribution<int> charDistribution_;
};
