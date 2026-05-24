#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

struct LcpItem {
    string value;
    size_t lcpWithPrevious = 0;
};

int compareFrom(const string& lhs, const string& rhs, size_t start, size_t* lcpOut) {
    size_t index = start;
    const size_t limit = min(lhs.size(), rhs.size());

    while (index < limit) {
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

vector<LcpItem> mergeRuns(const vector<LcpItem>& leftRun, const vector<LcpItem>& rightRun) {
    vector<LcpItem> result;
    result.reserve(leftRun.size() + rightRun.size());

    size_t leftIndex = 0;
    size_t rightIndex = 0;
    size_t leftLcpWithPrevious = 0;
    size_t rightLcpWithPrevious = 0;

    while (leftIndex < leftRun.size() && rightIndex < rightRun.size()) {
        int comparison = 0;
        size_t lcpBetweenCandidates = 0;

        if (!result.empty() && leftLcpWithPrevious < rightLcpWithPrevious) {
            comparison = 1;
            lcpBetweenCandidates = leftLcpWithPrevious;
        } else if (!result.empty() && leftLcpWithPrevious > rightLcpWithPrevious) {
            comparison = -1;
            lcpBetweenCandidates = rightLcpWithPrevious;
        } else {
            comparison = compareFrom(
                leftRun[leftIndex].value,
                rightRun[rightIndex].value,
                result.empty() ? 0 : leftLcpWithPrevious,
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

vector<LcpItem> mergeSort(const vector<LcpItem>& values, int left, int right) {
    if (left == right) {
        return {values[left]};
    }

    const int middle = left + (right - left) / 2;
    vector<LcpItem> leftRun = mergeSort(values, left, middle);
    vector<LcpItem> rightRun = mergeSort(values, middle + 1, right);
    return mergeRuns(leftRun, rightRun);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) {
        return 0;
    }

    vector<LcpItem> values;
    values.reserve(n);
    for (int i = 0; i < n; ++i) {
        string value;
        cin >> value;
        values.push_back({value, 0});
    }

    if (!values.empty()) {
        values = mergeSort(values, 0, static_cast<int>(values.size()) - 1);
    }

    for (const LcpItem& item : values) {
        cout << item.value << '\n';
    }

    return 0;
}
