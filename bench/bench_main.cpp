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
#include <algorithm>   
#include <cmath>       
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

double random_unit(std::mt19937_64& rng) {
    return static_cast<double>(rng() >> 11) * 0x1.0p-53;
}

void fill_zipf(int* queries, std::size_t n, double s, const int* popular,
               std::mt19937_64& rng) {
    double* cdf = new double[n];
    double sum = 0.0;
    for (std::size_t k = 0; k < n; k++) {
        sum += 1.0 / std::pow(static_cast<double>(k + 1), s);
        cdf[k] = sum;
    }
    for (std::size_t k = 0; k < n; k++) {
        cdf[k] /= sum;
    }
    for (std::size_t i = 0; i < n; i++) {
        double u = random_unit(rng);
        std::size_t k = static_cast<std::size_t>(std::lower_bound(cdf, cdf + n, u) - cdf);
        if (k >= n) {
            k = n - 1;  // guard against rounding
        }
        queries[i] = popular[k];
    }
    delete[] cdf;
}

void fill_working_set(int* queries, std::size_t n, std::size_t w, const int* popular,
                      std::mt19937_64& rng) {
    if (w > n) {
        w = n;
    }
    for (std::size_t i = 0; i < n; i++) {
        queries[i] = popular[rng() % w];
    }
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
const double ZIPF_S[] = {0.8, 1.0, 1.2};
const char* const ZIPF_NAMES[] = {"zipf0.8", "zipf1.0", "zipf1.2"};
const std::size_t WORKING_SET = 256;

// Runs all structures on the same input and checks that they agree.
void run_all(const char* workload, const int* keys, const int* queries, std::size_t n,
             std::uint64_t seed, int r, bool with_bst, bool& ok) {
    long long cs_splay = 0, cs_bst = 0, cs_map = 0;
    run<SearchTree>("splay", workload, keys, queries, n, seed, r, cs_splay);
    run<MapTree>("map", workload, keys, queries, n, seed, r, cs_map);
    if (cs_splay != cs_map) {
        ok = false;
    }
    if (with_bst) {
        run<PlainBST>("bst", workload, keys, queries, n, seed, r, cs_bst);
        if (cs_bst != cs_splay) {
            ok = false;
        }
    }
}

int main() {
    std::cout << std::fixed << std::setprecision(1);
    print_header();
    bool ok = true;

    for (std::size_t n : SIZES) {
        for (int r = 0; r < 5; r++) {
            std::uint64_t seed = SEEDS[r];
            std::mt19937_64 rng(seed);

            int* keys = new int[n];
            int* popular = new int[n];
            int* queries = new int[n];
            fill_permutations(keys, n, rng);     
            fill_queries(queries, n, rng);
            run_all("uniform", keys, queries, n, seed, r, true, ok);
            fill_permutations(popular, n, rng);
            for (int z = 0; z < 3; z++) {
                fill_zipf(queries, n, ZIPF_S[z], popular, rng);
                run_all(ZIPF_NAMES[z], keys, queries, n, seed, r, true, ok);
            }

            fill_working_set(queries, n, WORKING_SET, popular, rng);
            run_all("workingset", keys, queries, n, seed, r, true, ok);

            fill_sorted(keys, n);
            fill_sorted(queries, n);
            run_all("sorted", keys, queries, n, 0, r, n <= BST_SORTED_MAX, ok);

            delete[] keys;
            delete[] popular;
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

