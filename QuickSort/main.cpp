#include "Sort.h"

#include <algorithm>
#include <chrono>
#include <functional>
#include <filesystem>
#include <fstream>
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

// готовим копии до начала замера, чтобы измерять только сортировку
template <typename T>
double averageSortTimeNs(const std::vector<std::vector<T>>& inputs, bool useQuickSort) {
    double totalNanoseconds = 0;
    constexpr int repetitions = 10;
    for (int repetition = 0; repetition < repetitions; ++repetition) {
        auto arrays = inputs;
        auto start = std::chrono::steady_clock::now();
        for (auto& values : arrays) {
            if (useQuickSort) {
                algo::quickSort(values.data(), values.data() + values.size(), std::less<T>{});
            } else {
                algo::insertionSort(values.data(), values.data() + values.size(), std::less<T>{});
            }
        }
        auto finish = std::chrono::steady_clock::now();
        // проверка после замера также сохраняет наблюдаемый результат вычислений
        for (const auto& values : arrays) {
            if (!std::is_sorted(values.begin(), values.end())) {
                throw std::runtime_error("Incorrect sorting result");
            }
        }
        totalNanoseconds += std::chrono::duration<double, std::nano>(finish - start).count();
    }
    return totalNanoseconds / (repetitions * inputs.size());
}

void compareSmallArrays() {
    std::filesystem::create_directories("benchmark-results");
    std::ofstream output("benchmark-results/small-arrays.csv");
    if (!output) throw std::runtime_error("Cannot create small-arrays.csv");
    output << "size,int_insertion_ns,int_quick_ns,string_insertion_ns,string_quick_ns\n";
    output << std::fixed << std::setprecision(3);
    std::mt19937 generator(2026);
    for (int length = 1; length <= 100; ++length) {
        // обе сортировки получают одинаковые 1000 случайных массивов каждой длины
        std::vector<std::vector<int>> numbers(1000, std::vector<int>(length));
        std::vector<std::vector<std::string>> strings(1000);
        for (int sample = 0; sample < 1000; ++sample) {
            std::iota(numbers[sample].begin(), numbers[sample].end(), 10000);
            std::shuffle(numbers[sample].begin(), numbers[sample].end(), generator);
            for (int value : numbers[sample]) strings[sample].push_back(std::to_string(value));
        }
        output << length << ','
               << averageSortTimeNs(numbers, false) << ','
               << averageSortTimeNs(numbers, true) << ','
               << averageSortTimeNs(strings, false) << ','
               << averageSortTimeNs(strings, true) << '\n';
    }
    if (!output) throw std::runtime_error("Cannot write small-arrays.csv");
    std::cout << "Small arrays saved to benchmark-results/small-arrays.csv\n";
    std::cout << "Run: python plot_small_arrays.py\n";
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
    compareSmallArrays();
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
    // сохраняем результаты подбора порога для Excel
    std::ofstream thresholdResults("benchmark-results/thresholds.csv");
    if (!thresholdResults) throw std::runtime_error("Cannot create thresholds.csv");
    thresholdResults << "threshold,int_ms,string_ms\n";
    thresholdResults << std::fixed << std::setprecision(6);
    for (int threshold : {2, 4, 8, 16, 24, 32, 48, 64, 96, 128}) {
        double numberTime = medianSortTimeMs(numbers, threshold);
        double stringTime = medianSortTimeMs(strings, threshold);
        thresholdResults << threshold << ',' << numberTime << ',' << stringTime << '\n';
        const char marker = threshold == algo::kInsertionSortThreshold ? '*' : ' ';
        std::cout << std::setw(8) << threshold << marker
                  << std::setw(12) << numberTime
                  << std::setw(15) << stringTime << '\n';
    }
    if (!thresholdResults) throw std::runtime_error("Cannot write thresholds.csv");
    std::cout << "* = threshold used by sort\n";
#endif
}
