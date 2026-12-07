#pragma once
#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <stdexcept>
#include <utility>

namespace mystl {
// This teaching vector owns its storage; no standard container is used.
template <class T> class Vector {
    T *data_ = nullptr;
    std::size_t size_ = 0, cap_ = 0;

  public:
    Vector() = default;
    explicit Vector(std::size_t n, const T &value = T()) { resize(n, value); }
    Vector(const Vector &o) {
        reserve(o.size_);
        for (const auto &x : o)
            push_back(x);
    }
    Vector(Vector &&o) noexcept : data_(o.data_), size_(o.size_), cap_(o.cap_) {
        o.data_ = nullptr;
        o.size_ = o.cap_ = 0;
    }
    Vector &operator=(Vector o) noexcept {
        swap(o);
        return *this;
    }
    ~Vector() { delete[] data_; }
    void swap(Vector &o) noexcept {
        std::swap(data_, o.data_);
        std::swap(size_, o.size_);
        std::swap(cap_, o.cap_);
    }
    void reserve(std::size_t n) {
        if (n <= cap_)
            return;
        T *p = new T[n];
        try {
            for (std::size_t i = 0; i < size_; ++i)
                p[i] = data_[i];
        } catch (...) {
            delete[] p;
            throw;
        }
        delete[] data_;
        data_ = p;
        cap_ = n;
    }
    void resize(std::size_t n, const T &v = T()) {
        T copy = v;
        if (n > size_) {
            reserve(n);
            for (std::size_t i = size_; i < n; ++i)
                data_[i] = copy;
        } else {
            for (std::size_t i = n; i < size_; ++i)
                data_[i] = T();
        }
        size_ = n;
    }
    void push_back(const T &x) {
        T copy = x;
        if (size_ == cap_)
            reserve(cap_ ? cap_ * 2 : 4);
        data_[size_++] = std::move(copy);
    }
    void pop_back() {
        if (empty())
            throw std::out_of_range("empty vector");
        data_[--size_] = T();
    }
    void clear() { resize(0); }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    std::size_t capacity() const { return cap_; }
    T &operator[](std::size_t i) { return data_[i]; }
    const T &operator[](std::size_t i) const { return data_[i]; }
    T &at(std::size_t i) {
        if (i >= size_)
            throw std::out_of_range("vector index");
        return data_[i];
    }
    T &back() {
        if (empty())
            throw std::out_of_range("empty vector");
        return data_[size_ - 1];
    }
    const T &back() const {
        if (empty())
            throw std::out_of_range("empty vector");
        return data_[size_ - 1];
    }
    T *begin() { return data_; }
    T *end() { return size_ ? data_ + size_ : data_; }
    const T *begin() const { return data_; }
    const T *end() const { return size_ ? data_ + size_ : data_; }
};

template <class T> class List {
    struct Node {
        T value;
        Node *prev;
        Node *next;
        Node(const T &v, Node *p = nullptr, Node *n = nullptr) : value(v), prev(p), next(n) {}
    };
    Node *head_ = nullptr;
    Node *tail_ = nullptr;
    std::size_t n_ = 0;

  public:
    List() = default;
    List(const List &o) {
        for (Node *p = o.head_; p; p = p->next)
            push_back(p->value);
    }
    List &operator=(List o) {
        std::swap(head_, o.head_);
        std::swap(tail_, o.tail_);
        std::swap(n_, o.n_);
        return *this;
    }
    ~List() { clear(); }
    void clear() {
        while (head_) {
            Node *p = head_;
            head_ = head_->next;
            delete p;
        }
        tail_ = nullptr;
        n_ = 0;
    }
    void push_back(const T &v) {
        Node *p = new Node(v, tail_);
        if (tail_)
            tail_->next = p;
        else
            head_ = p;
        tail_ = p;
        ++n_;
    }
    void push_front(const T &v) {
        Node *p = new Node(v, nullptr, head_);
        if (head_)
            head_->prev = p;
        else
            tail_ = p;
        head_ = p;
        ++n_;
    }
    T pop_front() {
        if (!head_)
            throw std::out_of_range("empty list");
        Node *p = head_;
        T v = p->value;
        head_ = p->next;
        if (head_)
            head_->prev = nullptr;
        else
            tail_ = nullptr;
        delete p;
        --n_;
        return v;
    }
    T pop_back() {
        if (!tail_)
            throw std::out_of_range("empty list");
        Node *p = tail_;
        T v = p->value;
        tail_ = p->prev;
        if (tail_)
            tail_->next = nullptr;
        else
            head_ = nullptr;
        delete p;
        --n_;
        return v;
    }
    T &front() {
        if (!head_)
            throw std::out_of_range("empty list");
        return head_->value;
    }
    T &back() {
        if (!tail_)
            throw std::out_of_range("empty list");
        return tail_->value;
    }
    bool erase(const T &v) {
        for (Node *p = head_; p; p = p->next)
            if (p->value == v) {
                if (p->prev)
                    p->prev->next = p->next;
                else
                    head_ = p->next;
                if (p->next)
                    p->next->prev = p->prev;
                else
                    tail_ = p->prev;
                delete p;
                --n_;
                return true;
            }
        return false;
    }
    bool contains(const T &v) const {
        for (Node *p = head_; p; p = p->next)
            if (p->value == v)
                return true;
        return false;
    }
    bool empty() const { return !n_; }
    std::size_t size() const { return n_; }
};
template <class T> class Stack {
    Vector<T> a_;

  public:
    void push(const T &v) { a_.push_back(v); }
    T pop() {
        T v = a_.back();
        a_.pop_back();
        return v;
    }
    T &top() { return a_.back(); }
    bool empty() const { return a_.empty(); }
    std::size_t size() const { return a_.size(); }
    const Vector<T> &values() const { return a_; }
};
template <class T> class Queue {
    List<T> a_;

  public:
    void push(const T &v) { a_.push_back(v); }
    T pop() { return a_.pop_front(); }
    T &front() { return a_.front(); }
    bool empty() const { return a_.empty(); }
    std::size_t size() const { return a_.size(); }
};
class Bitmap {
    Vector<unsigned char> bytes_;
    std::size_t bits_ = 0;

