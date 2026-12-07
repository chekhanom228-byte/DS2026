#pragma once
#include "sequence.hpp"
#include <limits>
namespace mystl {
// Integer sets expose insert/erase/contains and structural validation.
class BST {
  protected:
    struct Node {
        int key;
        Node *l = nullptr;
        Node *r = nullptr;
        explicit Node(int k) : key(k) {}
    };
    Node *root_ = nullptr;
    static void free(Node *p) {
        if (p) {
            free(p->l);
            free(p->r);
            delete p;
        }
    }
    static Node *remove(Node *p, int k) {
        if (!p)
            return p;
        if (k < p->key)
            p->l = remove(p->l, k);
        else if (k > p->key)
            p->r = remove(p->r, k);
        else {
            if (!p->l || !p->r) {
                Node *q = p->l ? p->l : p->r;
                delete p;
                return q;
            }
            Node *q = p->r;
            while (q->l)
                q = q->l;
            p->key = q->key;
            p->r = remove(p->r, q->key);
        }
        return p;
    }
    static bool valid(Node *p, long long lo, long long hi) {
        return !p ||
               (lo < p->key && p->key < hi && valid(p->l, lo, p->key) && valid(p->r, p->key, hi));
    }

  public:
    BST() = default;
    BST(const BST &) = delete;
    BST &operator=(const BST &) = delete;
    virtual ~BST() { free(root_); }
    bool contains(int k) const {
        Node *p = root_;
        while (p && p->key != k)
            p = k < p->key ? p->l : p->r;
        return p;
    }
    void insert(int k) {
        Node **p = &root_;
        while (*p) {
            if ((*p)->key == k)
                return;
            p = k < (*p)->key ? &(*p)->l : &(*p)->r;
        }
        *p = new Node(k);
    }
    void erase(int k) { root_ = remove(root_, k); }
    bool validate() const {
        return valid(root_, std::numeric_limits<long long>::min(),
                     std::numeric_limits<long long>::max());
    }
};
class AVL {
    struct Node {
        int k, h = 1;
        Node *l = nullptr;
        Node *r = nullptr;
        explicit Node(int v) : k(v) {}
    };
    Node *root_ = nullptr;
    static int h(Node *p) { return p ? p->h : 0; }
    static void fix(Node *p) { p->h = 1 + std::max(h(p->l), h(p->r)); }
    static Node *right(Node *p) {
        Node *q = p->l;
        p->l = q->r;
        q->r = p;
        fix(p);
        fix(q);
        return q;
    }
    static Node *left(Node *p) {
        Node *q = p->r;
        p->r = q->l;
        q->l = p;
        fix(p);
        fix(q);
        return q;
    }
    static Node *balance(Node *p) {
        if (!p)
            return p;
        fix(p);
        if (h(p->l) - h(p->r) > 1) {
            if (h(p->l->l) < h(p->l->r))
                p->l = left(p->l);
            return right(p);
        }
        if (h(p->r) - h(p->l) > 1) {
            if (h(p->r->r) < h(p->r->l))
                p->r = right(p->r);
            return left(p);
        }
        return p;
    }
    static Node *put(Node *p, int k) {
        if (!p)
            return new Node(k);
        if (k < p->k)
            p->l = put(p->l, k);
        else if (k > p->k)
            p->r = put(p->r, k);
        return balance(p);
    }
    static Node *del(Node *p, int k) {
        if (!p)
            return p;
        if (k < p->k)
            p->l = del(p->l, k);
        else if (k > p->k)
            p->r = del(p->r, k);
        else {
            if (!p->l || !p->r) {
                Node *q = p->l ? p->l : p->r;
                delete p;
                return q;
            }
            Node *q = p->r;
            while (q->l)
                q = q->l;
            p->k = q->k;
            p->r = del(p->r, q->k);
        }
        return balance(p);
    }
    static void free(Node *p) {
        if (p) {
            free(p->l);
            free(p->r);
            delete p;
        }
    }
    static int check(Node *p, long long lo, long long hi) {
        if (!p)
            return 0;
        if (p->k <= lo || p->k >= hi)
            return -1;
        int a = check(p->l, lo, p->k), b = check(p->r, p->k, hi);
        if (a < 0 || b < 0 || std::abs(a - b) > 1 || p->h != 1 + std::max(a, b))
            return -1;
        return p->h;
    }

