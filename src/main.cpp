#include <iostream>
#include <vector>
#include <chrono>
#include <string>
#include <cstdlib>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <random>
#include <iomanip>
#include <omp.h> 

#include "Client.h"
#include "Server.h"

using namespace std;
using namespace std::chrono;

// 辅助函数：计算通信开销 (Bytes)
size_t calc_comm_cost(int num_keywords, int num_results) {
    // 1. Upload: Token(32) + K_old(32) + Delta(32) + Meta(20) + QTokens
    size_t upload = 32 + 32 + 32 + 20 + (num_keywords - 1) * 32;
    // 2. Download: Results * 32
    size_t download = num_results * 32;
    return upload + download;
}

// 辅助函数：搜索性能测试 (多次运行取平均)
double benchmark_search(Client& client, Server& server, const vector<KeywordType>& keywords) {
    int repeats = 20; 
    int warmup = 5;
    
    // 预热
    for(int i=0; i<warmup; ++i) {
        client.conjunctiveSearch(server, keywords);
    }

    vector<double> times;
    times.reserve(repeats);

    for(int i=0; i<repeats; ++i) {
        auto start = high_resolution_clock::now();
        auto res = client.conjunctiveSearch(server, keywords);
        auto end = high_resolution_clock::now();
        
        // 防止编译器优化
        if(res.empty() && keywords.size() < 0) cerr << ""; 

        //cout << "返回结果大小：" << res.size() << endl;
        double ms = duration<double, milli>(end - start).count();
        times.push_back(ms);
    }

    // 去除极值 (Top/Bottom 10%)
    sort(times.begin(), times.end());
    int trim = repeats / 10; 
    double sum = 0;
    int count = 0;
    for(size_t i = trim; i < times.size() - trim; ++i) {
        sum += times[i];
        count++;
    }
    return sum / count;
}

