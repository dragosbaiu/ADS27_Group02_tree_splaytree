#pragma once

#include "ADS_metrics.hpp"

struct BSTNode {
    int key{0};
    int value{0};
    BSTNode* left{nullptr};
    BSTNode* right{nullptr};
};

class PlainBST {
public:
    PlainBST() = default;
    ~PlainBST();

    PlainBST(const PlainBST&) = delete;
    PlainBST& operator=(const PlainBST&) = delete;

    void insert(int key, int val, heritage::TreeMetrics& m);
    bool find(int key, int& out, heritage::TreeMetrics& m) const;
    void clear() noexcept;

private:
    BSTNode* root{nullptr};
};