  public:
    AVL() = default;
    AVL(const AVL &) = delete;
    AVL &operator=(const AVL &) = delete;
    ~AVL() { free(root_); }
    void insert(int k) { root_ = put(root_, k); }
    void erase(int k) { root_ = del(root_, k); }
    bool contains(int k) const {
        Node *p = root_;
        while (p && p->k != k)
            p = k < p->k ? p->l : p->r;
        return p;
    }
    bool validate() const { return check(root_, LLONG_MIN, LLONG_MAX) >= 0; }
};
class SplayTree : public BST {
    static Node *right(Node *p) {
        Node *q = p->l;
        p->l = q->r;
        q->r = p;
        return q;
    }
    static Node *left(Node *p) {
        Node *q = p->r;
        p->r = q->l;
        q->l = p;
        return q;
    }
    static Node *splay(Node *p, int k) {
        if (!p || p->key == k)
            return p;
        if (k < p->key) {
            if (!p->l)
                return p;
            if (k < p->l->key) {
                p->l->l = splay(p->l->l, k);
                p = right(p);
            } else if (k > p->l->key) {
                p->l->r = splay(p->l->r, k);
                if (p->l->r)
                    p->l = left(p->l);
            }
            return p->l ? right(p) : p;
        }
        if (!p->r)
            return p;
        if (k > p->r->key) {
            p->r->r = splay(p->r->r, k);
            p = left(p);
        } else if (k < p->r->key) {
            p->r->l = splay(p->r->l, k);
            if (p->r->l)
                p->r = right(p->r);
        }
        return p->r ? left(p) : p;
    }

  public:
    bool contains(int k) {
        root_ = splay(root_, k);
        return root_ && root_->key == k;
    }
    void insert(int k) {
        if (contains(k))
            return;
        Node *p = new Node(k);
        if (!root_) {
            root_ = p;
            return;
        }
        if (k < root_->key) {
            p->l = root_->l;
            p->r = root_;
            root_->l = nullptr;
        } else {
            p->r = root_->r;
            p->l = root_;
            root_->r = nullptr;
        }
        root_ = p;
    }
    void erase(int k) {
        if (!contains(k))
            return;
        Node *p = root_;
        if (!p->l)
            root_ = p->r;
        else {
            root_ = splay(p->l, k);
            root_->r = p->r;
        }
        delete p;
    }
};
// Left-leaning red-black tree: equivalent 2-3 tree representation.
class RedBlackTree {
    struct Node {
        int k;
        bool red = true;
        Node *l = nullptr;
        Node *r = nullptr;
        explicit Node(int v) : k(v) {}
    };
    Node *root_ = nullptr;
    static bool red(Node *p) { return p && p->red; }
    static Node *left(Node *p) {
        Node *q = p->r;
        p->r = q->l;
        q->l = p;
        q->red = p->red;
        p->red = true;
        return q;
    }
    static Node *right(Node *p) {
        Node *q = p->l;
        p->l = q->r;
        q->r = p;
        q->red = p->red;
        p->red = true;
        return q;
    }
    static void flip(Node *p) {
        p->red = !p->red;
        if (p->l)
            p->l->red = !p->l->red;
        if (p->r)
            p->r->red = !p->r->red;
    }
    static Node *fix(Node *p) {
        if (red(p->r))
            p = left(p);
        if (red(p->l) && red(p->l->l))
            p = right(p);
        if (red(p->l) && red(p->r))
            flip(p);
        return p;
    }
    static Node *moveLeft(Node *p) {
        flip(p);
        if (p->r && red(p->r->l)) {
            p->r = right(p->r);
            p = left(p);
            flip(p);
        }
        return p;
    }
    static Node *moveRight(Node *p) {
        flip(p);
        if (p->l && red(p->l->l)) {
            p = right(p);
            flip(p);
        }
        return p;
    }
    static Node *put(Node *p, int k) {
        if (!p)
            return new Node(k);
        if (k < p->k)
            p->l = put(p->l, k);
        else if (k > p->k)
            p->r = put(p->r, k);
        if (red(p->r) && !red(p->l))
            p = left(p);
        if (red(p->l) && red(p->l->l))
            p = right(p);
        if (red(p->l) && red(p->r))
            flip(p);
        return p;
    }
    static Node *minDel(Node *p) {
        if (!p->l) {
            delete p;
            return nullptr;
        }
        if (!red(p->l) && !red(p->l->l))
            p = moveLeft(p);
        p->l = minDel(p->l);
        return fix(p);
    }
    static Node *del(Node *p, int k) {
        if (k < p->k) {
            if (!red(p->l) && !red(p->l->l))
                p = moveLeft(p);
            p->l = del(p->l, k);
        } else {
            if (red(p->l))
                p = right(p);
            if (k == p->k && !p->r) {
                delete p;
                return nullptr;
            }
            if (!red(p->r) && !red(p->r->l))
                p = moveRight(p);
            if (k == p->k) {
                Node *q = p->r;
                while (q->l)
                    q = q->l;
                p->k = q->k;
                p->r = minDel(p->r);
            } else
                p->r = del(p->r, k);
        }
        return fix(p);
    }
    static void free(Node *p) {
        if (p) {
            free(p->l);
            free(p->r);
            delete p;
        }
    }
    static int check(Node *p, long long lo, long long hi) {
        if (!p)
            return 1;
        if (p->k <= lo || p->k >= hi || red(p->r) || (red(p) && (red(p->l) || red(p->r))))
            return -1;
        int a = check(p->l, lo, p->k), b = check(p->r, p->k, hi);
        return a < 0 || a != b ? -1 : a + !p->red;
    }

