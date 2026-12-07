#include "../../mystl/console.hpp"
#include "../../mystl/sequence.hpp"
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using mystl::Stack;
struct Result {
    double value;
    std::string rpn;
};
int priority(char c) {
    return c == '~' || c == '#' ? 3 : c == '*' || c == '/' ? 2 : c == '+' || c == '-' ? 1 : 0;
}
Result evaluate(const std::string &text, bool trace = false) {
    Stack<double> values;
    Stack<char> ops;
    std::string rpn;
    bool need = true, any = false;
    auto show = [&](const std::string &action) {
        if (!trace)
            return;
        std::cout << action << " | values:";
        for (auto v : values.values())
            std::cout << ' ' << v;
        std::cout << " | ops:";
        for (auto c : ops.values())
            std::cout << ' ' << c;
        std::cout << '\n';
    };
    auto reduce = [&]() {
        char c = ops.pop();
        if (c == '(')
            throw std::runtime_error("括号不匹配");
        if (values.empty())
            throw std::runtime_error("缺操作数");
        double b = values.pop(), v = b;
        if (c == '~')
            v = -b;
        else if (c != '#') {
            if (values.empty())
                throw std::runtime_error("缺操作数");
            double a = values.pop();
            if (c == '+')
                v = a + b;
            else if (c == '-')
                v = a - b;
            else if (c == '*')
                v = a * b;
            else {
                if (b == 0)
                    throw std::runtime_error("除零错误");
                v = a / b;
            }
        }
        if (!std::isfinite(v))
            throw std::runtime_error("数值溢出");
        values.push(v);
        rpn += (c == '~' ? "neg" : c == '#' ? "pos" : std::string(1, c)) + " ";
        show("归约 " + std::string(1, c));
    };
    for (std::size_t i = 0; i < text.size();) {
        unsigned char ch = text[i];
        if (std::isspace(ch)) {
            ++i;
            continue;
        }
        any = true;
        if (std::isdigit(ch) || ch == '.') {
            if (!need)
                throw std::runtime_error("缺运算符");
            std::size_t start = i;
            int dots = 0, digits = 0;
            while (i < text.size() &&
                   (std::isdigit(static_cast<unsigned char>(text[i])) || text[i] == '.')) {
                if (text[i] == '.')
                    ++dots;
                else
                    ++digits;
                ++i;
            }
            if (dots > 1 || !digits)
                throw std::runtime_error("非法数值");
            std::string token = text.substr(start, i - start);
            double v;
            try {
                v = std::stod(token);
            } catch (...) {
                throw std::runtime_error("非法或溢出的数值");
            }
            values.push(v);
            rpn += token + " ";
            need = false;
            show("数值入栈 " + token);
            continue;
        }
        char c = text[i++];
        if (c == '(') {
            if (!need)
                throw std::runtime_error("缺运算符");
            ops.push(c);
            show("左括号入栈");
        } else if (c == ')') {
            if (need)
                throw std::runtime_error("缺操作数或空括号");
            while (!ops.empty() && ops.top() != '(')
                reduce();
            if (ops.empty())
                throw std::runtime_error("括号不匹配");
            ops.pop();
            show("移除括号");
            need = false;
        } else if (c == '+' || c == '-' || c == '*' || c == '/') {
            if (need) {
                if (c != '+' && c != '-')
                    throw std::runtime_error("缺操作数");
                ops.push(c == '-' ? '~' : '#');
                show("一元运算符入栈");
            } else {
                while (!ops.empty() && ops.top() != '(' && priority(ops.top()) >= priority(c))
                    reduce();
                ops.push(c);
                need = true;
                show("二元运算符入栈");
            }
        } else
            throw std::runtime_error("非法字符: " + std::string(1, c));
    }
    if (!any)
        throw std::runtime_error("空表达式");
    if (need)
        throw std::runtime_error("缺操作数");
    while (!ops.empty())
        reduce();
    if (values.size() != 1)
        throw std::runtime_error("语法错误");
    return {values.pop(), rpn};
}
void run(const std::string &s, bool trace) {
    std::cout << "表达式: " << s << '\n';
    try {
        auto r = evaluate(s, trace);
        std::cout << "结果: " << std::setprecision(15) << r.value << "\nRPN: " << r.rpn << '\n';
    } catch (const std::exception &e) {
        std::cout << "错误: " << e.what() << '\n';
    }
}
int main(int argc, char **argv) {
    mystl::configureConsole();
    try {
        bool trace = false;
        std::string file, expr;
        bool interactive = false;
        for (int i = 1; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--trace")
                trace = true;
            else if (a == "--interactive")
                interactive = true;
            else if (a == "--file" && i + 1 < argc)
                file = argv[++i];
            else if (a == "--expr" && i + 1 < argc)
                expr = argv[++i];
            else
                throw std::runtime_error(
                    "用法: --expr 表达式 | --file 文件 | --interactive [--trace]");
        }
        if (!file.empty()) {
            std::ifstream in(file);
            if (!in)
                throw std::runtime_error("无法打开文件");
            std::string s;
            while (std::getline(in, s))
                run(s, trace);
        } else if (interactive) {
            std::cout << "每行一个表达式，quit 退出。\n";
            std::string s;
            while (std::getline(std::cin, s) && s != "quit")
                run(s, trace);
        } else if (!expr.empty())
            run(expr, trace);
        else
            for (auto s : {"2 + 3 * (4 - 1)", "8 / 4 / 2", "10.5 + 0.5", "1 / (2 - 2)", "(1 + 2",
                           "3 +", "2 + a", "2 * -(3 + 4)"})
                run(s, trace);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
