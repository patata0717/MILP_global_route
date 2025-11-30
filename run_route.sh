#!/bin/bash
# Usage:
#   ./run_route.sh <testcase_name> <topN>
#
# Example:
#   ./run_route.sh sample2_4_5 30
#
# Flow:
#   1. Compile gen_global_lp and global_visualize
#   2. Generate outputLP/<testcase>.lp using topN patterns per net
#   3. Run Gurobi to solve and write solution/<testcase>.sol
#   4. Visualize into global_visualize/<testcase>/{individual,accumulate}/

set -e

if [ $# -lt 2 ]; then
  echo "Usage: $0 <testcase_name> <topN>"
  exit 1
fi

TESTCASE="$1"
TOPN="$2"

# Make sure we are in the project root (where this script lives)
ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "${ROOT_DIR}"

BIN_DIR="${ROOT_DIR}/bin"
SRC_DIR="${ROOT_DIR}/src"
OUTLP_DIR="${ROOT_DIR}/outputLP"
SOL_DIR="${ROOT_DIR}/solution"

mkdir -p "${BIN_DIR}" "${OUTLP_DIR}" "${SOL_DIR}"

# Always (re)compile – keeps things in sync
echo "[INFO] Compiling ${SRC_DIR}/gen_global_lp.cpp ..."
g++ -O2 -std=c++11 -o "${BIN_DIR}/gen_global_lp" "${SRC_DIR}/gen_global_lp.cpp"

echo "[INFO] Compiling ${SRC_DIR}/global_visualize.cpp ..."
g++ -O2 -std=c++11 -o "${BIN_DIR}/global_visualize" "${SRC_DIR}/global_visualize.cpp"

echo "[INFO] Generating global LP for ${TESTCASE} with top ${TOPN} patterns per net ..."
"${BIN_DIR}/gen_global_lp" "${TESTCASE}" "${TOPN}"

echo "[INFO] Running Gurobi on ${OUTLP_DIR}/${TESTCASE}.lp ..."
gurobi_cl ResultFile="${SOL_DIR}/${TESTCASE}.sol" "${OUTLP_DIR}/${TESTCASE}.lp"

echo "[INFO] Visualizing global routing ..."
# You can pass TOPN here or omit; visualizer will also clamp using solution
"${BIN_DIR}/global_visualize" "${TESTCASE}" "${TOPN}"

echo "[INFO] Done. Check global_visualize/${TESTCASE}/{individual,accumulate}"
