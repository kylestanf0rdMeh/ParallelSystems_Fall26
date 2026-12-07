#!/usr/bin/env python3
#
#  Compares an output file against a reference, matching bodies by index.
#  usage: python3 check.py <output> <reference> [tolerance, default 1e-4]
#

import sys


def read_bodies(path):
    with open(path) as f:
        n = int(f.readline())
        bodies = {}
        for _ in range(n):
            fields = f.readline().split()
            bodies[int(fields[0])] = [float(v) for v in fields[1:]]
    return bodies


if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("usage: python3 check.py <output> <reference> [tolerance]")
        sys.exit(1)

    out = read_bodies(sys.argv[1])
    ref = read_bodies(sys.argv[2])
    tol = float(sys.argv[3]) if len(sys.argv) > 3 else 1e-4

    if out.keys() != ref.keys():
        print("FAIL: the two files do not hold the same indices")
        sys.exit(1)

    # mass is column 2, and -1 there marks a lost body
    lost_mismatch = sum(1 for i in ref if (out[i][2] < 0) != (ref[i][2] < 0))
    worst = max(abs(a - b) for i in ref for a, b in zip(out[i], ref[i]))

    print("bodies %d, lost in reference %d, lost mismatches %d, largest difference %g"
          % (len(ref), sum(1 for i in ref if ref[i][2] < 0), lost_mismatch, worst))

    if lost_mismatch > 0 or worst > tol:
        print("FAIL")
        sys.exit(1)
    print("ok")
