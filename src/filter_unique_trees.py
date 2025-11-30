#!/usr/bin/env python3
import os
import sys

def parse_solution_file(path):
    """Return (W, pattern_key) where:
       - W is integer wirelength (from filename or header)
       - pattern_key is tuple(sorted(E_* edges with value > 0.5))
    """
    with open(path, "r") as f:
        lines = f.readlines()
    if not lines:
        return None, None

    fname = os.path.basename(path)

    # 1) Try to get W from filename: len{W}_pool_*.sol
    W = None
    if fname.startswith("len"):
        i = 3
        j = i
        while j < len(fname) and fname[j].isdigit():
            j += 1
        if j > i:
            try:
                W = int(fname[i:j])
            except ValueError:
                W = None

    # 2) Fallback: parse from header "wirelength = ..."
    if W is None:
        header = lines[0].strip()
        tag = "wirelength ="
        if tag in header:
            val_str = header.split(tag, 1)[1].strip()
            try:
                W = int(round(float(val_str)))
            except ValueError:
                W = None

    edges = set()
    # skip header line; parse E_* lines
    for line in lines[1:]:
        line = line.strip()
        if not line or line[0] == '#':
            continue
        parts = line.split()
        if len(parts) < 2:
            continue
        name, val_str = parts[0], parts[1]
        if not name.startswith("E_"):
            continue
        try:
            v = float(val_str)
        except ValueError:
            continue
        if v > 0.5:   # treat as "edge is used"
            edges.add(name)

    if W is None or not edges:
        return None, None

    pattern_key = tuple(sorted(edges))
    return W, pattern_key


def main():
    if len(sys.argv) != 3:
        print("Usage: filter_unique_trees.py <testcase> <netId>")
        print("Example: filter_unique_trees.py sample1_4_5 1")
        return

    testcase = sys.argv[1]
    try:
        net_id = int(sys.argv[2])
    except ValueError:
        print("Error: netId must be an integer")
        return

    basename = f"{testcase}_net{net_id}"
    pool_dir = os.path.join("pool", basename)
    lib_dir  = os.path.join("library", testcase, f"net{net_id}")

    if not os.path.isdir(pool_dir):
        print(f"Error: pool dir {pool_dir} not found")
        return

    os.makedirs(lib_dir, exist_ok=True)

    # seen[W] = {pattern_key: idx}
    seen = {}
    total_written = 0

    sol_files = sorted(
        f for f in os.listdir(pool_dir)
        if f.endswith(".sol") and f.startswith("len")
    )

    if not sol_files:
        print(f"No .sol files found in {pool_dir}")
        return

    for fname in sol_files:
        path = os.path.join(pool_dir, fname)
        W, pattern_key = parse_solution_file(path)
        if W is None or pattern_key is None:
            continue

        if W not in seen:
            seen[W] = {}

        if pattern_key in seen[W]:
            # duplicate pattern for this W, skip
            continue

        # new pattern
        idx = len(seen[W]) + 1
        seen[W][pattern_key] = idx
        out_name = f"len{W}_{idx}.txt"
        out_path = os.path.join(lib_dir, out_name)

        with open(out_path, "w") as g:
            g.write(f"# length {W}, pattern {idx}, from {fname}\n")
            for e in pattern_key:
                g.write(e + "\n")

        total_written += 1
        print(f"  wrote {out_path}")

    if total_written == 0:
        print(f"Done. No unique patterns found in {pool_dir}")
    else:
        print(f"Done. Wrote {total_written} unique patterns into {lib_dir}")


if __name__ == "__main__":
    main()
