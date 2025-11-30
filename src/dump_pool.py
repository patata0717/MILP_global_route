import gurobipy as gp
import os
import sys


def main():
    # ------------------------------------------------------------
    # Usage:
    #   dump_pool.py <basename> <maxLen>
    #       -> auto-mode: first find optimal length L*, then
    #          enumerate W = maxLen, maxLen-1, ..., L*
    #
    #   dump_pool.py <basename> <maxLen> <minLen>
    #       -> manual range: enumerate W = maxLen .. minLen
    #          (inclusive, descending), no optimal-length step
    #
    # <basename> corresponds to LP/<basename>.lp
    # Example:
    #   dump_pool.py sample2_4_5_net1 9 9   # only wirelength=9
    #   dump_pool.py sample2_4_5_net1 10 9  # wirelength=10 and 9
    # ------------------------------------------------------------
    if len(sys.argv) not in (3, 4):
        print("Usage:")
        print("  dump_pool.py <basename> <maxLen>")
        print("  dump_pool.py <basename> <maxLen> <minLen>")
        print("    <basename> corresponds to LP/<basename>.lp")
        print("Examples:")
        print("  dump_pool.py sample2_4_5_net1 9")
        print("  dump_pool.py sample2_4_5_net1 10 9")
        sys.exit(1)

    basename = sys.argv[1]

    try:
        max_len = int(sys.argv[2])
    except ValueError:
        print("Error: maxLen must be an integer")
        sys.exit(1)

    manual_min = None
    if len(sys.argv) == 4:
        try:
            manual_min = int(sys.argv[3])
        except ValueError:
            print("Error: minLen must be an integer")
            sys.exit(1)

    model_file = os.path.join("LP", f"{basename}.lp")
    pool_root = "pool"
    pool_dir = os.path.join(pool_root, basename)

    if not os.path.isfile(model_file):
        print(f"Error: model file {model_file} not found")
        sys.exit(1)

    # ------------------------------------------------------------
    # Decide min_len (smallest W we will enumerate)
    # ------------------------------------------------------------
    if manual_min is None:
        # Auto-mode: first solve original model to get optimal wirelength
        print(f"Reading model {model_file} to compute optimal wirelength...")
        base_model = gp.read(model_file)
        base_model.optimize()

        if base_model.Status != gp.GRB.OPTIMAL:
            print(f"Error: model {model_file} did not solve to optimality, "
                  f"status {base_model.Status}")
            sys.exit(1)

        best_len = base_model.ObjVal
        best_len_int = int(round(best_len))
        print(f"Best wirelength for {basename} = {best_len} (rounded {best_len_int})")

        min_len = best_len_int
        if max_len < min_len:
            print(f"[WARN] maxLen {max_len} < best wirelength {min_len},")
            print(f"       starting enumeration from {min_len} instead.")
            max_len = min_len

        base_model.dispose()
    else:
        # Manual range mode: user specifies [minLen, maxLen]
        min_len = manual_min
        if min_len > max_len:
            print(f"Error: minLen ({min_len}) > maxLen ({max_len})")
            sys.exit(1)
        print(f"Enumerating wirelengths from {max_len} down to {min_len} "
              f"for {basename} (manual range).")

    os.makedirs(pool_root, exist_ok=True)
    os.makedirs(pool_dir, exist_ok=True)

    total_written = 0

    # ------------------------------------------------------------
    # Enumerate each length W from max_len down to min_len
    # ------------------------------------------------------------
    for W in range(max_len, min_len - 1, -1):
        print(f"\n=== Enumerating wirelength = {W} for {basename} ===")

        m = gp.read(model_file)

        # Collect all edge-selection vars E_*
        E_vars = [v for v in m.getVars() if v.VarName.startswith("E_")]
        if not E_vars:
            print("  No E_ variables found, skipping.")
            m.dispose()
            continue

        # Fix total length: sum(E) = W
        m.addConstr(gp.quicksum(E_vars) == W, name=f"len_eq_{W}")

        # Dummy objective (all feasible sols have cost 0)
        m.setObjective(0.0, gp.GRB.MINIMIZE)

        # Pool parameters: search many feasible solutions for this W
        m.Params.MIPGap = 0.0
        m.Params.PoolSearchMode = 2      # enumerate as many as it can
        m.Params.PoolSolutions = 1000    # upper bound on number of pool sols
        m.Params.PoolGap = 0.0
        m.Params.TimeLimit = 60.0        # seconds; adjust if you want

        m.optimize()

        if m.Status == gp.GRB.INFEASIBLE:
            print(f"  W={W}: model infeasible (no Steiner tree with this length).")
            m.dispose()
            continue

        if m.Status not in (gp.GRB.OPTIMAL, gp.GRB.TIME_LIMIT):
            print(f"  W={W}: status {m.Status}, skipping.")
            m.dispose()
            continue

        print(f"  W={W}: SolCount = {m.SolCount}")

        for k in range(m.SolCount):
            m.Params.SolutionNumber = k
            # compute wirelength from E_* (should be W, up to FP noise)
            wire = sum(v.Xn for v in E_vars)

            fname = os.path.join(pool_dir, f"len{W}_pool_{k}.sol")
            with open(fname, "w") as f:
                f.write(f"# pool solution {k}, wirelength = {wire}\n")
                for v in m.getVars():
                    val = v.Xn
                    if abs(val) > 1e-9:
                        f.write(f"{v.VarName} {val}\n")

            total_written += 1
            print(f"    wrote {fname}")

        m.dispose()

    print(f"\nTotal pool solutions written for {basename}: {total_written}")


if __name__ == "__main__":
    main()
