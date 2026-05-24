#include "StringGenerator.hpp"

#include <algorithm>

StringGenerator::StringGenerator(std::uint64_t seed)
    : rng_(seed),
      lengthDistribution_(kMinLength, kMaxLength),
      charDistribution_(0, static_cast<int>(alphabet().size()) - 1) {}

const std::string& StringGenerator::alphabet() {
    static const std::string chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789"
        "!@#%:;^&*()-";
    return chars;
}

std::string StringGenerator::randomString() {
    const int length = lengthDistribution_(rng_);
    std::string value;
    value.reserve(static_cast<std::size_t>(length));

    for (int i = 0; i < length; ++i) {
        value.push_back(alphabet()[static_cast<std::size_t>(charDistribution_(rng_))]);
    }

    return value;
}

std::vector<std::string> StringGenerator::randomArray(std::size_t size) {
    std::vector<std::string> values;
    values.reserve(size);

    for (std::size_t i = 0; i < size; ++i) {
        values.push_back(randomString());
    }

    return values;
}

std::vector<std::string> StringGenerator::reversedSortedArray(std::size_t size) {
    std::vector<std::string> values = randomArray(size);
    std::sort(values.begin(), values.end());
    std::reverse(values.begin(), values.end());
    return values;
}

std::vector<std::string> StringGenerator::nearlySortedArray(std::size_t size, std::size_t swapsCount) {
    std::vector<std::string> values = randomArray(size);
    std::sort(values.begin(), values.end());

    if (values.size() < 2) {
        return values;
    }

    if (swapsCount == 0) {
        swapsCount = std::max<std::size_t>(1, values.size() / 20);
    }

    std::uniform_int_distribution<std::size_t> indexDistribution(0, values.size() - 1);
    for (std::size_t i = 0; i < swapsCount; ++i) {
        const std::size_t first = indexDistribution(rng_);
        const std::size_t second = indexDistribution(rng_);
        if (first != second) {
            std::swap(values[first], values[second]);
        }
    }

    return values;
}

std::vector<std::string> StringGenerator::commonPrefixArray(std::size_t size, std::size_t prefixLength) {
    const std::size_t boundedPrefixLength =
        std::min<std::size_t>(prefixLength, static_cast<std::size_t>(kMaxLength - 1));

    std::string prefix;
    prefix.reserve(boundedPrefixLength);
    for (std::size_t i = 0; i < boundedPrefixLength; ++i) {
        prefix.push_back(alphabet()[static_cast<std::size_t>(charDistribution_(rng_))]);
    }

    std::uniform_int_distribution<int> suffixLengthDistribution(
        std::max<int>(1, kMinLength - static_cast<int>(boundedPrefixLength)),
        kMaxLength - static_cast<int>(boundedPrefixLength));

    std::vector<std::string> values;
    values.reserve(size);

    for (std::size_t i = 0; i < size; ++i) {
        const int suffixLength = suffixLengthDistribution(rng_);
        std::string value = prefix;
        value.reserve(prefix.size() + static_cast<std::size_t>(suffixLength));
        for (int j = 0; j < suffixLength; ++j) {
            value.push_back(alphabet()[static_cast<std::size_t>(charDistribution_(rng_))]);
        }
        values.push_back(std::move(value));
    }

    return values;
}

std::map<std::string, std::vector<std::string>> StringGenerator::makeMaxDataSets(
    std::size_t maxSize,
    bool includeCommonPrefix) {
    std::map<std::string, std::vector<std::string>> dataSets;

    dataSets["random"] = randomArray(maxSize);
    dataSets["reversed"] = reversedSortedArray(maxSize);
    dataSets["nearly_sorted"] = nearlySortedArray(maxSize);

    if (includeCommonPrefix) {
        dataSets["common_prefix"] = commonPrefixArray(maxSize);
    }

    return dataSets;
}
