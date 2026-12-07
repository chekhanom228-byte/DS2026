# DS2026 算法与数据结构实验

张嘉一 · 人工智能2班 · 2300305239

使用 C++17，实现以下四个实验。数据结构和算法位于 `mystl/`，各实验报告位于对应目录的 `report.pdf`。

| 实验 | 内容 | 目录 |
|---|---|---|
| 一 | 双栈表达式计算器 | `exp/exp1/` |
| 二 | Huffman 编解码 | `exp/exp2/` |
| 三 | 校园导航：BFS、Dijkstra、经停点及封路 | `exp/exp3/` |
| 四 | 内存排序、性能比较与外部排序 | `exp/exp4/` |

## 编译

需要支持 C++17 的编译器。以下命令在 Windows PowerShell 中，从项目根目录执行：

```powershell
New-Item -ItemType Directory -Force build,results | Out-Null
foreach ($n in 1..4) {
    g++ -std=c++17 -O2 "exp/exp$n/main.cpp" -o "build/exp$n.exe" -lpsapi
    if ($LASTEXITCODE -ne 0) { throw "exp$n 编译失败" }
}
```

本机使用 w64devkit。若终端找不到 `g++`，先执行：

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\w64devkit\bin;" + $env:PATH
```

## 数据与运行

将 `DS2026_学生示例数据.zip` 中的 `exp/` 解压到项目根目录，数据路径为 `exp/expN/data/`。数据集和运行结果不包含在仓库中。

```powershell
# 实验一：计算表达式，显示栈操作过程
.\build\exp1.exe --expr "2 * -(3 + 4)" --trace

# 实验二：编码并保存，再从文件解码
.\build\exp2.exe --train exp/exp2/data/tiny_aaabbc.txt --text aaabbc --save results/sample.huf
.\build\exp2.exe --decode results/sample.huf

# 实验三：查询从 01 经 02 到 08 的最短路线
.\build\exp3.exe --query "distance 01 08 02"

# 实验四：排序性能比较、百万条记录外部排序
.\build\exp4.exe --benchmark results/benchmark
.\build\exp4.exe --external exp/exp4/data/external/arrival_1000000.txt results/external_1000000
```

四个程序均可不带参数运行默认示例。实验一、三支持 `--interactive`，输入 `quit` 退出。

## 测试

```powershell
g++ -std=c++17 -O2 tests/test_mystl.cpp -o build/test_mystl.exe
g++ -std=c++17 -O2 tests/test_huffman.cpp -o build/test_huffman.exe
.\build\test_mystl.exe
.\build\test_huffman.exe
```

`test_mystl` 检查数据结构操作、图算法和排序结果；`test_huffman` 检查编解码、前缀性质和加权码长。
