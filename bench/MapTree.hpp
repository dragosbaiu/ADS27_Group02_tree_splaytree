#pragma once

#include <map>

#include "ADS_metrics.hpp"

class MapTree {
public:
    void insert(int key, int val, heritage::TreeMetrics& m) {
        auto result = map.insert_or_assign(key, val);
        if (result.second) {
            ++m.node_allocs; 
        }
    }

    bool find(int key, int& out, heritage::TreeMetrics&) const {
        auto it = map.find(key);
        if (it == map.end()) {
            return false;
        }
        out = it->second;
        return true;
    }

    void clear() noexcept {
        map.clear();
    }

private:
    std::map<int, int> map;
};