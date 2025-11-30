#!/bin/bash
# visualize.sh
# Usage:
#   ./visualize.sh <testcase_name> <net_dir>
# Example:
#   ./visualize.sh sample2_4_5 net1
#
# This will convert all len*.txt in library/<testcase>/<net_dir>/
# into SVGs under visualize/<testcase>/<net_dir>/.

set -e
shopt -s nullglob

if [ $# -ne 2 ]; then
  echo "Usage: $0 <testcase_name> <net_dir (e.g. net1)>"
  exit 1
fi

testcase="$1"
netdir="$2"

pattern_dir="library/${testcase}/${netdir}"

if [ ! -d "${pattern_dir}" ]; then
  echo "Error: directory ${pattern_dir} not found"
  exit 1
fi

echo "[INFO] Visualizing patterns in ${pattern_dir} ..."

for txt in "${pattern_dir}"/len*.txt; do
  echo "[INFO] Visualizing $txt ..."
  bin/visualize "$txt"
done

echo "[INFO] Done. SVGs are in visualize/${testcase}/${netdir}/"
