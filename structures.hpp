// All data structures are written from scratch (no std containers inside them).
#pragma once
#include <cstddef>
#include <string>

// Counts bytes used by structure nodes and table arrays (name text is not counted).
namespace mem {
    inline std::size_t live = 0, peak = 0;
    inline void* take(std::size_t n) { void* p = ::operator new(n); live += n; if (live > peak) peak = live; return p; }
    inline void give(void* p, std::size_t n) { if (p) live -= n; ::operator delete(p); }
}
#define COUNT_MEMORY \
    static void* operator new(std::size_t n) { return mem::take(n); } \
    static void operator delete(void* p, std::size_t n) { mem::give(p, n); } \
    static void* operator new[](std::size_t n) { return mem::take(n); } \
    static void operator delete[](void* p, std::size_t n) { mem::give(p, n); }

struct Weapon {
    int id = 0;
    std::string name, category;
    int damage = 0, price = 0, level = 1, quantity = 0;
};

// ---------- 1. DOUBLY LINKED LIST : find/erase O(n), append O(1) ----------
class LinkedList {
public:
    struct Node { Weapon data; Node *prev, *next; COUNT_MEMORY };
    LinkedList() = default;
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    ~LinkedList() { clear(); }

    Node* first() const { return head; }
    int size() const { return count; }

    void append(const Weapon& w) {              // caller guarantees unique ID
        Node* n = new Node{w, tail, nullptr};
        if (tail) tail->next = n; else head = n;
        tail = n;
        ++count;
    }
    bool insert(const Weapon& w) {              // O(n) duplicate check
        if (find(w.id)) return false;
        append(w);
        return true;
    }
    Weapon* find(int id) {
        for (Node* p = head; p; p = p->next)
            if (p->data.id == id) return &p->data;
        return nullptr;
    }
    bool erase(int id) {
        for (Node* p = head; p; p = p->next) {
            if (p->data.id != id) continue;
            if (p->prev) p->prev->next = p->next; else head = p->next;
            if (p->next) p->next->prev = p->prev; else tail = p->prev;
            delete p;
            --count;
            return true;
        }
        return false;
    }
    void sortByDamage() {                       // merge sort on the links, O(n log n)
        head = mergeSort(head);
        Node* before = nullptr;                 // repair prev pointers and tail
        for (Node* p = head; p; p = p->next) { p->prev = before; before = p; }
        tail = before;
    }
    void clear() {
        while (head) { Node* n = head->next; delete head; head = n; }
        tail = nullptr;
        count = 0;
    }
private:
    Node *head = nullptr, *tail = nullptr;
    int count = 0;

    static Node* mergeSort(Node* h) {
        if (!h || !h->next) return h;
        Node *slow = h, *fast = h->next;        // find the middle
        while (fast && fast->next) { slow = slow->next; fast = fast->next->next; }
        Node* second = slow->next;
        slow->next = nullptr;
        Node *a = mergeSort(h), *b = mergeSort(second);
        Node *result = nullptr, **link = &result;
        while (a && b) {
            Node*& smaller = (b->data.damage < a->data.damage) ? b : a;
            *link = smaller;
            link = &smaller->next;
            smaller = smaller->next;
        }
        *link = a ? a : b;
        return result;
    }
};

// ---------- 2. AVL TREE : find/insert/erase O(log n) ----------
class AVLTree {
public:
    AVLTree() = default;
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { clear(); }

    bool insert(const Weapon& w) { bool done = false; root = insert(root, w, done); return done; }
    bool erase(int id) { bool done = false; root = erase(root, id, done); return done; }
    Weapon* find(int id) {
        Node* p = root;
        while (p) {
            if (id == p->data.id) return &p->data;
            p = id < p->data.id ? p->left : p->right;
        }
        return nullptr;
    }
    int height() const { return height(root); }
    void clear() { destroy(root); root = nullptr; }
private:
    struct Node { Weapon data; Node *left, *right; int h; COUNT_MEMORY };
    Node* root = nullptr;

