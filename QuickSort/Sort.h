#pragma once
#include <cstddef>
#include <utility>

namespace algo {

// порог перехода на вставки, проверяемый в main.cpp
constexpr std::ptrdiff_t kInsertionSortThreshold = 32;

namespace detail {

// обмен через move, без самоприсваивания
template <typename T>
void swapValues(T* a, T* b) {
    if (a != b) {
        auto temp = std::move(*a);
        *a = std::move(*b);
        *b = std::move(temp);
    }
}

template <typename T, typename Compare>
void insertionSort(T* first, T* last, Compare& comp) {
    if (first == last) return;
    for (T* i = first + 1; i != last; ++i) {
        auto value = std::move(*i);
        T* hole = i;
        while (hole != first) {
            T* prev = hole - 1;
            if (!comp(value, *prev)) break;
            *hole = std::move(*prev);
            hole = prev;
        }
        *hole = std::move(value);
    }
}

// упорядочивает *a, *b, *c
template <typename T, typename Compare>
void sort3(T* a, T* b, T* c, Compare& comp) {
    if (comp(*b, *a)) detail::swapValues(a, b);
    if (comp(*c, *b)) {
        detail::swapValues(b, c);
        if (comp(*b, *a)) detail::swapValues(a, b);
    }
}

// разбиение Хоара, длина интервала >= 3; возвращает итоговую позицию опорного
template <typename T, typename Compare>
T* partition(T* first, T* last, Compare& comp) {
    T* back = last - 1;
    T* mid = first + (last - first) / 2;

    // ставим медиану трёх в начало диапазона
    detail::sort3(first, mid, back, comp);
    detail::swapValues(first, mid);
    T* const pivot = first;

    T* left = first + 1;
    T* right = back;
    while (true) {
        // left остановится не позже последнего элемента: тот не предшествует опорному
        while (comp(*left, *pivot)) ++left;
        // right остановится не позже первого элемента: там находится сам опорный
        while (comp(*pivot, *right)) --right;
        if (left >= right) break;
        // равные опорному тоже меняются — баланс на дубликатах
        detail::swapValues(left, right);
        ++left;
        --right;
    }
    detail::swapValues(pivot, right);
    return right;
}

template <typename T, typename Compare>
void quickSort(T* first, T* last, Compare& comp, std::ptrdiff_t threshold) {
    if (first == last) return;
    // partition требует хотя бы 3 элемента
    if (threshold < 2) threshold = 2;
    while (last - first > threshold) {
        T* pivot = detail::partition(first, last, comp);
        T* rightBegin = pivot + 1;
        // меньшая часть — рекурсивно, большая — следующей итерацией
        if (pivot - first < last - rightBegin) {
            detail::quickSort(first, pivot, comp, threshold);
            first = rightBegin;
        } else {
            detail::quickSort(rightBegin, last, comp, threshold);
            last = pivot;
        }
    }
    detail::insertionSort(first, last, comp);
}

}

template <typename T, typename Compare>
void insertionSort(T* first, T* last, Compare comp) {
    detail::insertionSort(first, last, comp);
}

// быстрая сортировка без перехода на сортировку вставками
template <typename T, typename Compare>
void quickSort(T* first, T* last, Compare comp) {
    if (first == last || last - first < 2) return;
    if (last - first == 2) {
        if (comp(first[1], first[0])) detail::swapValues(first, first + 1);
        return;
    }
    T* pivot = detail::partition(first, last, comp);
    algo::quickSort(first, pivot, comp);
    algo::quickSort(pivot + 1, last, comp);
}

// для подбора порога
template <typename T, typename Compare>
void sortWithThreshold(T* first, T* last, Compare comp, std::ptrdiff_t threshold) {
    detail::quickSort(first, last, comp, threshold);
}

}

// сортируем диапазон от first до last, исключая last
template <typename T, typename Compare>
void sort(T* first, T* last, Compare comp) {
    algo::detail::quickSort(first, last, comp, algo::kInsertionSortThreshold);
}
