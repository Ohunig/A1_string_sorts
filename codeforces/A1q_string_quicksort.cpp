#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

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
        stringQuickSort(values, 0, static_cast<int>(values.size()) - 1, 0);
    }

    for (const string& value : values) {
        cout << value << '\n';
    }

    return 0;
}
