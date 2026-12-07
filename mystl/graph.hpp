#pragma once
#include "sequence.hpp"
#include <fstream>
#include <limits>
#include <string>
namespace mystl {
constexpr long long INF = std::numeric_limits<long long>::max() / 4;
struct Route {
    Vector<int> vertices;
    long long distance = INF;
};
struct Edge {
    int to, weight;
    bool open = true;
};
class Graph {
    Vector<int> matrix_;
    Vector<unsigned char> closed_;
    Vector<Vector<Edge>> adj_;
    std::size_t index(int u, int v) const { return static_cast<std::size_t>(u) * ids.size() + v; }

  public:
    Vector<std::string> ids, names;
    explicit Graph(const std::string &file) {
        std::ifstream in(file);
        int n, m;
        if (!(in >> n >> m) || n < 1 || n > 2000 || m < 0 || m > n * (n - 1) / 2)
            throw std::runtime_error("地图表头错误");
        ids.resize(n);
        names.resize(n);
        matrix_.resize(static_cast<std::size_t>(n) * n, 0);
        closed_.resize(matrix_.size(), 0);
        adj_.resize(n);
        for (int i = 0; i < n; ++i) {
            if (!(in >> ids[i] >> names[i]))
                throw std::runtime_error("地点记录不足");
            for (int j = 0; j < i; ++j)
                if (ids[i] == ids[j])
                    throw std::runtime_error("地点编号重复");
        }
        for (int i = 0; i < m; ++i) {
            std::string a, b;
            int w;
            if (!(in >> a >> b >> w) || w <= 0)
                throw std::runtime_error("道路格式错误");
            int u = find(a), v = find(b);
            if (u == v || matrix_[index(u, v)])
                throw std::runtime_error("重复道路或自环");
            matrix_[index(u, v)] = matrix_[index(v, u)] = w;
            adj_[u].push_back({v, w});
            adj_[v].push_back({u, w});
        }
        std::string extra;
        if (in >> extra)
            throw std::runtime_error("地图含多余记录");
    }
    int find(const std::string &id) const {
        for (std::size_t i = 0; i < ids.size(); ++i)
            if (ids[i] == id)
                return static_cast<int>(i);
        throw std::runtime_error("无效地点编号: " + id);
    }
    int weight(int u, int v) const { return closed_[index(u, v)] ? 0 : matrix_[index(u, v)]; }
    void close(int u, int v, bool closed) {
        if (!matrix_[index(u, v)])
            throw std::runtime_error("指定地点之间没有道路");
        closed_[index(u, v)] = closed_[index(v, u)] = closed;
        for (auto &e : adj_[u])
            if (e.to == v) e.open = !closed;
        for (auto &e : adj_[v])
            if (e.to == u) e.open = !closed;
    }
    Route reconstruct(int s, int t, const Vector<int> &prev) const {
        Route r;
        if (s != t && prev[t] < 0)
            return r;
        Stack<int> rev;
        int v = t;
        for (std::size_t k = 0;; ++k) {
            if (k >= ids.size())
                throw std::runtime_error("前驱链异常");
            rev.push(v);
            if (v == s)
                break;
            v = prev[v];
        }
        r.distance = 0;
        while (!rev.empty()) {
            int u = rev.pop();
            if (!r.vertices.empty())
                r.distance += weight(r.vertices.back(), u);
            r.vertices.push_back(u);
        }
        return r;
    }
    Route bfs(int s, int t) const {
        Vector<int> prev(ids.size(), -1);
        Vector<unsigned char> seen(ids.size(), 0);
        Queue<int> q;
        q.push(s);
        seen[s] = 1;
        while (!q.empty()) {
            int u = q.pop();
            if (u == t)
                break;
            for (std::size_t v = 0; v < ids.size(); ++v)
                if (weight(u, static_cast<int>(v)) && !seen[v]) {
                    seen[v] = 1;
                    prev[v] = u;
                    q.push(static_cast<int>(v));
                }
        }
        return reconstruct(s, t, prev);
    }
    Route distance(int s, int t, bool list = false) const {
        std::size_t n = ids.size();
        Vector<long long> d(n, INF);
        Vector<int> prev(n, -1);
        Vector<unsigned char> used(n, 0);
        d[s] = 0;
        if (!list) {
            for (std::size_t i = 0; i < n; ++i) {
                int u = -1;
                for (std::size_t v = 0; v < n; ++v)
                    if (!used[v] && (u < 0 || d[v] < d[u]))
                        u = static_cast<int>(v);
                if (u < 0 || d[u] == INF)
                    break;
                used[u] = 1;
                if (u == t)
                    break;
                for (std::size_t v = 0; v < n; ++v) {
                    int w = weight(u, static_cast<int>(v));
                    if (w && d[u] + w < d[v]) {
                        d[v] = d[u] + w;
                        prev[v] = u;
                    }
                }
            }
        } else {
            struct Item {
                long long dist;
                int v;
            };
            struct Less {
                bool operator()(const Item &a, const Item &b) const {
                    return a.dist != b.dist ? a.dist < b.dist : a.v < b.v;
                }
            };
            BinaryHeap<Item, Less> q;
            q.push({0, s});
            while (!q.empty()) {
                auto item = q.pop();
                int u = item.v;
                if (item.dist != d[u])
                    continue;
                if (u == t)
                    break;
                for (auto e : adj_[u])
                    if (e.open && d[u] + e.weight < d[e.to]) {
                        d[e.to] = d[u] + e.weight;
                        prev[e.to] = u;
                        q.push({d[e.to], e.to});
                    }
            }
        }
        return reconstruct(s, t, prev);
    }
    Route via(int s, int t, int stop, bool list = false) const {
        auto a = distance(s, stop, list), b = distance(stop, t, list);
        if (a.distance == INF || b.distance == INF)
            return {};
        for (std::size_t i = 1; i < b.vertices.size(); ++i)
            a.vertices.push_back(b.vertices[i]);
        a.distance += b.distance;
        return a;
    }
    std::size_t matrixBytes() const { return matrix_.size() * sizeof(int) + closed_.size(); }
    std::size_t listBytes() const {
        std::size_t n = adj_.size() * sizeof(Vector<Edge>);
        for (const auto &v : adj_)
            n += v.capacity() * sizeof(Edge);
        return n;
    }
};
} // namespace mystl
