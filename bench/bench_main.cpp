#include <cstddef>      
#include <cstdint>      
#include <iostream>     
#include <random>     
#include <utility>
#include <iomanip>
#include "ADS_metrics.hpp"   
#include "SearchTree.hpp"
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

void print_header() {
    std::cout << "structure,workload,n,ops,seed,repeat,phase,elapsed_us,"
                 "key_compares,rotations,max_depth,node_allocs\n";
}

void print_row(const char* phase, std::size_t n, std::uint64_t seed, int repeat,
               const heritage::TreeMetrics& m) {
    std::cout << "splay,uniform," << n << ',' << n << ',' << seed << ',' << repeat << ','
              << phase << ',' << m.elapsed_us << ',' << m.key_compares << ','
              << m.rotations << ',' << m.max_depth << ',' << m.node_allocs << '\n';
}

int main() {
    std::cout << std::fixed << std::setprecision(1);
    print_header();
    long long checksum = 0;
    for(std::size_t n:SIZES){
        for(int r=0;r<5;r++){
            std::uint64_t seed = SEEDS[r];
            std::mt19937_64 rng(seed);

            int* queries= new int[n];
            int* keys= new int[n];
            fill_permutations(keys, n, rng);
            fill_queries(queries, n, rng);

            {
                SearchTree tree;
                
                heritage::TreeMetrics build;
                {
                    heritage::ScopedTimer timer(build.elapsed_us);
                    for(size_t i=0;i<n;i++){
                        tree.insert(keys[i],static_cast<int>(i),build);
                    }
                }

                heritage::TreeMetrics query;
                {
                    heritage::ScopedTimer timer(query.elapsed_us);
                    for(size_t i = 0;i<n;i++ ){
                        int out=0;
                        if(tree.find(queries[i],out,query)){
                            checksum+=out;
                        }
                    }
                }
                print_row("build",n,seed,r,build);
                print_row("query",n,seed,r,query);
            }
            delete[] keys;
            delete[] queries;
        }
    } 
    std::cerr << "checksum "<<checksum<< '\n';
    return 0;
}
