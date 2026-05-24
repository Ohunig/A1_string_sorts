#include <algorithm>
#include <array>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

constexpr int kAlphabetSize = 74;

array<int, 256> makeRank() {
    array<int, 256> rank{};
    rank.fill(-1);

    string alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789"
        "!@#%:;^&*()-";
    sort(alphabet.begin(), alphabet.end());
    alphabet.erase(unique(alphabet.begin(), alphabet.end()), alphabet.end());

    for (size_t i = 0; i < alphabet.size(); ++i) {
        rank[static_cast<unsigned char>(alphabet[i])] = static_cast<int>(i) + 1;
    }

    return rank;
}

int charAt(const string& value, size_t depth) {
    if (depth >= value.size()) {
        return -1;
    }
    return static_cast<unsigned char>(value[depth]);
}

void stringQuickSort(vector<string>& values, int left, int right, size_t depth) {
    if (left >= right) {
        return;
    }

    const int pivot = charAt(values[left + (right - left) / 2], depth);
    int less = left;
    int greater = right;
    int index = left;

    while (index <= greater) {
        const int current = charAt(values[index], depth);
        if (current < pivot) {
            swap(values[less], values[index]);
            ++less;
            ++index;
        } else if (current > pivot) {
            swap(values[index], values[greater]);
            --greater;
        } else {
            ++index;
        }
    }

    stringQuickSort(values, left, less - 1, depth);
    if (pivot >= 0) {
        stringQuickSort(values, less, greater, depth + 1);
    }
    stringQuickSort(values, greater + 1, right, depth);
}

int rankAt(const string& value, size_t depth, const array<int, 256>& rank) {
    if (depth >= value.size()) {
        return 0;
    }
    return rank[static_cast<unsigned char>(value[depth])];
}

void msdRadixSort(
    vector<string>& values,
    vector<string>& buffer,
    int left,
    int right,
    size_t depth,
    const array<int, 256>& rank) {
    if (left >= right) {
        return;
    }

    const int size = right - left + 1;
    if (size < kAlphabetSize) {
        stringQuickSort(values, left, right, depth);
        return;
    }

    constexpr int bucketCount = kAlphabetSize + 1;
    vector<int> count(bucketCount + 1, 0);
    vector<int> keys(size);

    for (int index = left; index <= right; ++index) {
        const int key = rankAt(values[index], depth, rank);
        keys[index - left] = key;
        ++count[key + 1];
    }

    for (int bucket = 0; bucket < bucketCount; ++bucket) {
        count[bucket + 1] += count[bucket];
    }

    const vector<int> starts = count;
    vector<int> positions = count;

    for (int index = left; index <= right; ++index) {
        const int key = keys[index - left];
        buffer[left + positions[key]++] = std::move(values[index]);
    }

    for (int index = left; index <= right; ++index) {
        values[index] = std::move(buffer[index]);
    }

    for (int bucket = 1; bucket < bucketCount; ++bucket) {
        const int bucketLeft = left + starts[bucket];
        const int bucketRight = left + starts[bucket + 1] - 1;
        if (bucketLeft < bucketRight) {
            msdRadixSort(values, buffer, bucketLeft, bucketRight, depth + 1, rank);
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) {
        return 0;
    }

    vector<string> values(n);
    for (string& value : values) {
        cin >> value;
    }

    if (!values.empty()) {
        const array<int, 256> rank = makeRank();
        vector<string> buffer(values.size());
        msdRadixSort(values, buffer, 0, static_cast<int>(values.size()) - 1, 0, rank);
    }

    for (const string& value : values) {
        cout << value << '\n';
    }

    return 0;
}