int nextPow2(int n) {
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        cout << "Usage: ./lrdse_benchmark [mode]" << endl;
        return -1;
    }

    string mode = argv[1];
    
    // 数据集大小梯度
    vector<int> dataset_sizes = {10000, 50000, 100000, 200000, 300000, 400000, 500000};
    vector<int> exp3_dataset_sizes = {10, 100, 1000, 10000, 100000};
    
    // 关键字定义
    KeywordType KW_COMMON = 1001; // 100% 存在
    KeywordType KW_HALF   = 1002; // 50% 存在
    KeywordType KW_RARE   = 1003; // 1% 存在

    vector<KeywordType> multi_keywords = {KW_COMMON, KW_HALF, KW_RARE};
    vector<KeywordType> single_keyword = {KW_COMMON}; // 单关键字搜全部

    // ---------------------------------------------------------
    // Exp 1: 3-Keyword Search Time
    // ---------------------------------------------------------
    if (mode == "exp1_search_time") {
        cout << "Dataset_Size,Search_Time_ms" << endl;
        for (int size : dataset_sizes) {
            Server server(nextPow2(size));
            Client client(nextPow2(size), 4); client.setup(server);

            cerr << "\r[Exp1] Setup " << size << " ... " << flush;
            int match_count = size / 100; if (match_count == 0) match_count = 1;

            for(int i=0; i<size; ++i) {
                vector<KeywordType> doc_kws = {KW_COMMON};
                if (i % 2 == 0) doc_kws.push_back(KW_HALF);
                if (i < match_count) doc_kws.push_back(KW_RARE);

                for (auto kw : doc_kws) client.update(server, true, kw, (IDType)i, doc_kws);
            }

            double avg_time = benchmark_search(client, server, multi_keywords);
            cout << size << "," << avg_time << endl;
        }
        cerr << endl;
    }

    // ---------------------------------------------------------
    // Exp 2: Communication Cost
    // ---------------------------------------------------------
    else if (mode == "exp2_comm_cost") {
        cout << "Dataset_Size,Results_Count,Comm_Cost_Bytes,Comm_Cost_KB" << endl;
        for (int size : dataset_sizes) {
            Server server(nextPow2(size));
            Client client(nextPow2(size), 4); client.setup(server);

            cerr << "\r[Exp2] Setup " << size << " ... " << flush;
            int match_count = size / 100; if (match_count == 0) match_count = 1;

            for(int i=0; i<size; ++i) {
                vector<KeywordType> doc_kws = {KW_COMMON};
                // if (i % 2 == 0) doc_kws.push_back(KW_HALF);
                // if (i < match_count) doc_kws.push_back(KW_RARE);

                for (auto kw : doc_kws) client.update(server, true, kw, (IDType)i, doc_kws);
            }

            vector<IDType> res = client.conjunctiveSearch(server, multi_keywords);
            size_t bytes = calc_comm_cost(multi_keywords.size(), res.size());
            cout << size << "," << res.size() << "," << bytes << "," << bytes/1024.0 << endl;
        }
        cerr << endl;
    }

    // ---------------------------------------------------------
    // Exp 3: Single Keyword Search Time (1% Selectivity)
    // ---------------------------------------------------------
    else if (mode == "exp3_single_search") {
        cout << "Dataset_Size,Single_Search_Time_ms" << endl;
        for (int size : exp3_dataset_sizes) {
            Server server(nextPow2(size));
            Client client(nextPow2(size), 4); client.setup(server);

            cerr << "\r[Exp3] Setup " << size << " ... " << flush;
            int match_count = size / 100; if (match_count == 0) match_count = 1;

            for(int i=0; i<size; ++i) {
                // 仅为了单关键字测试，只要插入 KW_RARE 即可
                // 但为了保持数据结构一致性，我们还是插入一样的分布
                vector<KeywordType> doc_kws = {KW_COMMON};
                // if (i % 2 == 0) doc_kws.push_back(KW_HALF);
                // if (i < match_count) doc_kws.push_back(KW_RARE);

                for (auto kw : doc_kws) client.update(server, true, kw, (IDType)i, doc_kws);
            }

            // 只搜 KW_RARE
            double avg_time = benchmark_search(client, server, single_keyword);
            cout << size << "," << avg_time << endl;
        }
        cerr << endl;
    }

    // ---------------------------------------------------------
    // Exp 4: Update Time (Insert & Delete)
    // ---------------------------------------------------------
    else if (mode == "exp4_update_time") {
        cout << "Batch_Size,Avg_Insert_us,Avg_Delete_us" << endl;
        
        // 我们只关注一个关键字的添加删除性能，避免多关键字逻辑干扰计时
        KeywordType target_kw = 9999; 

        for (int size : dataset_sizes) {
            // 每次循环重新初始化，保证环境纯净
            Server server(nextPow2(size));
            Client client(nextPow2(size), 4); 
            client.setup(server);

            cerr << "\r[Exp4] Benchmarking size " << size << " ... " << flush;

            // 1. 批量插入 (Insertion)
            auto start_ins = high_resolution_clock::now();
            for(int i=0; i<size; ++i) {
                // 插入：update(..., isIns=true, ...)
                // 为了模拟最基础开销，只带这一个关键字
                client.update(server, true, target_kw, (IDType)i, {target_kw});
            }
            auto end_ins = high_resolution_clock::now();
            double total_ins_us = duration<double, micro>(end_ins - start_ins).count();

            // 2. 批量删除 (Deletion)
            auto start_del = high_resolution_clock::now();
            for(int i=0; i<size; ++i) {
                // 删除：update(..., isIns=false, ...)
                client.update(server, false, target_kw, (IDType)i);
            }
            auto end_del = high_resolution_clock::now();
            double total_del_us = duration<double, micro>(end_del - start_del).count();

            // 计算平均值
            cout << size << "," 
                 << (total_ins_us / size) << "," 
                 << (total_del_us / size) << endl;
        }
        cerr << endl;
    }

    return 0;
}