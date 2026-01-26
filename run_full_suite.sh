#!/bin/bash

# =========================================================
# LRDSE Thesis Benchmark Suite (Complete)
# =========================================================

# --- 系统性能配置 ---
CORE_COUNT=4
export OMP_NUM_THREADS=$CORE_COUNT
export OMP_PROC_BIND=true
export OMP_PLACES=cores
export OMP_WAIT_POLICY=active

echo ">>> [System Config] Cores: $CORE_COUNT | OMP Threads: $OMP_NUM_THREADS"

# --- 编译 ---
echo ">>> [Compiling] ..."
if [ -d "build" ]; then
    rm -rf build
fi
mkdir build
cd build

cmake -DCMAKE_BUILD_TYPE=Release .. > /dev/null && make -j$(nproc) > /dev/null
if [ $? -ne 0 ]; then
    echo "Error: Compilation failed."
    exit 1
fi

cd ..
BIN="./build/lrdse_benchmark"
RUN_CMD="taskset -c 0-3 $BIN"

echo ">>> Compilation Successful."
echo ">>> Starting Experiments..."
echo ""

# # ---------------------------------------------------------
# # Exp 1: 搜索时间 (3 Keywords)
# # ---------------------------------------------------------
# echo ">>> Running Exp 1: Search Time (3 Keywords)..."
# CSV1="exp1_search_time.csv"
# $RUN_CMD exp1_search_time > $CSV1
# echo "   [Done] Saved to $CSV1"
# echo ""

# # ---------------------------------------------------------
# # Exp 2: 通信开销
# # ---------------------------------------------------------
# echo ">>> Running Exp 2: Communication Cost..."
# CSV2="exp2_comm_cost.csv"
# $RUN_CMD exp2_comm_cost > $CSV2
# echo "   [Done] Saved to $CSV2"
# echo ""

# ---------------------------------------------------------
# Exp 3: 单关键字搜索时间
# ---------------------------------------------------------
echo ">>> Running Exp 3: Single Keyword Search Time..."
CSV3="exp3_single_search.csv"
$RUN_CMD exp3_single_search > $CSV3
echo "   [Done] Saved to $CSV3"
echo ""

# # ---------------------------------------------------------
# # Exp 4: 更新时间 (Insert/Delete)
# # ---------------------------------------------------------
# echo ">>> Running Exp 4: Update Latency (Avg us/op)..."
# CSV4="exp4_update_time.csv"
# $RUN_CMD exp4_update_time > $CSV4
# echo "   [Done] Saved to $CSV4"
# echo ""

echo "========================================================="
echo "All experiments finished."
echo "========================================================="