  public:
    RedBlackTree() = default;
    RedBlackTree(const RedBlackTree &) = delete;
    RedBlackTree &operator=(const RedBlackTree &) = delete;
    ~RedBlackTree() { free(root_); }
    bool contains(int k) const {
        Node *p = root_;
        while (p && p->k != k)
            p = k < p->k ? p->l : p->r;
        return p;
    }
    void insert(int k) {
        root_ = put(root_, k);
        root_->red = false;
    }
    void erase(int k) {
        if (!contains(k))
            return;
        if (!red(root_->l) && !red(root_->r))
            root_->red = true;
        root_ = del(root_, k);
        if (root_)
            root_->red = false;
    }
    bool validate() const { return !red(root_) && check(root_, LLONG_MIN, LLONG_MAX) > 0; }
};
// Minimum degree 3: every non-root has 2..5 keys, 3..6 children.
class BTree {
    static constexpr int T = 3;
    struct Node {
        int n = 0;
        int k[2 * T - 1]{};
        Node *c[2 * T]{};
        bool leaf;
        explicit Node(bool l) : leaf(l) {}
    };
    Node *root_ = nullptr;
    static void free(Node *p) {
        if (!p)
            return;
        if (!p->leaf)
            for (int i = 0; i <= p->n; ++i)
                free(p->c[i]);
        delete p;
    }
    static void split(Node *p, int i) {
        Node *y = p->c[i];
        Node *z = new Node(y->leaf);
        z->n = T - 1;
        for (int j = 0; j < T - 1; ++j)
            z->k[j] = y->k[j + T];
        if (!y->leaf)
            for (int j = 0; j < T; ++j)
                z->c[j] = y->c[j + T];
        y->n = T - 1;
        for (int j = p->n; j >= i + 1; --j)
            p->c[j + 1] = p->c[j];
        p->c[i + 1] = z;
        for (int j = p->n - 1; j >= i; --j)
            p->k[j + 1] = p->k[j];
        p->k[i] = y->k[T - 1];
        ++p->n;
    }
    static void put(Node *p, int k) {
        int i = p->n - 1;
        if (p->leaf) {
            while (i >= 0 && k < p->k[i]) {
                p->k[i + 1] = p->k[i];
                --i;
            }
            p->k[i + 1] = k;
            ++p->n;
        } else {
            while (i >= 0 && k < p->k[i])
                --i;
            ++i;
            if (p->c[i]->n == 2 * T - 1) {
                split(p, i);
                if (k > p->k[i])
                    ++i;
            }
            put(p->c[i], k);
        }
    }
    static void merge(Node *p, int i) {
        Node *a = p->c[i];
        Node *b = p->c[i + 1];
        a->k[T - 1] = p->k[i];
        for (int j = 0; j < b->n; ++j)
            a->k[j + T] = b->k[j];
        if (!a->leaf)
            for (int j = 0; j <= b->n; ++j)
                a->c[j + T] = b->c[j];
        a->n += b->n + 1;
        for (int j = i + 1; j < p->n; ++j)
            p->k[j - 1] = p->k[j];
        for (int j = i + 2; j <= p->n; ++j)
            p->c[j - 1] = p->c[j];
        --p->n;
        delete b;
    }
    static void fill(Node *p, int i) {
        Node *a = p->c[i];
        if (i > 0 && p->c[i - 1]->n >= T) {
            Node *b = p->c[i - 1];
            for (int j = a->n - 1; j >= 0; --j)
                a->k[j + 1] = a->k[j];
            if (!a->leaf)
                for (int j = a->n; j >= 0; --j)
                    a->c[j + 1] = a->c[j];
            a->k[0] = p->k[i - 1];
            if (!a->leaf)
                a->c[0] = b->c[b->n];
            p->k[i - 1] = b->k[b->n - 1];
            ++a->n;
            --b->n;
        } else if (i < p->n && p->c[i + 1]->n >= T) {
            Node *b = p->c[i + 1];
            a->k[a->n] = p->k[i];
            if (!a->leaf)
                a->c[a->n + 1] = b->c[0];
            p->k[i] = b->k[0];
            for (int j = 1; j < b->n; ++j)
                b->k[j - 1] = b->k[j];
            if (!b->leaf)
                for (int j = 1; j <= b->n; ++j)
                    b->c[j - 1] = b->c[j];
            ++a->n;
            --b->n;
        } else if (i < p->n)
            merge(p, i);
        else
            merge(p, i - 1);
    }
    static void del(Node *p, int k) {
        int i = 0;
        while (i < p->n && p->k[i] < k)
            ++i;
        if (i < p->n && p->k[i] == k) {
            if (p->leaf) {
                for (int j = i + 1; j < p->n; ++j)
                    p->k[j - 1] = p->k[j];
                --p->n;
            } else if (p->c[i]->n >= T) {
                Node *q = p->c[i];
                while (!q->leaf)
                    q = q->c[q->n];
                p->k[i] = q->k[q->n - 1];
                del(p->c[i], p->k[i]);
            } else if (p->c[i + 1]->n >= T) {
                Node *q = p->c[i + 1];
                while (!q->leaf)
                    q = q->c[0];
                p->k[i] = q->k[0];
                del(p->c[i + 1], p->k[i]);
            } else {
                merge(p, i);
                del(p->c[i], k);
            }
        } else if (!p->leaf) {
            bool last = i == p->n;
            if (p->c[i]->n < T)
                fill(p, i);
            if (last && i > p->n)
                --i;
            del(p->c[i], k);
        }
    }
    static bool check(Node *p, bool root, long long lo, long long hi, int depth, int &leafDepth) {
        if (!p || p->n < (root ? 1 : T - 1) || p->n > 2 * T - 1)
            return false;
        for (int i = 0; i < p->n; ++i)
            if (p->k[i] <= lo || p->k[i] >= hi || (i && p->k[i - 1] >= p->k[i]))
                return false;
        if (p->leaf) {
            if (leafDepth < 0)
                leafDepth = depth;
            return leafDepth == depth;
        }
        for (int i = 0; i <= p->n; ++i)
            if (!check(p->c[i], false, i ? p->k[i - 1] : lo, i < p->n ? p->k[i] : hi, depth + 1,
                       leafDepth))
                return false;
        return true;
    }

  public:
    BTree() = default;
    BTree(const BTree &) = delete;
    BTree &operator=(const BTree &) = delete;
    ~BTree() { free(root_); }
    bool contains(int k) const {
        Node *p = root_;
        while (p) {
            int i = 0;
            while (i < p->n && p->k[i] < k)
                ++i;
            if (i < p->n && p->k[i] == k)
                return true;
            if (p->leaf)
                return false;
            p = p->c[i];
        }
        return false;
    }
    void insert(int k) {
        if (contains(k))
            return;
        if (!root_)
            root_ = new Node(true);
        if (root_->n == 2 * T - 1) {
            Node *s = new Node(false);
            s->c[0] = root_;
            root_ = s;
            split(s, 0);
        }
        put(root_, k);
    }
    void erase(int k) {
        if (!root_)
            return;
        del(root_, k);
        if (root_->n == 0) {
            Node *p = root_;
            root_ = p->leaf ? nullptr : p->c[0];
            delete p;
        }
    }
    bool validate() const {
        if (!root_)
            return true;
        int d = -1;
        return check(root_, true, LLONG_MIN, LLONG_MAX, 0, d);
    }
};
} // namespace mystl
