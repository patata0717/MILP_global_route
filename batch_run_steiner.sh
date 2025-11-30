#!/bin/bash
# batch_run_steiner.sh
# Usage: ./batch_run_steiner.sh <testcase_name>
# Example: ./batch_run_steiner.sh sample2_4_5
#
# Calls:   ./run_steiner.sh <testcase_name> <net_id> <maxLen> <minLen>

# net  min max
while read NET MIN MAX; do
  echo "=== Running gr3_10_10 net${NET} wirelength ${MIN}..${MAX} ==="
  # run_steiner.sh expects: testcase net_id maxLen [minLen]
  ./run_steiner.sh "gr3_10_10" "${NET}" "${MAX}" "${MIN}"
  echo
done << 'EOF'
26 10 14
38 10 14
39 10 14
EOF