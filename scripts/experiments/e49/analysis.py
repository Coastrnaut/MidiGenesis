"""E49 MGL grammar-fuzz census (MG-805, R6-174): the step list, run by run_experiment.py (outside ctest).

Round 7 MG-940 moved the analysis to C++ (tools/evidence/entries/e49.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`): without `mgl fuzz` and `mgl roundtrip` no further call;
2. arms (1+2) grammar and (4) uniform: `studio mgl fuzz --mode grammar|uniform` with successive seeds 20261203,
   20261204, ... until the replies' `cases` add up to TARGET, a call fails or a reply has no case (the next call
   depends on the last reply, so this loop stays here, research W6);
3. arm (3) bytes: TARGET spread over the seed documents (the 24 R6-004 songs and the stored Round 5 MGL);
4. `studio mgl roundtrip` on every seed document.
Then `mg_evidence entry analyze --entry E49` reads the recorded replies (MG-909), writes calls.json and
counterexamples.json and returns the result. Constants and deviations: `mg_evidence entry describe --entry E49`.
"""
from pathlib import Path

EVIDENCE_ENTRY = "E49"  # the runner reads deviations from `entry describe`


def seed_documents(root, k):
    root = Path(root)
    docs = sorted((root / k["SONGS"]).glob("*.mgl"))
    if (root / k["ROUND5"]).is_dir():
        docs += sorted((root / k["ROUND5"]).rglob("*.mgl"))
    return docs


class Loop:
    """The calls of the census in order: steps.json `sequence` (fuzz, short and roundtrip items)."""

    def __init__(self, ctx, k):
        self.ctx, self.k, self.sequence = ctx, k, []
        self.seed0 = k["SEED0"] + k["SEED_SHIFT"]  # D16: SEED_SHIFT 0 when registered, off-list in tests

    def fuzz(self, arm, mode, seed, cases, doc=None):
        args = ["mgl", "fuzz", "--mode", mode, "--cases", str(cases), "--seed", str(seed)]
        args += ["--mgl", str(doc)] if doc else []
        code, env = self.ctx.studio("release", "midigenesis_ws", args, timeout=self.k["TIMEOUT"])
        self.sequence.append({"kind": "fuzz", "call": self.ctx.calls, "arm": arm, "mode": mode, "seed": seed,
                              "document": doc.name if doc else None})
        return (env or {}).get("result") if code == 0 else None

    def successive(self, arm, mode):
        total = k = 0
        while total < self.k["TARGET"] and k < self.k["MAX_CALLS"]:
            res = self.fuzz(arm, mode, self.seed0 + k, min(self.k["MAX_CASES_PER_CALL"], self.k["TARGET"] - total))
            k += 1
            if res is None:
                return
            if not res.get("cases"):  # a reply without cases ends the arm, as the old loop
                break
            total += res["cases"]
        if total < self.k["TARGET"]:
            self.sequence.append({"kind": "short", "arm": arm, "total": total, "calls": k})

    def bytes_arm(self, docs):
        base, extra = divmod(self.k["TARGET"], len(docs))
        for i, doc in enumerate(docs):
            left, k = base + (i < extra), 0
            while left > 0:
                n = min(self.k["MAX_CASES_PER_CALL"], left)
                if self.fuzz("bytes", "bytes", self.seed0 + k, n, doc) is None:
                    return
                left, k = left - n, k + 1

    def roundtrip(self, doc):
        self.ctx.studio("release", "midigenesis_ws", ["mgl", "roundtrip", "--mgl", str(doc)], timeout=600)
        self.sequence.append({"kind": "roundtrip", "call": self.ctx.calls, "document": doc.name,
                              "short": self.ctx.short(str(doc))})


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"no_binaries": True})
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    steps = {"no_binaries": False, "help_call": ctx.calls, "seed_documents": [], "sequence": []}
    have = {c["id"] for c in ((cat or {}).get("result") or {}).get("commands", [])}
    missing = [c for c in ("mgl fuzz", "mgl roundtrip") if c not in have]
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    docs = seed_documents(ctx.root, k)
    steps["seed_documents"] = [ctx.short(str(d)) for d in docs]
    if docs:
        loop = Loop(ctx, k)
        loop.successive("grammar", "grammar")
        loop.bytes_arm(docs)
        loop.successive("uniform", "uniform")
        for doc in docs:
            loop.roundtrip(doc)
        steps["sequence"] = loop.sequence
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
