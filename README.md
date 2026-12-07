# DS2026 算法与数据结构课程实验

张嘉一 · 人工智能2班 · 2300305239

C++17 实现四个应用、自编数据结构库及全部选做功能。正式求解使用 `mystl/`；标准库容器、排序和优先级队列只出现在测试核对中。标准库的字符串、文件读写、时间、文件系统及资源管理用于辅助工作。

## 1. 打开和编译

在 VS Code 中打开本文件所在的 **DS2026 文件夹**，所有命令从仓库根目录运行。不要只打开某个 main.cpp。此电脑已安装 w64devkit GCC 16.2.0 和 Microsoft C/C++ 扩展。

本机 PowerShell 首次进入终端时执行：

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\w64devkit\bin;" + $env:PATH
chcp 65001
g++ --version
New-Item -ItemType Directory -Force build,results | Out-Null
foreach ($n in 1..4) {
    g++ -std=c++17 -O2 -g -Wall -Wextra -Wpedantic "exp/exp$n/main.cpp" -o "build/exp$n.exe" -lpsapi
    if ($LASTEXITCODE -ne 0) { throw "exp$n 编译失败" }
}
g++ -std=c++17 -O2 -g -Wall -Wextra tests/test_mystl.cpp -o build/test_mystl.exe
g++ -std=c++17 -O2 -g -Wall -Wextra tests/test_huffman.cpp -o build/test_huffman.exe
```

本机 `.vscode/` 已配置四个 Build 任务及四个调试入口。在“运行和调试”中选 `Debug exp1` 等入口，按 F5。配置文件只留本地，不上传。其他电脑安装支持 C++17 的 GCC/Clang 后可按上述命令构建；Linux/macOS 使用 `mkdir -p build results`，去掉 `-lpsapi`，可执行文件可以不加 `.exe`。外排进程峰值工作集只在 Windows 测量，其他系统输出 0 表示未提供该指标。

## 2. 本地数据与提交目录

将教师发放的 `DS2026_学生示例数据.zip` 中 `exp/` 解压合并到本目录。当前电脑已经解压。所有输入 UTF-8，数字为十进制；自定义文件请按任务书保留表头与记录字段。示例数据、排序输出、临时分段均不提交。

```text
DS2026/
  README.md
  .gitignore
  mystl/                 自编结构、图算法及排序算法
  tests/                 两个独立 C++ 验证入口
  exp/
    exp1/main.cpp report.pdf
    exp2/main.cpp report.pdf
    exp3/main.cpp report.pdf
    exp4/main.cpp report.pdf
  build/                 本地可执行文件（忽略）
  results/               本地原始测试和测量结果（忽略）
  reports/               本地 Word 源稿及报告制作/验证辅助文件（忽略）
  .vscode/               本地 IDE 配置（忽略）
