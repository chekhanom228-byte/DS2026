#include "../../mystl/console.hpp"
#include "../../mystl/sort.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#ifdef _WIN32
#include <windows.h>

#include <psapi.h>
#endif
using mystl::Reading;
using mystl::Vector;
using Clock = std::chrono::steady_clock;
namespace fs = std::filesystem;
std::size_t header(std::istream &in) {
    long long n;
    if (!(in >> n) || n < 0 || n > 100000000)
        throw std::runtime_error("非法记录数");
    return static_cast<std::size_t>(n);
}
Reading readRecord(std::istream &in, std::size_t n) {
    Reading r;
    if (!(in >> r.id >> r.station >> r.error) || r.id < 1 || static_cast<std::size_t>(r.id) > n ||
        r.station < 1 || r.station > 64)
        throw std::runtime_error("记录格式错误/字段越界/截断");
    return r;
}
Vector<Reading> read(const std::string &path) {
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("无法打开: " + mystl::displayPath(path));
    std::size_t n = header(in);
    Vector<Reading> a;
    a.reserve(n);
    Vector<unsigned char> seen(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        auto r = readRecord(in, n);
        if (seen[r.id - 1])
            throw std::runtime_error("编号重复");
        seen[r.id - 1] = 1;
        a.push_back(r);
    }
    std::string extra;
    if (in >> extra)
        throw std::runtime_error("多余记录");
    return a;
}
void writeRecord(std::ostream &out, const Reading &r) {
    out << r.id << ' ' << r.station << ' ' << r.error << '\n';
}
void output(const std::string &path, const Vector<Reading> &a) {
    std::ofstream out(path);
    if (!out)
        throw std::runtime_error("无法写入: " + mystl::displayPath(path));
    out << a.size() << '\n';
    for (auto r : a)
        writeRecord(out, r);
    if (!out)
        throw std::runtime_error("写出失败");
}
void verify(const Vector<Reading> &original, const Vector<Reading> &sorted) {
    if (original.size() != sorted.size())
        throw std::runtime_error("条数不符");
    Vector<Reading> byId(original.size());
    Vector<unsigned char> seen(original.size(), 0);
    for (auto r : original)
        byId[r.id - 1] = r;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        const auto &r = sorted[i];
        if (r.id < 1 || static_cast<std::size_t>(r.id) > original.size() || seen[r.id - 1] ||
            !(r == byId[r.id - 1]))
            throw std::runtime_error("记录缺失/重复/被修改");
        seen[r.id - 1] = 1;
        if (i && mystl::key(sorted[i - 1]) > mystl::key(r))
            throw std::runtime_error("顺序错误");
    }
}
struct Summary {
    long long p50 = 0, p95 = 0, p99 = 0, max = 0;
    std::uint64_t out = 0;
};
Summary summary(const Vector<Reading> &a) {
    Summary s;
    if (a.empty())
        return s;
    s.p50 = mystl::key(a[(a.size() * 50 + 99) / 100 - 1]);
    s.p95 = mystl::key(a[(a.size() * 95 + 99) / 100 - 1]);
    s.p99 = mystl::key(a[(a.size() * 99 + 99) / 100 - 1]);
    s.max = mystl::key(a.back());
    for (auto r : a)
        s.out += mystl::key(r) > 100;
    return s;
}
void print(const Summary &s) {
    std::cout << "P50=" << s.p50 << ", P95=" << s.p95 << ", P99=" << s.p99 << ", MAX=" << s.max
              << ", OUT=" << s.out << '\n';
}
void benchmark(const std::string &dir) {
    fs::create_directories(dir);
    std::ofstream csv(fs::path(dir) / "benchmark.csv");
    csv << "n,order,algorithm,comparisons,moves,median_ms,auxiliary_estimate_bytes,run1_ms,run2_ms,"
           "run3_ms,p50,p95,p99,max,out\n";
    for (int n : {10000, 100000, 1000000})
        for (auto order : {"random", "nearly_sorted", "by_station"}) {
            auto original = read("exp/exp4/data/benchmark/" + std::string(order) + "_" +
                                 std::to_string(n) + ".txt");
            for (auto algorithm : {"shell", "quick", "merge", "heap", "insertion"}) {
                if (n != 10000 && std::string(algorithm) == "insertion")
                    continue;
                double ms[3], raw[3];
                mystl::SortStats stats;
                Vector<Reading> sorted;
                for (int repeat = 0; repeat < 3; ++repeat) {
                    auto a = original;
                    auto start = Clock::now();
                    auto current = mystl::sort(a, algorithm);
                    auto end = Clock::now();
                    ms[repeat] = raw[repeat] =
                        std::chrono::duration<double, std::milli>(end - start).count();
                    verify(original, a);
                    if (repeat &&
                        (current.comparisons != stats.comparisons || current.moves != stats.moves))
                        throw std::runtime_error("计数不一致");
                    stats = current;
                    sorted = std::move(a);
                }
                if (ms[0] > ms[1])
                    std::swap(ms[0], ms[1]);
                if (ms[1] > ms[2])
                    std::swap(ms[1], ms[2]);
                if (ms[0] > ms[1])
                    std::swap(ms[0], ms[1]);
                auto s = summary(sorted);
                output((fs::path(dir) / (std::string(order) + "_" + std::to_string(n) + "_" +
                                         algorithm + "_sorted.txt"))
                           .string(),
                       sorted);
                csv << n << ',' << order << ',' << algorithm << ',' << stats.comparisons << ','
                    << stats.moves << ',' << ms[1] << ',' << stats.auxiliary << ',' << raw[0] << ','
                    << raw[1] << ',' << raw[2] << ',' << s.p50 << ',' << s.p95 << ',' << s.p99
                    << ',' << s.max << ',' << s.out << '\n';
                csv.flush();
                std::cout << n << ' ' << order << ' ' << algorithm << " median_ms=" << ms[1] << ' ';
                print(s);
            }
        }
}
std::uint64_t fingerprint(const Reading &r) {
    std::uint64_t x = static_cast<std::uint32_t>(r.id);
    x = x * 1099511628211ull + static_cast<std::uint32_t>(r.station);
    return x * 1099511628211ull + static_cast<std::uint32_t>(r.error);
}
std::uint64_t peakMemory() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pm{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pm, sizeof(pm)))
        return pm.PeakWorkingSetSize;
