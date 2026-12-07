#pragma once
#include "sequence.hpp"
#include <cstdint>
namespace mystl {
// Linear probing with tombstones. Rehash also removes accumulated tombstones.
class HashMap {
    struct Slot {
        int key = 0, value = 0;
        unsigned char state = 0;
    };
    Vector<Slot> a_{16};
    std::size_t n_ = 0, used_ = 0;
    static std::size_t hash(int k) { return static_cast<std::uint32_t>(k) * 2654435761u; }
    void rehash() {
        Vector<Slot> old = std::move(a_);
        a_ = Vector<Slot>(old.size() * 2);
        n_ = used_ = 0;
        for (auto &s : old)
            if (s.state == 1)
                put(s.key, s.value);
    }

  public:
    void put(int key, int value) {
        if ((used_ + 1) * 10 >= a_.size() * 7)
            rehash();
        std::size_t i = hash(key) % a_.size(), dead = a_.size();
        while (a_[i].state) {
            if (a_[i].state == 1 && a_[i].key == key) {
                a_[i].value = value;
                return;
            }
            if (a_[i].state == 2 && dead == a_.size())
                dead = i;
            i = (i + 1) % a_.size();
        }
        if (dead != a_.size())
            i = dead;
        else
            ++used_;
        a_[i] = {key, value, 1};
        ++n_;
    }
    const int *get(int key) const {
        std::size_t i = hash(key) % a_.size();
        while (a_[i].state) {
            if (a_[i].state == 1 && a_[i].key == key)
                return &a_[i].value;
            i = (i + 1) % a_.size();
        }
        return nullptr;
    }
    bool erase(int key) {
        std::size_t i = hash(key) % a_.size();
        while (a_[i].state) {
            if (a_[i].state == 1 && a_[i].key == key) {
                a_[i].state = 2;
                --n_;
                return true;
            }
            i = (i + 1) % a_.size();
        }
        return false;
    }
    std::size_t size() const { return n_; }
};
class SkipList {
    static constexpr int MAX = 20;
    struct Node {
        int key, value;
        Node *next[MAX]{};
        Node(int k, int v) : key(k), value(v) {}
    };
    Node *head_ = new Node(0, 0);
    int level_ = 1;
    std::size_t n_ = 0;
    std::uint32_t seed_ = 2026;
    int randomLevel() {
        int l = 1;
        while (l < MAX) {
            seed_ ^= seed_ << 13;
            seed_ ^= seed_ >> 17;
            seed_ ^= seed_ << 5;
            if (seed_ & 1)
                break;
            ++l;
        }
        return l;
    }

  public:
    SkipList() = default;
    SkipList(const SkipList &) = delete;
    SkipList &operator=(const SkipList &) = delete;
    ~SkipList() {
        while (head_) {
            Node *q = head_->next[0];
            delete head_;
            head_ = q;
        }
    }
    const int *get(int k) const {
        Node *p = head_;
        for (int i = level_ - 1; i >= 0; --i)
            while (p->next[i] && p->next[i]->key < k)
                p = p->next[i];
        p = p->next[0];
        return p && p->key == k ? &p->value : nullptr;
    }
    void put(int k, int v) {
        Node *update[MAX];
        Node *p = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (p->next[i] && p->next[i]->key < k)
                p = p->next[i];
            update[i] = p;
        }
        p = p->next[0];
        if (p && p->key == k) {
            p->value = v;
            return;
        }
        int l = randomLevel();
        for (int i = level_; i < l; ++i)
            update[i] = head_;
        level_ = std::max(level_, l);
        p = new Node(k, v);
        for (int i = 0; i < l; ++i) {
            p->next[i] = update[i]->next[i];
            update[i]->next[i] = p;
        }
        ++n_;
    }
    bool erase(int k) {
        Node *update[MAX];
        Node *p = head_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (p->next[i] && p->next[i]->key < k)
                p = p->next[i];
            update[i] = p;
        }
        p = p->next[0];
        if (!p || p->key != k)
            return false;
        for (int i = 0; i < level_; ++i)
            if (update[i]->next[i] == p)
                update[i]->next[i] = p->next[i];
        delete p;
        while (level_ > 1 && !head_->next[level_ - 1])
            --level_;
        --n_;
        return true;
    }
    std::size_t size() const { return n_; }
    bool validate() const {
        for (int i = 0; i < level_; ++i)
            for (Node *p = head_->next[i]; p && p->next[i]; p = p->next[i])
                if (p->key >= p->next[i]->key)
                    return false;
        return true;
    }
};
} // namespace mystl
