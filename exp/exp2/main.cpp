#include "../../mystl/console.hpp"
#include "../../mystl/sequence.hpp"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
using mystl::Bitmap;
using mystl::Vector;
struct Letter {
    std::uint64_t weight;
    int letter;
    int order;
};
using Node = mystl::BinaryNode<Letter>;
struct Less {
    bool operator()(Node *a, Node *b) const {
        return a->value.weight != b->value.weight ? a->value.weight < b->value.weight
                                                  : a->value.order < b->value.order;
    }
};
std::string filter(const std::string &s) {
    std::string out;
    for (unsigned char c : s) {
        if (c >= 'A' && c <= 'Z')
            c += 32;
        if (c >= 'a' && c <= 'z')
            out += static_cast<char>(c);
    }
    return out;
}
std::string readText(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw std::runtime_error("无法打开: " + mystl::displayPath(path));
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
std::uint64_t checksum(const std::string &s) {
    std::uint64_t h = 14695981039346656037ull;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}
class Huffman {
    mystl::BinaryTree<Letter> tree_;
    void codes(Node *p, const std::string &prefix) {
        if (p->value.letter >= 0) {
            table[p->value.letter] = prefix.empty() ? "0" : prefix;
            return;
        }
        codes(p->left, prefix + "0");
        codes(p->right, prefix + "1");
    }

  public:
    std::uint64_t freq[26]{};
    std::string table[26];
    explicit Huffman(const std::uint64_t *f) {
        mystl::BinaryHeap<Node *, Less> heap;
        int order = 0;
        for (int i = 0; i < 26; ++i) {
            freq[i] = f[i];
            if (f[i])
                heap.push(new Node({f[i], i, order++}));
        }
        if (heap.empty())
            throw std::runtime_error("空语料：没有英文字母");
        while (heap.size() > 1) {
            Node *a = heap.pop();
            Node *b = heap.pop();
            Node *p = new Node({a->value.weight + b->value.weight, -1, order++});
            p->left = a;
            p->right = b;
            heap.push(p);
        }
        tree_.root = heap.pop();
        codes(tree_.root, "");
    }
    Bitmap encode(const std::string &raw) const {
        Bitmap bits;
        for (char c : filter(raw)) {
            if (table[c - 'a'].empty())
                throw std::runtime_error("码表未收录字母: " + std::string(1, c));
            for (char b : table[c - 'a'])
                bits.push(b == '1');
        }
        return bits;
    }
    std::string decode(const Bitmap &bits) const {
        std::string s;
        Node *root = tree_.root;
        Node *p = root;
        if (root->value.letter >= 0) {
            for (std::size_t i = 0; i < bits.size(); ++i) {
                if (bits.get(i))
                    throw std::runtime_error("单字母码表只接受 0");
                s += static_cast<char>('a' + root->value.letter);
            }
            return s;
        }
        for (std::size_t i = 0; i < bits.size(); ++i) {
            p = bits.get(i) ? p->right : p->left;
            if (!p)
                throw std::runtime_error("非法位串");
            if (p->value.letter >= 0) {
                s += static_cast<char>('a' + p->value.letter);
                p = root;
            }
        }
        if (p != root)
            throw std::runtime_error("位串截断：结尾不是完整码字");
        return s;
    }
    void print() const {
        for (int i = 0; i < 26; ++i)
            if (freq[i])
                std::cout << static_cast<char>('a' + i) << ' ' << freq[i] << ' ' << table[i]
                          << '\n';
    }
};
void u64write(std::ostream &out, std::uint64_t v) {
    for (int i = 0; i < 8; ++i)
        out.put(static_cast<char>((v >> (i * 8)) & 255));
}
std::uint64_t u64read(std::istream &in) {
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        int c = in.get();
        if (c == EOF)
            throw std::runtime_error("文件截断");
        v |= std::uint64_t(c) << (i * 8);
    }
    return v;
}
void save(const std::string &path, const Huffman &h, const Bitmap &b, const std::string &decoded) {
    std::ofstream out(path, std::ios::binary);
    if (!out)
        throw std::runtime_error("无法写入文件");
    out.write("DSHF0001", 8);
    for (auto f : h.freq)
        u64write(out, f);
    u64write(out, b.size());
    u64write(out, decoded.size());
    u64write(out, checksum(decoded));
    for (auto c : b.bytes())
        out.put(static_cast<char>(c));
    if (!out)
        throw std::runtime_error("写入失败");
    std::cout << "已保存 " << mystl::displayPath(path) << "，头部 240 字节，有效载荷 " << b.size() << " 位\n";
}
void load(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw std::runtime_error("无法打开文件");
    char magic[8];
    in.read(magic, 8);
    if (in.gcount() != 8 || std::string(magic, 8) != "DSHF0001")
        throw std::runtime_error("非法文件头");
    std::uint64_t f[26], sum = 0;
    for (auto &v : f) {
        v = u64read(in);
        if (v > UINT64_MAX - sum)
            throw std::runtime_error("频数溢出");
        sum += v;
    }
    auto n = u64read(in), len = u64read(in), hash = u64read(in);
    if (n > 1000000000ull || len > n)
        throw std::runtime_error("非法或过大的长度");
    Bitmap b;
    for (std::uint64_t i = 0; i < n; i += 8) {
        int c = in.get();
        if (c == EOF)
            throw std::runtime_error("文件截断");
        unsigned count = static_cast<unsigned>(std::min<std::uint64_t>(8, n - i));
        for (unsigned j = 0; j < count; ++j)
            b.push((c >> (7 - j)) & 1);
        if (count < 8 && (c & ((1 << (8 - count)) - 1)))
            throw std::runtime_error("非法填充位");
    }
    if (in.get() != EOF)
        throw std::runtime_error("文件包含多余字节");
    Huffman h(f);
    std::string s = h.decode(b);
    if (s.size() != len || checksum(s) != hash)
        throw std::runtime_error("校验失败：内容损坏或截断");
    std::cout << "重新读入解码: " << s << "\n有效位数: " << b.size() << '\n';
}
void demonstrate(const std::string &training, const std::string &text,
                 const std::string &output = "") {
    std::uint64_t f[26]{};
    for (char c : filter(training))
        ++f[c - 'a'];
    Huffman h(f);
    h.print();
    auto b = h.encode(text);
    std::cout << "编码: ";
    for (std::size_t i = 0; i < b.size(); ++i)
        std::cout << b.get(i);
    std::string decoded = h.decode(b);
    if (decoded != filter(text))
        throw std::runtime_error("回验失败");
    std::cout << "\n有效位数: " << b.size() << "\n解码: " << decoded << '\n';
    if (!output.empty())
        save(output, h, b, decoded);
}
int main(int argc, char **argv) {
    mystl::configureConsole();
    try {
        std::string training, text = "Dream!", freqPath, output, bits;
        bool hasBits = false;
        for (int i = 1; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--decode" && i + 1 < argc) {
                load(argv[++i]);
                return 0;
            }
            if (i + 1 >= argc)
                throw std::runtime_error("参数缺少值");
            std::string v = argv[++i];
            if (a == "--train")
                training = v;
            else if (a == "--text")
                text = v;
            else if (a == "--freq")
                freqPath = v;
            else if (a == "--save")
                output = v;
            else if (a == "--bits") {
                bits = v;
                hasBits = true;
            } else
                throw std::runtime_error("未知参数");
        }
        if (argc == 1) {
            std::cout << "=== aaabbc ===\n";
            demonstrate("aaabbc", "aaabbc");
            std::cout << "=== 单字母 ===\n";
            demonstrate("aaaa", "aa");
            std::cout << "=== 正文统计 ===\n";
            demonstrate(readText("exp/exp2/data/training_letters.txt"), "Dream!");
            return 0;
        }
        std::uint64_t f[26]{};
        if (!freqPath.empty()) {
            std::ifstream in(freqPath);
            if (!in)
                throw std::runtime_error("无法打开频数文件");
            char c;
            std::uint64_t v;
            bool seen[26]{};
            for (int count = 0; count < 26; ++count) {
                if (!(in >> c >> v))
                    throw std::runtime_error("需要完整的 26 项频数");
                if (c < 'a' || c > 'z' || seen[c - 'a'] || v > 1000000000000ull)
                    throw std::runtime_error("频数文件格式错误");
                seen[c - 'a'] = true;
                f[c - 'a'] = v;
            }
            std::string extra;
            if (in >> extra)
                throw std::runtime_error("频数文件含多余字段");
        } else {
            if (training.empty())
                throw std::runtime_error("请指定 --train 或 --freq");
            for (char c : filter(readText(training)))
                ++f[c - 'a'];
        }
        Huffman h(f);
        h.print();
        Bitmap b;
        if (hasBits) {
            for (char c : bits) {
                if (c != '0' && c != '1')
                    throw std::runtime_error("非法位串字符");
                b.push(c == '1');
            }
        } else
            b = h.encode(text);
        std::string s = h.decode(b);
        if (!hasBits && s != filter(text))
            throw std::runtime_error("回验失败");
        std::cout << "编码: ";
        for (std::size_t i = 0; i < b.size(); ++i)
            std::cout << b.get(i);
        std::cout << "\n有效位数: " << b.size() << "\n解码: " << s << '\n';
        std::uint64_t payload = 0, total = 0;
        for (int i = 0; i < 26; ++i) {
            total += f[i];
            payload += f[i] * h.table[i].size();
        }
        std::cout << "训练总字母: " << total << "，训练全文有效载荷: " << payload << " 位\n";
        if (!output.empty())
            save(output, h, b, s);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "错误: " << e.what() << '\n';
        return 1;
    }
}
