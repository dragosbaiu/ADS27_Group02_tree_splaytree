#include "PlainBST.hpp"

#include <cstddef>

PlainBST::~PlainBST() {
    clear();
}

void PlainBST::insert(int key, int val, heritage::TreeMetrics& m) {
    BSTNode* parent = nullptr;
    BSTNode* x = root;
    std::size_t depth = 0;

    while (x != nullptr) {
        parent = x;
        ++depth;
        if (depth > m.max_depth) {
            m.max_depth = depth;
        }
        ++m.key_compares;
        if (key == x->key) {
            x->value = val;  
            return;
        }
        x = key < x->key ? x->left : x->right;
    }

    BSTNode* node = new BSTNode{key, val, nullptr, nullptr};
    ++m.node_allocs;
    if (depth + 1 > m.max_depth) {
        m.max_depth = depth + 1;
    }

    if (parent == nullptr) {
        root = node;
    } else if (key < parent->key) {
        parent->left = node;
    } else {
        parent->right = node;
    }
}

bool PlainBST::find(int key, int& out, heritage::TreeMetrics& m) const {
    BSTNode* x = root;
    std::size_t depth = 0;

    while (x != nullptr) {
        ++depth;
        if (depth > m.max_depth) {
            m.max_depth = depth;
        }
        ++m.key_compares;
        if (key == x->key) {
            out = x->value;
            return true;
        }
        x = key < x->key ? x->left : x->right;
    }
    return false;
}

void PlainBST::clear() noexcept {
    while (root != nullptr) {
        if (root->left != nullptr) {
            BSTNode* l = root->left;
            root->left = l->right;
            l->right = root;
            root = l;
        } else {
            BSTNode* next = root->right;
            delete root;
            root = next;
        }
    }
}