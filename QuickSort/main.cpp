#include "Sort.h"

#include <algorithm>
#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

void printArray(const std::vector<int>& numbers) {
    for (int number : numbers) {
        std::cout << ' ' << number;
    }
    std::cout << '\n';
}

template <typename T>
double medianSortTimeMs(const std::vector<T>& input, int threshold) {
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    // первый запуск прогревает код и не входит в замеры
    auto data = input;
    algo::sortWithThreshold(data.data(), data.data() + data.size(), std::less<T>{}, threshold);

    std::vector<double> times;
    for (int trial = 0; trial < 5; ++trial) {
        // каждый раз начинаем с одной и той же перестановки
        data = input;
        auto start = std::chrono::steady_clock::now();
        algo::sortWithThreshold(data.data(), data.data() + data.size(), std::less<T>{}, threshold);
        auto finish = std::chrono::steady_clock::now();

        if (data != expected) {
            throw std::runtime_error("Incorrect sorting result");
        }
        std::chrono::duration<double, std::milli> elapsed = finish - start;
        times.push_back(elapsed.count());
    }

    // берём среднее по порядку время среди пяти замеров
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

int main() {
    // 40 элементов превышают порог 32, поэтому сортировка начнётся с разбиения
    std::vector<int> example;
    for (int value = 40; value >= 1; --value) {
        example.push_back(value);
    }

    std::cout << "Before:";
    printArray(example);
    sort(example.data(), example.data() + example.size(), std::less<int>{});
    std::cout << "After: ";
    printArray(example);

#ifndef NDEBUG
    std::cout << "Use Release x64 for timings.\n";
#else
    std::vector<int> numbers(4096);
    std::iota(numbers.begin(), numbers.end(), 10000);

    // фиксированное зерно позволяет повторить опыт с теми же данными
    std::mt19937 generator(2026);
    std::shuffle(numbers.begin(), numbers.end(), generator);

    // числа пятизначные, поэтому порядок строк совпадает с порядком чисел
    std::vector<std::string> strings;
    for (int number : numbers) {
        strings.push_back(std::to_string(number));
    }

    std::cout << "\nThreshold    int (ms)    string (ms)\n";
    std::cout << std::fixed << std::setprecision(3);
    for (int threshold : {2, 4, 8, 16, 24, 32, 48, 64, 96, 128}) {
        const char marker = threshold == algo::kInsertionSortThreshold ? '*' : ' ';
        std::cout << std::setw(8) << threshold << marker
                  << std::setw(12) << medianSortTimeMs(numbers, threshold)
                  << std::setw(15) << medianSortTimeMs(strings, threshold) << '\n';
    }
    std::cout << "* = threshold used by sort\n";
#endif
}