#endif
    return 0;
}
void external(const std::string &input, const std::string &dir) {
    fs::create_directories(dir);
    auto start = Clock::now();
    std::ifstream in(input);
    if (!in)
        throw std::runtime_error("无法打开输入");
    std::size_t n = header(in), consumed = 0, segments = 0;
    std::uint64_t tempBytes = 0, inHash = 0, outHash = 0;
    // Packed identifiers validate uniqueness without retaining input records.
    mystl::Bitmap seen;
    for (std::size_t i = 0; i < n; ++i)
        seen.push(false);
    while (consumed < n) {
        Vector<Reading> chunk;
        std::size_t count = std::min<std::size_t>(100000, n - consumed);
        chunk.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            auto r = readRecord(in, n);
            if (seen.get(r.id - 1))
                throw std::runtime_error("编号重复");
            seen.set(r.id - 1, true);
            inHash += fingerprint(r);
            chunk.push_back(r);
        }
        mystl::quickSort(chunk);
        std::string path =
            (fs::path(dir) / ("segment_" + std::to_string(segments) + ".txt")).string();
        output(path, chunk);
        tempBytes += fs::file_size(path);
        ++segments;
        consumed += count;
    }
    std::string extra;
    if (in >> extra)
        throw std::runtime_error("多余记录");
    in.close();
    seen = mystl::Bitmap();
    struct Candidate {
        Reading record;
        std::size_t segment;
    };
    struct Less {
        bool operator()(const Candidate &a, const Candidate &b) const {
            auto ka = mystl::key(a.record), kb = mystl::key(b.record);
            return ka != kb ? ka < kb : a.record.id < b.record.id;
        }
    };
    std::unique_ptr<std::ifstream[]> streams(new std::ifstream[segments]);
    Vector<std::size_t> remain(segments);
    mystl::BinaryHeap<Candidate, Less> heap;
    for (std::size_t i = 0; i < segments; ++i) {
        streams[i].open(fs::path(dir) / ("segment_" + std::to_string(i) + ".txt"));
        remain[i] = header(streams[i]);
        if (remain[i]) {
            heap.push({readRecord(streams[i], n), i});
            --remain[i];
        }
    }
    std::ofstream out(fs::path(dir) / "sorted.txt");
    if (!out)
        throw std::runtime_error("无法写出排序文件");
    out << n << '\n';
    Summary s;
    std::size_t count = 0;
    long long previous = -1;
    while (!heap.empty()) {
        auto c = heap.pop();
        long long k = mystl::key(c.record);
        if (k < previous)
            throw std::runtime_error("外排顺序错误");
        previous = k;
        writeRecord(out, c.record);
        outHash += fingerprint(c.record);
        ++count;
        if (count == (n * 50 + 99) / 100)
            s.p50 = k;
        if (count == (n * 95 + 99) / 100)
            s.p95 = k;
        if (count == (n * 99 + 99) / 100)
            s.p99 = k;
        s.max = k;
        s.out += k > 100;
        if (remain[c.segment]) {
            heap.push({readRecord(streams[c.segment], n), c.segment});
            --remain[c.segment];
        }
    }
    out.close();
    if (!out || count != n || inHash != outHash)
        throw std::runtime_error("外排完整性验证失败");
    double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    std::uint64_t peak = peakMemory();
    std::ofstream report(fs::path(dir) / "external_metrics.csv");
    report << "n,segments,total_ms,peak_working_set_bytes,temp_bytes,p50,p95,p99,max,out\n"
           << n << ',' << segments << ',' << ms << ',' << peak << ',' << tempBytes << ',' << s.p50
           << ',' << s.p95 << ',' << s.p99 << ',' << s.max << ',' << s.out << '\n';
    std::cout << "records=" << n << " segments=" << segments << " total_ms=" << ms
              << " peak_working_set_bytes=" << peak << " temp_bytes=" << tempBytes << '\n';
    print(s);
}
int main(int argc, char **argv) {
    mystl::configureConsole();
    try {
        if (argc == 1) {
            auto original = read("exp/exp4/data/readings_demo.txt");
            auto a = original;
            mystl::shellSort(a, [](std::size_t gap, const Vector<Reading> &v) {
                std::cout << "gap=" << gap << ':';
                for (auto r : v)
                    std::cout << ' ' << mystl::key(r);
                std::cout << '\n';
            });
            verify(original, a);
            print(summary(a));
            return 0;
        }
        std::string cmd = argv[1];
        if (cmd == "--benchmark" && argc == 3)
            benchmark(argv[2]);
        else if (cmd == "--external" && argc == 4)
            external(argv[2], argv[3]);
        else if (cmd == "--sort" && argc == 5) {
            auto original = read(argv[3]);
            auto a = original;
            mystl::sort(a, argv[2]);
            verify(original, a);
            output(argv[4], a);
            print(summary(a));
        } else
            throw std::runtime_error(
                "用法: --benchmark 输出目录 | --external 输入 输出目录 | --sort 算法 输入 输出");
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "错误: " << e.what() << '\n';
        return 1;
    }
}
