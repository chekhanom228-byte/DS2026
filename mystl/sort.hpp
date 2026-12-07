#pragma once
#include "sequence.hpp"
#include <cstdint>
#include <string>
namespace mystl {
struct Reading {
    int id = 0, station = 0, error = 0;
    bool operator==(const Reading &b) const {
        return id == b.id && station == b.station && error == b.error;
    }
};
inline long long key(const Reading &r) {
    return r.error < 0 ? -static_cast<long long>(r.error) : r.error;
}
struct SortStats {
    std::uint64_t comparisons = 0, moves = 0;
    std::size_t auxiliary = 0;
};
inline bool less(const Reading &a, const Reading &b, SortStats &s) {
    ++s.comparisons;
    return key(a) < key(b);
}
inline void exchange(Reading &a, Reading &b, SortStats &s) {
    if (&a == &b)
        return;
    Reading t = a;
    a = b;
    b = t;
    s.moves += 3;
}
inline void gapInsertion(Vector<Reading> &a, std::size_t gap, SortStats &s) {
    for (std::size_t i = gap; i < a.size(); ++i) {
        Reading v = a[i];
        ++s.moves;
        std::size_t j = i;
        while (j >= gap && less(v, a[j - gap], s)) {
            a[j] = a[j - gap];
            ++s.moves;
            j -= gap;
        }
        a[j] = v;
        ++s.moves;
    }
}
inline SortStats insertionSort(Vector<Reading> &a) {
    SortStats s;
    s.auxiliary = sizeof(Reading);
    gapInsertion(a, 1, s);
    return s;
}
template <class F> SortStats shellSort(Vector<Reading> &a, F after) {
    SortStats s;
    s.auxiliary = sizeof(Reading);
    std::size_t gap = 1;
    while (gap < a.size() && gap <= (SIZE_MAX - 1) / 2)
        gap = 2 * gap + 1;
    for (gap /= 2; gap; gap /= 2) {
        gapInsertion(a, gap, s);
        after(gap, a);
    }
    return s;
}
inline SortStats shellSort(Vector<Reading> &a) {
    return shellSort(a, [](std::size_t, const Vector<Reading> &) {});
}
inline void sift(Vector<Reading> &a, std::size_t base, std::size_t n, std::size_t root,
                 SortStats &s) {
    while (root * 2 + 1 < n) {
        std::size_t child = root * 2 + 1;
        if (child + 1 < n && less(a[base + child], a[base + child + 1], s))
            ++child;
        if (!less(a[base + root], a[base + child], s))
            return;
        exchange(a[base + root], a[base + child], s);
        root = child;
    }
}
inline void heapRange(Vector<Reading> &a, std::size_t lo, std::size_t hi, SortStats &s) {
    std::size_t n = hi - lo;
    for (std::size_t i = n / 2; i > 0; --i)
        sift(a, lo, n, i - 1, s);
    for (std::size_t i = n; i > 1; --i) {
        exchange(a[lo], a[lo + i - 1], s);
        sift(a, lo, i - 1, 0, s);
    }
}
inline SortStats heapSort(Vector<Reading> &a) {
    SortStats s;
    s.auxiliary = sizeof(Reading);
    heapRange(a, 0, a.size(), s);
    return s;
}
// Median-of-three, three-way partition, recurse on the smaller side.
inline void quick(Vector<Reading> &a, std::size_t lo, std::size_t hi, SortStats &s,
                  std::size_t depth) {
    s.auxiliary = std::max(s.auxiliary, depth * (sizeof(Reading) + 6 * sizeof(std::size_t)));
    while (hi - lo > 1) {
        std::size_t mid = lo + (hi - lo) / 2;
        if (less(a[mid], a[lo], s))
            exchange(a[mid], a[lo], s);
        if (less(a[hi - 1], a[lo], s))
            exchange(a[hi - 1], a[lo], s);
        if (less(a[hi - 1], a[mid], s))
            exchange(a[hi - 1], a[mid], s);
        Reading pivot = a[mid];
        ++s.moves;
        std::size_t lt = lo, i = lo, gt = hi;
        while (i < gt) {
            if (less(a[i], pivot, s)) {
                exchange(a[i], a[lt], s);
                ++i;
                ++lt;
            } else if (less(pivot, a[i], s)) {
                --gt;
                exchange(a[i], a[gt], s);
            } else
                ++i;
        }
        if (lt - lo < hi - gt) {
            quick(a, lo, lt, s, depth + 1);
            lo = gt;
        } else {
            quick(a, gt, hi, s, depth + 1);
            hi = lt;
        }
    }
}
inline SortStats quickSort(Vector<Reading> &a) {
    SortStats s;
    quick(a, 0, a.size(), s, 1);
    return s;
}
inline SortStats mergeSort(Vector<Reading> &a) {
    SortStats s;
    Vector<Reading> aux(a.size());
    s.auxiliary = a.size() * sizeof(Reading);
    for (std::size_t width = 1; width < a.size(); width *= 2) {
        for (std::size_t lo = 0; lo < a.size(); lo += 2 * width) {
            std::size_t mid = std::min(lo + width, a.size()),
                        hi = std::min(lo + 2 * width, a.size()), i = lo, j = mid;
            for (std::size_t k = lo; k < hi; ++k) {
                if (i < mid && (j == hi || !less(a[j], a[i], s)))
                    aux[k] = a[i++];
                else
                    aux[k] = a[j++];
                ++s.moves;
            }
            for (std::size_t k = lo; k < hi; ++k) {
                a[k] = aux[k];
                ++s.moves;
            }
        }
    }
    return s;
}
inline SortStats sort(Vector<Reading> &a, const std::string &name) {
    if (name == "shell")
        return shellSort(a);
    if (name == "quick")
        return quickSort(a);
    if (name == "merge")
        return mergeSort(a);
    if (name == "heap")
        return heapSort(a);
    if (name == "insertion")
        return insertionSort(a);
    throw std::invalid_argument("unknown sort");
}
} // namespace mystl
