#include "../../mystl/console.hpp"
#include "../../mystl/graph.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
using mystl::Graph;
void print(const Graph &g, const mystl::Route &r) {
    if (r.distance == mystl::INF) {
        std::cout << "终点不可达\n";
        return;
    }
    for (std::size_t i = 0; i < r.vertices.size(); ++i) {
        int v = r.vertices[i];
        if (i)
            std::cout << " → ";
        std::cout << g.ids[v] << ' ' << g.names[v];
    }
    std::cout << " | " << r.vertices.size() - 1 << " 段，" << r.distance << " 米\n";
}
void command(Graph &g, const std::string &line) {
    try {
        std::istringstream in(line);
        std::string cmd, a, b, stop, extra;
        in >> cmd;
        if (cmd.empty())
            return;
        if (!(in >> a >> b))
            throw std::runtime_error("需要起点和终点编号");
        in >> stop;
        if (in >> extra)
            throw std::runtime_error("多余参数");
        int u = g.find(a), v = g.find(b);
        std::cout << "> " << line << '\n';
        if (cmd == "close" || cmd == "open") {
            if (!stop.empty())
                throw std::runtime_error("封路/恢复只接受两个地点");
            g.close(u, v, cmd == "close");
            std::cout << "双向道路已" << (cmd == "close" ? "关闭" : "恢复") << '\n';
        } else if (cmd == "bfs") {
            if (!stop.empty())
                throw std::runtime_error("BFS 不接受经停点");
            print(g, g.bfs(u, v));
        } else if (cmd == "distance" || cmd == "list") {
            bool list = cmd == "list";
            print(g, stop.empty() ? g.distance(u, v, list) : g.via(u, v, g.find(stop), list));
        } else
            throw std::runtime_error("未知指令");
    } catch (const std::exception &e) {
        std::cout << "错误: " << e.what() << '\n';
    }
}
void compare(const Graph &g) {
    using Clock = std::chrono::steady_clock;
    volatile long long checksum = 0;
    for (bool list : {false, true}) {
        double times[3];
        for (int repeat = 0; repeat < 3; ++repeat) {
            auto start = Clock::now();
            for (int loop = 0; loop < 10; ++loop)
                for (std::size_t s = 0; s < g.ids.size(); ++s)
                    for (std::size_t t = 0; t < g.ids.size(); ++t) {
                        auto r = g.distance(static_cast<int>(s), static_cast<int>(t), list);
                        checksum += r.distance == mystl::INF ? 0 : r.distance;
                    }
            times[repeat] = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        }
        if (times[0] > times[1])
            std::swap(times[0], times[1]);
        if (times[1] > times[2])
            std::swap(times[1], times[2]);
        if (times[0] > times[1])
            std::swap(times[0], times[1]);
        std::cout << (list ? "邻接表+堆" : "邻接矩阵") << " 全点对10轮中位耗时(ms): " << times[1]
                  << '\n';
    }
    std::cout << "矩阵权重和封路状态字节: " << g.matrixBytes() << "\n邻接表分配字节: " << g.listBytes()
              << "\n邻接表含每条边的通行状态；仅统计表示本身，不含地点字符串、分配器元数据和查询工作区。\n";
    std::cout << "校验累计值: " << checksum << '\n';
}
int main(int argc, char **argv) {
    mystl::configureConsole();
    try {
        std::string path = "exp/exp3/data/campus_map.txt", cmd;
        bool interactive = false, comparison = false;
        for (int i = 1; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--map" && i + 1 < argc)
                path = argv[++i];
            else if (a == "--query" && i + 1 < argc)
                cmd = argv[++i];
            else if (a == "--interactive")
                interactive = true;
            else if (a == "--compare")
                comparison = true;
            else
                throw std::runtime_error("参数错误");
        }
        Graph g(path);
        if (comparison)
            compare(g);
        else if (interactive) {
            std::cout << "指令: bfs/distance/list 起点 终点 [经停点]; close/open 地点 地点; quit\n";
            std::string line;
            while (std::getline(std::cin, line) && line != "quit")
                command(g, line);
        } else if (!cmd.empty())
            command(g, cmd);
        else {
            for (auto line : {"bfs 01 08", "distance 01 08", "distance 01 08 02", "list 01 08",
                              "close 09 30", "distance 01 08", "distance 08 01", "open 09 30",
                              "distance 01 08", "distance 02 02", "distance 99 08"})
                command(g, line);
            Graph disconnected("exp/exp3/data/campus_map_unreachable.txt");
            command(disconnected, "distance 01 15");
        }
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
