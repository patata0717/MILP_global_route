#!/bin/bash
# Usage:
#   ./run_steiner.sh <testcase_name> <net_id> <maxLen> [minLen]
#
# Examples:
#   ./run_steiner.sh sample2_4_5 1 8        # old behavior: enumerate [best..8]
#   ./run_steiner.sh sample2_4_5 1 9 9      # ONLY wirelength = 9
#   ./run_steiner.sh sample2_4_5 1 10 9     # wirelength = 10 and 9

set -e

if [ $# -lt 3 ]; then
  echo "Usage: $0 <testcase_name> <net_id> <maxLen> [minLen]"
  exit 1
fi

testcase="$1"
net_id="$2"
maxLen="$3"
minLen="$4"   # may be empty

LP_DIR="LP"
POOL_DIR="pool"
LIB_DIR="library"
BIN_DIR="bin"
SRC_DIR="src"

mkdir -p "$LP_DIR" "$POOL_DIR" "$LIB_DIR" "$BIN_DIR"

# Compile gen_lp if needed
if [ ! -x "$BIN_DIR/gen_lp.out" ]; then
  echo "[INFO] Compiling gen_lp.cpp ..."
  g++ -O2 -std=c++11 -o "$BIN_DIR/gen_lp.out" "$SRC_DIR/gen_lp.cpp"
fi

# Build LP for this testcase + net
basename="${testcase}_net${net_id}"
lp_file="${LP_DIR}/${basename}.lp"
tc_file="testcase/${testcase}.txt"

echo "[INFO] Generating ${lp_file} from ${tc_file} (net ${net_id}) ..."
# gen_lp.out itself writes LP/${testcase}_net${net_id}.lp via ofstream.
# DO NOT redirect stdout into the LP file, or you'll corrupt it.
"$BIN_DIR/gen_lp.out" "$tc_file" "$net_id"

# Optional safety check
if [ ! -f "$lp_file" ]; then
  echo "[ERROR] Expected LP file ${lp_file} was not created."
  exit 1
fi

echo "[INFO] LP written to ${lp_file}"

# Run dump_pool.py with or without minLen
echo "[INFO] Running Gurobi + ${SRC_DIR}/dump_pool.py for ${basename}, maxLen=${maxLen} ${minLen:+minLen=${minLen}} ..."

if [ -z "$minLen" ]; then
  gurobi.sh "${SRC_DIR}/dump_pool.py" "${basename}" "${maxLen}"
else
  gurobi.sh "${SRC_DIR}/dump_pool.py" "${basename}" "${maxLen}" "${minLen}"
fi

# Filter unique trees
echo "[INFO] Filtering unique edge patterns into ${LIB_DIR}/${testcase}/net${net_id}/ ..."
mkdir -p "${LIB_DIR}/${testcase}/net${net_id}"

gurobi.sh "${SRC_DIR}/filter_unique_trees.py" "${testcase}" "${net_id}"

echo "[INFO] Done."
echo "  LP file:            ${lp_file}"
echo "  Raw pool solutions: ${POOL_DIR}/${basename}/"
echo "  Library:            ${LIB_DIR}/${testcase}/net${net_id}/"
