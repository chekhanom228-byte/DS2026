#define main huffman_entry
#include "../exp/exp2/main.cpp"
#undef main
#include <cassert>
#include <queue>
#include <random>
#include <vector>
int main() {
    std::mt19937 rng(2026);
    for (int trial = 0; trial < 1000; ++trial) {
        std::uint64_t f[26]{};
        std::priority_queue<std::uint64_t, std::vector<std::uint64_t>, std::greater<std::uint64_t>> ref;
        std::string text;
        int alphabet = 1 + static_cast<int>(rng() % 26);
        for (int i = 0; i < alphabet; ++i) {
            f[i] = 1 + rng() % 100;
            ref.push(f[i]);
            text += std::string(static_cast<std::size_t>(f[i]), static_cast<char>('a' + i));
        }
        Huffman h(f);
        auto b = h.encode(text);
        assert(h.decode(b) == text);
        std::uint64_t cost = alphabet == 1 ? f[0] : 0;
        while (ref.size() > 1) {
            auto a = ref.top(); ref.pop();
            auto c = ref.top(); ref.pop();
            cost += a + c; ref.push(a + c);
        }
        assert(b.size() == cost);
        for (int i = 0; i < alphabet; ++i)
            for (int j = 0; j < alphabet; ++j)
                if (i != j) assert(h.table[j].rfind(h.table[i], 0) != 0);
    }
    std::cout << "1000 randomized Huffman roundtrips / prefix-free / optimal weighted cost PASS\n";
}
