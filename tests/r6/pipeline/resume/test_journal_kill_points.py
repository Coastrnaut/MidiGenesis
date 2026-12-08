"""MG-789 governance.r6_journal_kill_points: the reference run lists its kill points in order; the first point of each
kind (stage start, stage completion, atomic write, bundling) is always taken and the rest are drawn with the fixed seeds
1..56 from all points, 60 in all. Each run is killed there (its whole tree, RC.kill_tree), resumed, and must reach the
reference content root.

Chore C31 (2026-12-07): --shard K/N takes every N-th point of that same list, starting at the K-th (default 1/1, all 60),
so ctest runs four shards in parallel; together they kill and resume at exactly the 60 points of one full run."""
import argparse
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import resume_common as RC  # noqa: E402

PP = RC.PP
NAME = "r6_journal_kill_points"
TOTAL = 60


def chosen(labels):
    forced = [next(i + 1 for i, lab in enumerate(labels) if lab.startswith(kind)) for kind in RC.KINDS]
    drawn = [random.Random(seed).randrange(len(labels)) + 1 for seed in range(1, TOTAL - len(forced) + 1)]
    return forced + drawn


def shard():
    ap = argparse.ArgumentParser()
    ap.add_argument("--shard", default="1/1")
    k, _, n = ap.parse_known_args()[0].shard.partition("/")
    if not (k.isdigit() and n.isdigit() and 1 <= int(k) <= int(n)):
        raise SystemExit("test_journal_kill_points: --shard must be K/N with 1 <= K <= N")
    return int(k), int(n)


def main():
    bins = PP.bins_from_args()
    k_shard, n_shard = shard()
    f = []
    with PP.three(bins) as p:
        _, root, labels = RC.reference(p, bins, "ref")
        if any(not any(lab.startswith(k) for lab in labels) for k in RC.KINDS):
            f.append(f"reference run lacks a kill point kind: {labels}")
            return PP.report(NAME, f)
        points = chosen(labels)
        ok = 0
        mine = [(k, at) for k, at in enumerate(points) if k % n_shard == k_shard - 1]
        for k, at in mine:
            out, label = RC.killed(p, bins, f"k{k}", at)
            if label != labels[at - 1]:
                f.append(f"#{k} point {at}: paused at {label}, want {labels[at - 1]}")
                continue
            r = RC.resume(p, bins, out)
            if r.returncode or (r.doc or {}).get("outcome") != "complete":
                f.append(f"#{k} {label}: resume exit {r.returncode} {r.stdout[-200:]} {r.stderr[-200:]}")
            elif PP.content_root(out) != root:
                f.append(f"#{k} {label}: resumed content root differs from the reference")
            else:
                ok += 1
    kinds = {k: sum(1 for _, at in mine if labels[at - 1].startswith(k)) for k in RC.KINDS}
    return PP.report(NAME, f, f"shard {k_shard}/{n_shard}: {ok}/{len(mine)} of the {len(points)} kill points of "
                              f"{len(labels)} resumed to the reference root; {kinds}")


if __name__ == "__main__":
    sys.exit(main())