```

`exp/expN/data/` 均为本地数据路径。注意事项比数据包 README 更严格，因此本项目不上传任何数据集，包括小样本。程序各有默认演示；实验二至四需要上述本地示例文件。

## 3. 四个实验入口

### 实验一：双栈表达式计算器

```powershell
.\build\exp1.exe
.\build\exp1.exe --file exp/exp1/data/expressions.txt
.\build\exp1.exe --expr "2 * -(3 + 4)" --trace
.\build\exp1.exe --interactive
```

交互模式逐行输入，`quit` 退出。支持多位数、小数、空白、括号、四则运算、一元正负号；输出结果及逆波兰式，`--trace` 显示入栈和归约过程。二元运算符左结合，一元运算符右结合。识别空式、缺操作数、缺运算符、非法字符、括号错误、除零及计算溢出。错误表达式不终止交互或批量处理，所以表达式出错仍可能返回进程退出码 0；检查逐行错误输出。指数记法及隐式乘法不属于输入语法。零除按实际 double 值等于 0 判定，不把很小的非零数视为零。

### 实验二：Huffman 编解码

```powershell
.\build\exp2.exe
.\build\exp2.exe --train exp/exp2/data/training_letters.txt --text "Dream!"
.\build\exp2.exe --train exp/exp2/data/tiny_aaabbc.txt --text aaabbc --save results/sample.huf
.\build\exp2.exe --decode results/sample.huf
.\build\exp2.exe --freq exp/exp2/data/avalon_frequencies.txt --text "Dream!"
.\build\exp2.exe --train exp/exp2/data/tiny_aaabbc.txt --bits 000111110
```

按 ASCII A–Z/a–z 过滤并转小写。小根堆比较 `(频数, 创建序号)`，叶结点按字母序创建，内结点随后编号，保证重新建树确定性。左 0 右 1，单字母固定编码 0。仅频数大于 0 的字母建叶。空语料和码表外字母报错。

选做文件格式：8 字节 `DSHF0001` 标识；26 个 uint64 小端频数；uint64 有效位数、还原字母数、FNV-1a 校验值；随后高位优先的位图字节。头部共 240 字节，末字节的未使用低位必须为 0。解码用频数和相同规则重建树，检查长度、填充、额外字节、截断和校验值。校验值用于发现常见数据损坏，不是密码学安全保证。读取文件最多接受 10 亿有效位，避免异常长度导致无界分配。`--bits` 输入必须只含 0/1；仅凭裸位串无法发现恰好落在码字边界的截断，保存格式中的字母数和校验值弥补这一点。

### 实验三：校园导航

```powershell
.\build\exp3.exe
.\build\exp3.exe --interactive
.\build\exp3.exe --query "distance 01 08 02"
.\build\exp3.exe --map exp/exp3/data/campus_map_unreachable.txt --query "distance 01 15"
.\build\exp3.exe --compare
```

交互指令：

```text
bfs 01 08
distance 01 08
distance 01 08 02
list 01 08 02
close 09 30
distance 01 08
open 09 30
quit
```

`bfs` 为最少路段；`distance` 为矩阵 Dijkstra；`list` 为自编邻接表与小根堆 Dijkstra。后两者可加一个经停点。地点编号保留前导零。封路/恢复同时更新两个方向以及两种表示。无法连接的道路不能封闭，非法编号给出提示。

选做比较按每种表示执行 32×32 全点对查询十轮，独立测量三次取中位数。为便于同进程对照，Graph 对象同时保存两种表示；显示的是各自表示的存储估算，不能当作该进程总内存。邻接表算法用边自身的通行标志筛选，重建路径通过公共地图接口核对距离。默认演示涵盖任务书的所有路线、双向封路恢复、同点和不可达。

### 实验四：内存排序与外部排序

```powershell
.\build\exp4.exe
.\build\exp4.exe --sort quick exp/exp4/data/benchmark/random_1000000.txt results/sorted.txt
.\build\exp4.exe --benchmark results/benchmark
.\build\exp4.exe --external exp/exp4/data/external/arrival_1000000.txt results/external_1000000
.\build\exp4.exe --external exp/exp4/data/external/arrival_10000000.txt results/external_10000000
```

算法名为 `shell / quick / merge / heap / insertion`。排序键为误差绝对值，保留原始编号、工位和有符号误差。INT_MIN 先扩展到 64 位再取负，避免溢出。相等键不要求相对顺序。最近秩位置为 `ceil(p*n)`，超差严格大于 100。空输入输出空清单、统计量记 0。

`--benchmark` 一次完成 39 组：九份输入×四个算法，加三份万条输入的直接插入排序；各组从原始序列复制三次，独立排序、校验并取耗时中位数。导出 39 份完整排序清单及 `benchmark.csv`。计时仅包围排序调用，文件读写、复制输入、结果校验、打印均在外；归并辅助缓冲的分配/释放属于排序调用，包含在计时中。

统计口径：比较次数只统计排序关键字比较；搬移次数按完整记录赋值/复制计数，交换计 3，保存临时值和快排枢轴计 1，写回计 1；不统计容器预分配产生的默认初始化、循环索引和计数器操作。归并缓冲为 `12*n` 字节；希尔/插入/堆列出单记录临时存储 12 字节；快排列出最大递归层数对应的记录及索引估算，不含 ABI 栈帧、返回地址和寄存器溢出。辅助空间字段是算法有效数据估算，不是进程内存实测。

外排每段至多 100,000 条记录，使用自编快排生成分段，释放该段后再处理下一段；归并阶段每段一个候选放入自编小根堆。唯一编号检查另用 n 位位图（千万条约 1.25 MB），不保存全量记录。临时文件会保留在指定目录供验收。请为每次独立实验使用单独输出目录。

外排 `total_ms` 包括输入、分段排序/写入、归并及最终输出关闭，不含后续独立验收脚本。`peak_working_set_bytes` 是该进程从启动起的 Windows 峰值工作集；每个规模分别启动进程。`temp_bytes` 是所有分段文件的字节数之和，不含原输入和最终输出。文件关闭不等于强制物理磁盘同步，耗时受到系统缓存影响。内部校验为条数、顺序及记录指纹；另做了独立逐条原记录核对，结果见报告。

## 4. 自编库清单及验证入口

| 文件 | 已实现结构 / 功能 | 验证 |
|---|---|---|
| sequence.hpp | 动态向量、双向列表、栈、链式队列、位图 | 扩容、深拷贝、别名追加、首尾操作、FIFO、位跨字节 |
| sequence.hpp | 二叉树结点及拥有型树、中序遍历、完全二叉小根堆、左式堆 | Huffman 树和编解码；堆升序弹出；左式堆合并 |
| search_trees.hpp | BST、AVL、伸展树、左倾红黑树、最小度数 3 的 B 树 | 各 20,000 次随机增删查，与 std::set 核对并逐步检查结构不变量 |
| dictionary.hpp | 线性探测散列表（墓碑、扩容）、跳表 | 各 15,000 次随机插入/更新/删除/查询，与 std::map 核对 |
| graph.hpp | 邻接矩阵、邻接表、BFS、两种 Dijkstra、路径还原 | 所有地点对与独立 Floyd-Warshall 核对、最少边数、封路及恢复 |
| sort.hpp | 希尔（2^k−1）、三路快排、自底向上归并、堆排、直接插入 | std::sort 对照；空、单个、逆序、相等键、整数边界及完整记录检查 |

树为整数集合接口 `insert/erase/contains/validate`；字典为整数键值接口 `put/get/erase/size`。这些教学实现没有将标准库容器包一层作为底层。AVL 验证高度与平衡因子；红黑树验证根黑、无红红、左倾及黑高；B 树验证结点容量、有序分隔和叶深度一致。伸展树查找会调整树形。

```powershell
.\build\test_mystl.exe
.\build\test_huffman.exe
```

第二个入口使用 1,000 组随机频数核对编解码、前缀性质和最优加权码长。标准库优先级队列仅作为独立测试基准。

## 5. 关键验收结果

- 计算器：`2+3*(4-1)=11`、`8/4/2=1`、`2*-(3+4)=-14`；错误后可继续。
- Huffman：`aaabbc` 为 9 位；演讲参考频数合计 6,801，全文有效载荷 28,550 位；单字母和空语料分支已测。
- 导航：BFS 2 段 440 米；最短距离 3 段 310 米；经停 02 为 5 段 385 米；封闭 09—30 后 440 米，恢复后 310 米。
- 百万条：P50=41、P95=115、P99=156、MAX=1332、OUT=88122。
- 千万条外排：100 段；P50=41、P95=115、P99=156、MAX=1358、OUT=877498。百万与千万的完整输出均逐字段独立核对原始记录，未发现丢失、重复或更改。

四份报告包含算法设计、复杂度、实测结果、边界处理和问题分析。本地 `results/` 保存原始日志和计时数据。性能只代表本机此次运行，不是算法在所有硬件/分布上的保证。

## 6. 学习与验收演示顺序

先运行四个默认入口，确认能解释各项输出；再逐一运行上面的选做命令。阅读代码建议顺序：Vector → Stack/Queue → 计算器 → BinaryHeap/BinaryTree/Bitmap → Huffman → Graph → Sort → 扩展搜索树与字典。

需要能解释：为什么同级二元运算使用 `>=` 归约；为什么同权 Huffman 码字可变而总代价不变；为什么 BFS 不能最小化带权距离；为什么直接插入在近乎有序数据上可能比希尔更快；为什么快排三路划分有利于重复误差；为什么外排必须把 I/O 算入时间。报告末尾心得部分按本项目的技术问题撰写，提交前请结合自己理解检查措辞。

## 7. 提交检查

截止：2027-01-08 22:00，北京时间。只提交 README、源码/头文件、测试源码和四份 `report.pdf`，不提交 IDE 项目、数据、可执行文件、中间文件或报告 Word 源稿。`.gitignore` 已排除本地内容。

公开仓库：https://github.com/chekhanom228-byte/DS2026 。教师可直接访问代码和四份报告。正式提交时请在课程平台填写该仓库链接，并按课程要求记录最终提交号；仓库上传不等同于课程平台提交。
