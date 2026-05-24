#include "StringGenerator.hpp"
#include "StringSortTester.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Options {
    int repeats = 7;
    int maxSize = StringGenerator::kDefaultMaxArraySize;
    std::string outputPath = "data/results.csv";
    bool selfTest = false;
    bool includeCommonPrefix = true;
};

void printUsage(const char* program) {
    std::cout
        << "Usage: " << program << " [--repeats N] [--max-size N] [--out PATH]\n"
        << "       " << program << " --self-test\n";
}

Options parseOptions(int argc, char** argv) {
    Options options;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        }
        if (argument == "--self-test") {
            options.selfTest = true;
        } else if (argument == "--without-prefix") {
            options.includeCommonPrefix = false;
        } else if (argument == "--repeats") {
            if (++i >= argc) {
                throw std::invalid_argument("--repeats requires a value");
            }
            options.repeats = std::stoi(argv[i]);
        } else if (argument == "--max-size") {
            if (++i >= argc) {
                throw std::invalid_argument("--max-size requires a value");
            }
            options.maxSize = std::stoi(argv[i]);
        } else if (argument == "--out") {
            if (++i >= argc) {
                throw std::invalid_argument("--out requires a value");
            }
            options.outputPath = argv[i];
        } else {
            throw std::invalid_argument("unknown option: " + argument);
        }
    }

    if (options.repeats <= 0) {
        throw std::invalid_argument("repeats must be positive");
    }
    if (options.maxSize < 100 || options.maxSize % 100 != 0) {
        throw std::invalid_argument("max size must be a positive multiple of 100 and at least 100");
    }

    return options;
}

bool runSelfTest() {
    StringSortTester tester;
    StringGenerator generator(42);

    std::vector<std::vector<std::string>> cases = {
        {},
        {"abc"},
        {"abc", "ab", "abcd", "abc", "a", "b", "!x", "0"},
        generator.randomArray(300),
        generator.reversedSortedArray(300),
        generator.nearlySortedArray(300),
        generator.commonPrefixArray(300, 50),
    };

    for (const auto& testCase : cases) {
        std::vector<std::string> expected = testCase;
        std::sort(expected.begin(), expected.end());

        for (StringSortTester::Algorithm algorithm : StringSortTester::algorithms()) {
            std::vector<std::string> actual = testCase;
            StringSortTester::Metrics metrics;
            tester.sort(actual, algorithm, metrics);
            if (actual != expected) {
                std::cerr << "Self-test failed for "
                          << StringSortTester::algorithmName(algorithm) << '\n';
                return false;
            }
        }
    }

    std::cout << "Self-test passed for all algorithms.\n";
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);

        if (options.selfTest) {
            return runSelfTest() ? 0 : 1;
        }

        StringGenerator generator;
        StringSortTester tester;

        std::vector<std::size_t> sizes;
        for (int size = 100; size <= options.maxSize; size += 100) {
            sizes.push_back(static_cast<std::size_t>(size));
        }

        std::cout << "Preparing data sets up to n=" << options.maxSize << "...\n";
        const auto dataSets = generator.makeMaxDataSets(
            static_cast<std::size_t>(options.maxSize),
            options.includeCommonPrefix);

        std::cout << "Running benchmarks, repeats=" << options.repeats << "...\n";
        const auto results = tester.runBenchmarks(dataSets, sizes, options.repeats);
        StringSortTester::writeCsv(options.outputPath, results);

        std::cout << "Wrote " << results.size() << " rows to " << options.outputPath << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
