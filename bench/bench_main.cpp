#include <cstddef>      
#include <cstdint>      
#include <iostream>     
#include <random>     
#include <utility>
#include <iomanip>
#include "ADS_metrics.hpp"   
#include "SearchTree.hpp"
#include "PlainBST.hpp"
#include "MapTree.hpp"

const std::size_t SIZES[] = {1 << 10, 1 << 11, 1 << 12, 1 << 13, 1 << 14, 1 << 15,
                             1 << 16, 1 << 17, 1 << 18, 1 << 19, 1 << 20};
const std::uint64_t SEEDS[] = {42, 43, 44, 45, 46};

void fill_permutations(int* keys, std::size_t n, std::mt19937_64& rng){
    for(std::size_t i=0;i<n;i++){
        keys[i]=static_cast<int>(i);
    }
    for(std::size_t i=n-1; i>0;i--){
        std::size_t j=rng()%(i+1);
        std::swap(keys[i],keys[j]);
    }
}

void fill_queries(int* queries, std::size_t n, std::mt19937_64& rng){
    for(std::size_t i=0;i<n;i++){
        queries[i]=static_cast<int>(rng() % n);
    }
}

void fill_sorted(int* a, std::size_t n) {
    for (std::size_t i = 0; i < n; i++) {
        a[i] = static_cast<int>(i);
    }
}

void print_header() {
    std::cout << "structure,workload,n,ops,seed,repeat,phase,elapsed_us,"
                 "key_compares,rotations,max_depth,node_allocs\n";
}

void print_row(const char* structure, const char* workload, const char* phase,
               std::size_t n, std::uint64_t seed, int repeat,
               const heritage::TreeMetrics& m) {
    std::cout << structure << ',' << workload << ',' << n << ',' << n << ',' << seed << ','
              << repeat << ',' << phase << ',' << m.elapsed_us << ',' << m.key_compares << ','
              << m.rotations << ',' << m.max_depth << ',' << m.node_allocs << '\n';
}

template <typename Tree>
void run(const char* name,const char* workload, const int* keys, const int* queries, std::size_t n,
         std::uint64_t seed, int repeat, long long& checksum){
            Tree tree;

    heritage::TreeMetrics build;
    {
        heritage::ScopedTimer timer(build.elapsed_us);
        for (std::size_t i = 0; i < n; i++) {
            tree.insert(keys[i], static_cast<int>(i), build);
        }
    }

    heritage::TreeMetrics query;
    {
        heritage::ScopedTimer timer(query.elapsed_us);
        for (std::size_t i = 0; i < n; i++) {
            int out = 0;
            if (tree.find(queries[i], out, query)) {
                checksum += out;
            }
        }
    }

    print_row(name, workload,"build", n, seed, repeat, build);
    print_row(name, workload,"query", n, seed, repeat, query);
}

const std::size_t BST_SORTED_MAX = 1 << 15;  // plain BST is quadratic on sorted input

int main() {
    std::cout << std::fixed << std::setprecision(1);
    print_header();
    bool ok = true;

    // Workload 1: uniform 
    for (std::size_t n : SIZES) {
        for (int r = 0; r < 5; r++) {
            std::uint64_t seed = SEEDS[r];
            std::mt19937_64 rng(seed);

            int* keys = new int[n];
            int* queries = new int[n];
            fill_permutations(keys, n, rng);
            fill_queries(queries, n, rng);

            long long cs_splay = 0, cs_bst = 0, cs_map = 0;
            run<SearchTree>("splay", "uniform", keys, queries, n, seed, r, cs_splay);
            run<PlainBST>("bst", "uniform", keys, queries, n, seed, r, cs_bst);
            run<MapTree>("map", "uniform", keys, queries, n, seed, r, cs_map);
            if (cs_splay != cs_bst || cs_splay != cs_map) {
                ok = false;
            }

            delete[] keys;
            delete[] queries;
        }
    }

    // Workload 2: sorted 
    for (std::size_t n : SIZES) {
        for (int r = 0; r < 5; r++) {
            int* keys = new int[n];
            int* queries = new int[n];
            fill_sorted(keys, n);
            fill_sorted(queries, n);

            long long cs_splay = 0, cs_bst = 0, cs_map = 0;
            run<SearchTree>("splay", "sorted", keys, queries, n, 0, r, cs_splay);
            run<MapTree>("map", "sorted", keys, queries, n, 0, r, cs_map);
            if (cs_splay != cs_map) {
                ok = false;
            }
            if (n <= BST_SORTED_MAX) {
                run<PlainBST>("bst", "sorted", keys, queries, n, 0, r, cs_bst);
                if (cs_bst != cs_splay) {
                    ok = false;
                }
            }

            delete[] keys;
            delete[] queries;
        }
    }

    if (!ok) {
        std::cerr << "ERROR: structures returned different results\n";
        return 1;
    }
    std::cerr << "all checksums match\n";
    return 0;
}

