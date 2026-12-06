"""MG-789 governance.r6_journal_kill_points: the reference run lists its kill points in order; the first point of each
kind (stage start, stage completion, atomic write, bundling) is always taken and the rest are drawn with the fixed seeds
1..56 from all points, 60 in all. Each run is killed there (taskkill /F /T), resumed, and must reach the reference
content root."""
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


def main():
    bins = PP.bins_from_args()
    f = []
    with PP.three(bins) as p:
        _, root, labels = RC.reference(p, bins, "ref")
        if any(not any(lab.startswith(k) for lab in labels) for k in RC.KINDS):
            f.append(f"reference run lacks a kill point kind: {labels}")
            return PP.report(NAME, f)
        points = chosen(labels)
        ok = 0
        for k, at in enumerate(points):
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
    kinds = {k: sum(1 for at in points if labels[at - 1].startswith(k)) for k in RC.KINDS}
    return PP.report(NAME, f, f"{ok}/{len(points)} kill points of {len(labels)} resumed to the reference root; {kinds}")


if __name__ == "__main__":
    sys.exit(main())