  public:
    void push(bool bit) {
        if (bits_ % 8 == 0)
            bytes_.push_back(0);
        if (bit)
            bytes_[bits_ / 8] |= static_cast<unsigned char>(1u << (7 - bits_ % 8));
        ++bits_;
    }
    bool get(std::size_t i) const {
        if (i >= bits_)
            throw std::out_of_range("bitmap index");
        return (bytes_[i / 8] >> (7 - i % 8)) & 1;
    }
    void set(std::size_t i, bool b) {
        if (i >= bits_)
            throw std::out_of_range("bitmap index");
        auto mask = static_cast<unsigned char>(1u << (7 - i % 8));
        if (b)
            bytes_[i / 8] |= mask;
        else
            bytes_[i / 8] &= static_cast<unsigned char>(~mask);
    }
    std::size_t size() const { return bits_; }
    const Vector<unsigned char> &bytes() const { return bytes_; }
};
template <class T> struct BinaryNode {
    T value;
    BinaryNode *left = nullptr;
    BinaryNode *right = nullptr;
    explicit BinaryNode(const T &v) : value(v) {}
};
template <class T> class BinaryTree {
  public:
    using Node = BinaryNode<T>;
    Node *root = nullptr;
    BinaryTree() = default;
    BinaryTree(const BinaryTree &) = delete;
    BinaryTree &operator=(const BinaryTree &) = delete;
    static void destroy(Node *p) {
        if (p) {
            destroy(p->left);
            destroy(p->right);
            delete p;
        }
    }
    ~BinaryTree() { destroy(root); }
    template <class F> static void inorder(Node *p, F f) {
        if (p) {
            inorder(p->left, f);
            f(p->value);
            inorder(p->right, f);
        }
    }
};
template <class T, class Less = std::less<T>> class BinaryHeap {
    Vector<T> a_;
    Less less_;

  public:
    explicit BinaryHeap(Less less = Less()) : less_(less) {}
    bool empty() const { return a_.empty(); }
    std::size_t size() const { return a_.size(); }
    const T &top() const {
        if (empty())
            throw std::out_of_range("empty heap");
        return a_[0];
    }
    void push(const T &v) {
        a_.push_back(v);
        std::size_t i = a_.size() - 1;
        while (i && less_(a_[i], a_[(i - 1) / 2])) {
            std::swap(a_[i], a_[(i - 1) / 2]);
            i = (i - 1) / 2;
        }
    }
    T pop() {
        T v = top();
        a_[0] = a_.back();
        a_.pop_back();
        std::size_t i = 0;
        while (2 * i + 1 < a_.size()) {
            std::size_t c = 2 * i + 1;
            if (c + 1 < a_.size() && less_(a_[c + 1], a_[c]))
                ++c;
            if (!less_(a_[c], a_[i]))
                break;
            std::swap(a_[c], a_[i]);
            i = c;
        }
        return v;
    }
};
template <class T, class Less = std::less<T>> class LeftistHeap {
    struct Node {
        T value;
        Node *l = nullptr;
        Node *r = nullptr;
        int rank = 1;
        explicit Node(const T &v) : value(v) {}
    };
    Node *root_ = nullptr;
    std::size_t n_ = 0;
    Less less_;
    static int rank(Node *n) { return n ? n->rank : 0; }
    Node *merge(Node *a, Node *b) {
        if (!a)
            return b;
        if (!b)
            return a;
        if (less_(b->value, a->value))
            std::swap(a, b);
        a->r = merge(a->r, b);
        if (rank(a->l) < rank(a->r))
            std::swap(a->l, a->r);
        a->rank = rank(a->r) + 1;
        return a;
    }
    static void destroy(Node *p) {
        if (p) {
            destroy(p->l);
            destroy(p->r);
            delete p;
        }
    }

  public:
    LeftistHeap() = default;
    LeftistHeap(const LeftistHeap &) = delete;
    LeftistHeap &operator=(const LeftistHeap &) = delete;
    ~LeftistHeap() { destroy(root_); }
    void push(const T &v) {
        root_ = merge(root_, new Node(v));
        ++n_;
    }
    T pop() {
        if (!root_)
            throw std::out_of_range("empty heap");
        Node *p = root_;
        T v = p->value;
        root_ = merge(p->l, p->r);
        delete p;
        --n_;
        return v;
    }
    void meld(LeftistHeap &o) {
        if (this == &o)
            return;
        root_ = merge(root_, o.root_);
        n_ += o.n_;
        o.root_ = nullptr;
        o.n_ = 0;
    }
    bool empty() const { return !root_; }
    std::size_t size() const { return n_; }
};
} // namespace mystl