    static int height(const Node* n) { return n ? n->h : 0; }
    static void update(Node* n) {
        int l = height(n->left), r = height(n->right);
        n->h = 1 + (l > r ? l : r);
    }
    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y); update(x);
        return x;
    }
    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x); update(y);
        return y;
    }
    static Node* rebalance(Node* n) {           // handles LL, LR, RR, RL
        update(n);
        int balance = height(n->left) - height(n->right);
        if (balance > 1) {
            if (height(n->left->left) < height(n->left->right)) n->left = rotateLeft(n->left);
            return rotateRight(n);
        }
        if (balance < -1) {
            if (height(n->right->right) < height(n->right->left)) n->right = rotateRight(n->right);
            return rotateLeft(n);
        }
        return n;
    }
    static Node* insert(Node* n, const Weapon& w, bool& done) {
        if (!n) { done = true; return new Node{w, nullptr, nullptr, 1}; }
        if (w.id < n->data.id) n->left = insert(n->left, w, done);
        else if (w.id > n->data.id) n->right = insert(n->right, w, done);
        else return n;                          // duplicate
        return rebalance(n);
    }
    static Node* erase(Node* n, int id, bool& done) {
        if (!n) return nullptr;
        if (id < n->data.id) n->left = erase(n->left, id, done);
        else if (id > n->data.id) n->right = erase(n->right, id, done);
        else {
            done = true;
            if (!n->left || !n->right) {        // zero or one child
                Node* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            Node* s = n->right;                 // two children: copy successor
            while (s->left) s = s->left;
            n->data = s->data;
            bool ignored = false;
            n->right = erase(n->right, s->data.id, ignored);
        }
        return rebalance(n);
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
};

// ---------- 3. HASH TABLE, open addressing + linear probing : average O(1) ----------
class HashTable {
public:
    HashTable() { allocate(16); }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    ~HashTable() { delete[] buckets; }

    bool insert(const Weapon& w) {
        if (find(w.id)) return false;
        if ((used + 1) * 10 >= capacity * 7) rehash();   // keep load below 0.7
        std::size_t i = index(w.id);
        while (buckets[i].state == FULL) i = (i + 1) & (capacity - 1);
        if (buckets[i].state == EMPTY) ++used;             // a DELETED slot is already counted
        buckets[i].data = w;
        buckets[i].state = FULL;
        ++count;
        return true;
    }
    Weapon* find(int id) {
        for (std::size_t i = index(id); buckets[i].state != EMPTY; i = (i + 1) & (capacity - 1))
            if (buckets[i].state == FULL && buckets[i].data.id == id) return &buckets[i].data;
        return nullptr;
    }
    bool erase(int id) {
        for (std::size_t i = index(id); buckets[i].state != EMPTY; i = (i + 1) & (capacity - 1))
            if (buckets[i].state == FULL && buckets[i].data.id == id) {
                buckets[i].data = Weapon();
                buckets[i].state = DELETED;                // tombstone keeps probe chain intact
                --count;
                return true;
            }
        return false;
    }
    double loadFactor() const { return double(count) / capacity; }
    void clear() { delete[] buckets; allocate(16); }
private:
    enum State : char { EMPTY, FULL, DELETED };
    struct Slot { Weapon data; State state = EMPTY; COUNT_MEMORY };
    Slot* buckets = nullptr;
    std::size_t capacity = 0, count = 0, used = 0;       // used = FULL + DELETED

    std::size_t index(int id) const {                    // Fibonacci (multiplicative) hash
        unsigned long long h = static_cast<unsigned long long>(id) * 11400714819323198485ULL;
        return static_cast<std::size_t>(h >> 32) & (capacity - 1);
    }
    void allocate(std::size_t n) { capacity = n; buckets = new Slot[n]; count = used = 0; }
    void rehash() {
        Slot* old = buckets;
        std::size_t oldCapacity = capacity;
        allocate((count + 1) * 2 >= capacity ? capacity * 2 : capacity);  // else only purge tombstones
        for (std::size_t i = 0; i < oldCapacity; ++i)
            if (old[i].state == FULL) {
                std::size_t j = index(old[i].data.id);
                while (buckets[j].state == FULL) j = (j + 1) & (capacity - 1);
                buckets[j] = old[i];
                ++count; ++used;
            }
        delete[] old;
    }
};

// ---------- Helper structures used by the GUI ----------
template <class T> class Stack {                 // LIFO, used for undo
    struct Node { T data; Node* next; };
    Node* top = nullptr;
public:
    Stack() = default;
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }
    void push(const T& v) { top = new Node{v, top}; }
    bool pop(T& v) {
        if (!top) return false;
        Node* n = top; v = n->data; top = n->next; delete n;
        return true;
    }
    void clear() { T v; while (pop(v)) {} }
};

template <class T> class Queue {                 // FIFO, used for missions
    struct Node { T data; Node* next; };
    Node *front = nullptr, *rear = nullptr;
public:
    Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { T v; while (dequeue(v)) {} }
    void enqueue(const T& v) {
        Node* n = new Node{v, nullptr};
        if (rear) rear->next = n; else front = n;
        rear = n;
    }
    bool dequeue(T& v) {
        if (!front) return false;
        Node* n = front; v = n->data; front = n->next;
        if (!front) rear = nullptr;
        delete n;
        return true;
    }
};
