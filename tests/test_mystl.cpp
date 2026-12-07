#include "../mystl/dictionary.hpp"
#include "../mystl/graph.hpp"
#include "../mystl/search_trees.hpp"
#include "../mystl/sort.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <vector>
#define main calculator_entry
#include "../exp/exp1/main.cpp"
#undef main

template <class Tree> void testTree(const char *name) {
    Tree t;
    std::set<int> reference;
    std::mt19937 rng(2026);
    for (int i = 0; i < 20000; ++i) {
        int k = static_cast<int>(rng() % 1000) - 500;
        if (rng() % 2) {
            t.insert(k);
            reference.insert(k);
        } else {
            t.erase(k);
            reference.erase(k);
        }
        assert(t.validate());
        for (int j = 0; j < 4; ++j) {
            int q = static_cast<int>(rng() % 1100) - 550;
            assert(t.contains(q) == (reference.count(q) != 0));
        }
    }
    for (int k = -500; k < 500; ++k) {
        assert(t.contains(k) == (reference.count(k) != 0));
        t.erase(k);
        assert(t.validate());
        assert(!t.contains(k));
    }
    for (int k : {INT_MIN, INT_MAX, 0})
        t.insert(k);
    assert(t.validate());
    for (int k : {INT_MAX, 0, INT_MIN}) {
        assert(t.contains(k));
        t.erase(k);
        assert(t.validate());
    }
    std::cout << name << " random insert/erase/search and invariants PASS\n";
}
template <class Dict> void testDict(const char *name) {
    Dict d;
    std::map<int, int> ref;
    std::mt19937 rng(48);
    for (int i = 0; i < 15000; ++i) {
        int k = static_cast<int>(rng() % 1000) - 500;
        if (rng() % 3) {
            int v = static_cast<int>(rng());
            d.put(k, v);
            ref[k] = v;
        } else {
            bool b = d.erase(k);
            assert(b == (ref.erase(k) != 0));
        }
        int q = static_cast<int>(rng() % 1000) - 500;
        auto p = d.get(q);
        auto it = ref.find(q);
        assert((p != nullptr) == (it != ref.end()));
        if (p)
            assert(*p == it->second);
        assert(d.size() == ref.size());
    }
    std::cout << name << " PASS\n";
}
void testGraph() {
    mystl::Graph g("exp/exp3/data/campus_map.txt");
    int n = static_cast<int>(g.ids.size());
    std::vector<std::vector<long long>> d(n, std::vector<long long>(n, mystl::INF));
    std::vector<std::vector<int>> hops(n, std::vector<int>(n, 100000));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            if (i == j) {
                d[i][j] = 0;
                hops[i][j] = 0;
            } else if (g.weight(i, j)) {
                d[i][j] = g.weight(i, j);
                hops[i][j] = 1;
            }
        }
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                d[i][j] = std::min(d[i][j], d[i][k] + d[k][j]);
                hops[i][j] = std::min(hops[i][j], hops[i][k] + hops[k][j]);
            }
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            assert(g.distance(i, j).distance == d[i][j]);
            assert(g.distance(i, j, true).distance == d[i][j]);
            assert(static_cast<int>(g.bfs(i, j).vertices.size()) - 1 == hops[i][j]);
        }
    auto a = g.find("01"), b = g.find("08"), u = g.find("09"), v = g.find("30");
    assert(g.distance(a, b).distance == 310);
    assert(g.via(a, b, g.find("02")).distance == 385);
    g.close(u, v, true);
    assert(g.distance(a, b).distance == 440);
    assert(g.distance(b, a, true).distance == 440);
    g.close(u, v, false);
    assert(g.distance(a, b).distance == 310);
    mystl::Graph disconnected("exp/exp3/data/campus_map_unreachable.txt");
    assert(disconnected.distance(disconnected.find("01"), disconnected.find("15")).distance ==
           mystl::INF);
    std::cout << "Graph all-pairs vs independent Floyd-Warshall + BFS hops + closure PASS\n";
}
void testSort() {
    std::mt19937 rng(125);
    for (int n : {0, 1, 2, 3, 8, 31, 128, 1000})
        for (int pattern = 0; pattern < 5; ++pattern) {
            mystl::Vector<mystl::Reading> input;
            std::vector<mystl::Reading> expected;
            for (int i = 0; i < n; ++i) {
                int e = pattern == 0   ? static_cast<int>(rng() % 201) - 100
                        : pattern == 1 ? i
                        : pattern == 2 ? n - i
                        : pattern == 3 ? 7
                                       : (i % 2 ? INT_MIN : INT_MAX);
                mystl::Reading r{i + 1, i % 64 + 1, e};
                input.push_back(r);
                expected.push_back(r);
            }
            std::sort(expected.begin(), expected.end(),
                      [](auto a, auto b) { return mystl::key(a) < mystl::key(b); });
            for (auto alg : {"shell", "quick", "merge", "heap", "insertion"}) {
                auto a = input;
                mystl::sort(a, alg);
                std::set<int> ids;
                assert(a.size() == expected.size());
                for (std::size_t i = 0; i < a.size(); ++i) {
                    assert(mystl::key(a[i]) == mystl::key(expected[i]));
                    assert(a[i] == input[a[i].id - 1]);
                    ids.insert(a[i].id);
                }
                assert(ids.size() == a.size());
            }
        }
    std::cout << "Five sorts vs std::sort, empty/sorted/reverse/equal/int limits PASS\n";
}
void testCalculator() {
    for (auto s : {"2+3*(4-1)", "--11", "22/2"})
        assert(evaluate(s).value == 11);
    assert(evaluate("8/4/2").value == 1);
    assert(evaluate("2 * -(3 + 4)").value == -14);
    assert(evaluate("1--2").value == 3);
    for (auto s :
         {"", "()", "1 2", "2(3)", "3+", "2+a", "(1+2", "1+2)", "1/(2-2)", "1..2", ".", "*2"}) {
        bool failed = false;
        try {
            evaluate(s);
        } catch (...) {
            failed = true;
        }
        assert(failed);
    }
    std::cout << "Calculator grammar and numerical cases PASS\n";
}
int main() {
    mystl::Vector<int> a;
    for (int i = 0; i < 1000; ++i)
        a.push_back(i);
    a.push_back(a[0]);
    auto b = a;
    b[0] = 99;
    assert(a[0] == 0 && b[0] == 99);
    a.resize(2000, a[3]);
    assert(a[1999] == 3);
    mystl::List<int> list;
    list.push_back(2);
    list.push_front(1);
    list.push_back(3);
    assert(list.erase(2));
    assert(list.pop_front() == 1 && list.pop_back() == 3 && list.empty());
    mystl::Queue<int> q;
    for (int i = 0; i < 100; ++i)
        q.push(i);
    for (int i = 0; i < 100; ++i)
        assert(q.pop() == i);
    mystl::Bitmap bits;
    for (int i = 0; i < 100; ++i)
        bits.push(i % 3 == 0);
    for (int i = 0; i < 100; ++i)
        assert(bits.get(i) == (i % 3 == 0));
    bits.set(99, false);
    assert(!bits.get(99));
    mystl::BinaryHeap<int> heap;
    mystl::LeftistHeap<int> left, other;
    for (int i = 99; i >= 0; --i) {
        heap.push(i);
        (i % 2 ? left : other).push(i);
    }
    left.meld(other);
    for (int i = 0; i < 100; ++i) {
        assert(heap.pop() == i && left.pop() == i);
    }
    assert(heap.empty() && left.empty() && other.empty());
    std::cout << "Vector/List/Queue/Bitmap/BinaryHeap/LeftistHeap PASS\n";
    testTree<mystl::BST>("BST");
    testTree<mystl::AVL>("AVL");
    testTree<mystl::SplayTree>("Splay");
    testTree<mystl::RedBlackTree>("RedBlack");
    testTree<mystl::BTree>("BTree");
    testDict<mystl::HashMap>("HashMap");
    testDict<mystl::SkipList>("SkipList");
    testGraph();
    testSort();
    testCalculator();
    std::cout << "ALL TESTS PASS\n";
}
