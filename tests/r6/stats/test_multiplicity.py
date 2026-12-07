"""governance.r6_multiplicity_* (MG-709, R6-123): the multiplicity registry with claim-reason families.

  python -I tests/r6/stats/test_multiplicity.py --part registry|unregistered|claim_families [--evidence FILE]

registry:       the committed registry regenerates byte-identically from the frozen entries and its sha256 is recorded;
                every contrast primary sits in exactly one confirmatory family equal to its family field, which is one
                of its moves; no other entry has a key; a hand-edited registry and a changed registry without a
                deviation entry are refused (a deviation naming the new hash is accepted); five planted bad entries
                are refused at freeze.
unregistered:   result-time refusals (unregistered p, two primary p, census p, secondary p without id, adjusted keys)
                and the runner end to end (exit 5, not_run).
claim_families: a two-entry reason family is adjusted across both members, a member that did not run counts as p = 1
                and is listed, exploratory BH, a constructed Holm example and the published BH 1995 example, both
                against brute-force definitions; one Holm and one BH definition under scripts/experiments/, and the
                runner and the freeze tool call neither. Offline; planted roots live in temporary folders.
"""
import json
import random
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
EXP = ROOT / "scripts" / "experiments"
sys.path.insert(0, str(EXP))  # python -I leaves the script directory off sys.path
sys.path.insert(0, str(ROOT / "tests" / "r6" / "runner"))
import freeze  # noqa: E402
import plant as P  # noqa: E402
import stats  # noqa: E402

failures = []
notes = {}


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


# ---------------------------------------------------------------- planted entries

def add_entry(root, eid, **fields):
    """Append a planted entry (a copy of E94 with the given field values) and its Index row; returns the file text
    before the change so the caller can restore it."""
    exp = root / freeze.EXPERIMENTS
    before = exp.read_text(encoding="utf-8").replace("\r\n", "\n")
    body = freeze.entry_texts(before)["E94"].replace("E94", eid).replace("e94", eid.lower())
    for name, value in fields.items():
        body = re.sub(r"^- \*\*" + re.escape(name) + r"\*\*: .*$", f"- **{name}**: {value}", body, flags=re.M)
    row = f"| [{eid}](#{eid.lower()}) | Planted MG-709 entry | x | - | - | R6-123 | offline | " \
          f"`{freeze.sha256_text(body)}` |"
    last = [ln for ln in before.split("\n") if ln.startswith("| [E97]")][0]
    text = before.replace(last, last + "\n" + row) + "\n" + body + "\n"
    exp.write_bytes(text.encode("utf-8"))
    return before


BAD_ENTRIES = {  # what: (fields, refusal text)
    "contrast without family": ({"Claim family (Holm)": "none (no inferential p)"}, "without a claim family"),
    "family not a Cxx-Rn id": ({"Claim family (Holm)": "C94", "Claim reasons it may move": "C94"}, "not a claim-reason"),
    "family not among its moves": ({"Claim family (Holm)": "C94-R2", "Claim reasons it may move": "C94-R1"},
                                   "not among its moves"),
    "family on a census": ({"Evidence weight": "census"}, "on a census entry"),
    "primary with two p-values": ({"Support predicate": "p_raw < 0.05 and holm_p < 0.05"}, "names 2 p-values"),
}


# ---------------------------------------------------------------- part registry

def part_registry():
    entries, _ = freeze.load(ROOT)
    reg = freeze.registry(entries)
    text = freeze.registry_text(reg)
    check(freeze.read_text_lf(ROOT / freeze.REGISTRY) == text, "committed registry does not regenerate byte-identically")
    rec = (freeze.read_frozen(ROOT) or {}).get("multiplicity_registry") or {}
    check(rec.get("sha256") == freeze.sha256_text(text), f"registry sha256 not recorded in frozen.json: {rec}")
    check(freeze.check(ROOT) == [], f"freeze --check on the repository: {freeze.check(ROOT)}")
    conf = {f: v["members"] for f, v in reg["families"].items() if v["kind"] == "confirmatory"}
    contrast = [e for e in entries.values() if e.weight == "contrast"]
    for e in contrast:
        homes = [f for f, members in conf.items() if f"{e.id}.primary" in members]
        check(homes == [e.family] and e.family in e.moves, f"{e.id}: primary in {homes}, family {e.family}, "
                                                           f"moves {e.moves}")
    others = [e.id for e in entries.values() if e.weight != "contrast" and reg["entries"][e.id]["keys"]]
    check(not others, f"non-contrast entries with registry keys: {others}")
    check(all(f.startswith(("E", "C")) for f in reg["families"]), "family id outside Cxx-Rn / Exx:exploratory")
    notes["registry"] = {"entries": len(entries), "contrast": len(contrast), "confirmatory_families": len(conf),
                         "sha256": rec.get("sha256")}

    with P.Planted() as pl:
        r = pl.root
        check(freeze.check(r) == [], f"planted root does not check clean: {freeze.check(r)}")
        regf = r / freeze.REGISTRY
        good = regf.read_bytes()
        edited = json.loads(good)
        edited["families"]["C94-R1"]["members"].append("E90.primary")  # planted post-freeze family edit
        regf.write_text(json.dumps(edited, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        probs = freeze.check(r)
        check(any("never hand-edited" in p for p in probs), f"hand-edited registry not refused: {probs}")
        run = pl.run("E94", "--dry-run")
        check(run.returncode == 7 and "freeze_mismatch" in run.stdout, f"runner accepted an edited registry: "
                                                                       f"{run.returncode} {run.stdout}")
        regf.write_bytes(good)
        # a changed registry (post-freeze test addition or move) without a deviation entry: simulate by an old hash
        fz = r / freeze.FROZEN
        frozen = json.loads(fz.read_text(encoding="utf-8"))
        cur = frozen["multiplicity_registry"]["sha256"]
        frozen["multiplicity_registry"]["sha256"] = "0" * 64
        fz.write_text(json.dumps(frozen, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        probs = freeze.check(r)
        check(any("no deviation entry" in p for p in probs), f"changed registry without deviation accepted: {probs}")
        code, msgs = freeze.write(r)
        check(code == 7, f"freeze --write accepted a changed registry without deviation: {code} {msgs}")
        frozen["multiplicity_registry"]["deviations"] = [{"date": "2026-12-05", "reason": "planted move",
                                                          "old": "0" * 64, "new": cur}]
        fz.write_text(json.dumps(frozen, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        check(freeze.check(r) == [], f"deviation naming the current hash not accepted: {freeze.check(r)}")
        code, msgs = freeze.write(r)
        check(code == 0, f"freeze --write with a deviation entry refused: {msgs}")
        refused = {}
        for what, (fields, why) in BAD_ENTRIES.items():
            before = add_entry(r, "E98", **fields)
            code, msgs = freeze.write(r)
            refused[what] = " ".join(msgs)
            check(code == 7 and "E98" in refused[what] and why in refused[what],
                  f"bad entry ({what}) not refused at freeze for '{why}': {code} {msgs}")
            (r / freeze.EXPERIMENTS).write_bytes(before.encode("utf-8"))
        notes["registry"]["planted_bad_entries_refused"] = refused


# ---------------------------------------------------------------- part unregistered

def result(p=0.01, **primary_extra):
    res = {"outcome": "support", "primary": {"estimate": 0.4, "interval": [0.1, 0.7], "p_raw": p, "mde": 0.8},
           "secondaries": [{"id": "pitch", "estimate": 0.2, "p_raw": 0.2}]}
    res["primary"].update(primary_extra)
    return res


def part_unregistered():
    entries, _ = freeze.load(ROOT)
    reg = freeze.registry(entries)
    contrast = next(e for e in entries.values() if e.weight == "contrast" and e.family)
    census = next(e for e in entries.values() if e.weight == "census")
    e15 = entries["E15"]

    def arms(by_arm):
        return {"outcome": "null", "primary": {"p_raw": None, "by_arm": by_arm}}

    cases = {
        "accepted": (result(), contrast, None),
        "unregistered p": (dict(result(), extra={"p_value": 0.03}), contrast, "extra.p_value"),
        "two primary p": (result(p_exact=0.02), contrast, "primary carries 2"),
        "census p": (dict(result(), primary={"estimate": 1.0, "p_raw": 0.04, "mde": "not_applicable"},
                          secondaries=[]), census, "primary.p_raw: p-value without a registry key"),
        "secondary p without id": (dict(result(), secondaries=[{"estimate": 0.1, "p_raw": 0.3}]), contrast,
                                   "secondaries.0.p_raw: secondary p-value without an id"),
        "adjusted key in a secondary": (dict(result(), secondaries=[{"id": "a", "p_raw": 0.3, "bh_adjusted": 0.6}]),
                                        contrast, "secondaries.0.bh_adjusted: adjusted value"),
        "q value": (result(q_value=0.04), contrast, "primary.q_value: adjusted value"),
        "outcome from an adjusted p": (result(support_holm=True), contrast, "primary.support_holm: adjusted value"),
        # an arm label naming the `studio stats adjust` command is a label, not an adjusted value, only as the key of an
        # arm block in the entry that registers catalog arms (E15, chore C30a); a key under it is checked
        "catalog arm label": (arms({"catalog:stats adjust": {"units": 24}}), e15, None),
        "adjusted key under a catalog arm": (arms({"catalog:stats adjust": {"holm_p": 0.1}}), e15,
                                             "primary.by_arm.catalog:stats adjust.holm_p: adjusted value"),
        "number directly under a catalog key": (arms({"catalog:stats adjust": 0.1}), e15,
                                                "primary.by_arm.catalog:stats adjust: adjusted value"),
        "catalog key in another entry": (result(by_arm={"catalog:stats adjust": {"units": 24}}), contrast,
                                         "primary.by_arm.catalog:stats adjust: adjusted value"),
    }
    seen = {}
    for what, (res, e, want) in cases.items():
        probs = freeze.result_p_problems(res, e, reg)
        seen[what] = probs
        if want is None:
            check(probs == [], f"{what}: refused {probs}")
        else:
            check(any(want in p for p in probs), f"{what}: want '{want}', got {probs}")
    check(freeze.result_p_problems({"outcome": "null", "primary": {"p_raw": None}}, census, reg) == [],
          "a null p on a census was refused")
    # end to end: the runner refuses an analysis that writes an unregistered p (exit 5, not_run)
    with P.Planted() as pl:
        ana = pl.root / "scripts/experiments/e94/analysis.py"
        ana.write_text(ana.read_text(encoding="utf-8") + '\n\n_base = analyze\n\n\ndef analyze(ctx):\n'
                       '    res = _base(ctx)\n    res["primary"]["details"] = {"p_value": 0.03}\n    return res\n',
                       encoding="utf-8")
        run = pl.run("E94", "--dry-run")
        res = pl.read(pl.dry_dir("E94"), "result.json")
        check(run.returncode == 5 and res.get("outcome") == "not_run" and "primary.details.p_value" in
              res.get("reason", ""), f"runner accepted an unregistered p: {run.returncode} {res}")
        seen["runner end to end"] = res.get("reason")
    notes["unregistered"] = seen


# ---------------------------------------------------------------- part claim_families

def holm_brute(ps, alpha):
    m, order = len(ps), sorted(range(len(ps)), key=lambda i: ps[i])
    adj, rej = [0.0] * m, [False] * m
    for rank, i in enumerate(order, 1):
        adj[i] = max(min(1.0, (m - j + 1) * ps[order[j - 1]]) for j in range(1, rank + 1))
        rej[i] = all(ps[order[j - 1]] <= alpha / (m - j + 1) for j in range(1, rank + 1))
    return adj, rej


def bh_brute(ps, q):
    m, order = len(ps), sorted(range(len(ps)), key=lambda i: ps[i])
    k = max([r for r in range(1, m + 1) if ps[order[r - 1]] <= r * q / m] or [0])
    adj, rej = [0.0] * m, [False] * m
    for rank, i in enumerate(order, 1):
        adj[i] = min(min(1.0, m * ps[order[j - 1]] / j) for j in range(rank, m + 1))
        rej[i] = rank <= k
    return adj, rej


def same(rows, adj, rej):
    return all(abs(r["adjusted_p"] - a) < 1e-12 and r["rejected"] == b for r, a, b in zip(rows, adj, rej))


def part_claim_families():
    out = {}
    with P.Planted() as pl:
        add_entry(pl.root, "E98", **{"Title": "Second planted entry of reason C94-R1"})
        code, msgs = freeze.write(pl.root)
        check(code == 0, f"second entry of C94-R1 not frozen: {msgs}")
        reg = freeze.read_registry(pl.root)
        fam = reg["families"].get("C94-R1", {})
        check(fam.get("members") == ["E94.primary", "E98.primary"], f"C94-R1 members: {fam}")
        adj = stats.adjust_families(reg, {"E94.primary": 0.01, "E98.primary": 0.04})["C94-R1"]["rows"]
        check([r["adjusted_p"] for r in adj] == [0.02, 0.04], f"two-entry family not adjusted with m = 2: {adj}")
        out["two_entry_family"] = adj
        missing = stats.adjust_families(reg, {"E94.primary": 0.01})["C94-R1"]["rows"]
        check(missing[1] == {"id": "E98.primary", "p": 1.0, "run": False, "adjusted_p": 1.0, "rejected": False}
              and missing[0]["adjusted_p"] == 0.02, f"not-run member not counted as p = 1: {missing}")
        out["not_run_member"] = missing
        sec = {"E94.secondary.a": 0.01, "E94.secondary.b": 0.04, "E94.secondary.c": 0.03}
        ex = stats.adjust_families(reg, dict(sec, **{"E94.primary": 0.01}))["E94:exploratory"]
        ps = [sec[k] for k in sorted(sec)]
        check(ex["correction"] == "bh" and ex["kind"] == "exploratory" and same(ex["rows"], *bh_brute(ps, 0.05)),
              f"exploratory family not BH: {ex}")
        out["exploratory"] = ex
    # a constructed four-test example checked against the step-down definition (not a published table)
    h = stats.holm([("a", 0.01), ("b", 0.04), ("c", 0.03), ("d", 0.005)])
    check([r["adjusted_p"] for r in h] == [0.03, 0.06, 0.06, 0.02] and [r["rejected"] for r in h] ==
          [True, False, False, True], f"Holm four-test example: {h}")
    # Benjamini and Hochberg 1995, JRSS B 57:289-300, doi:10.1111/j.2517-6161.1995.tb02031.x: the fifteen-p
    # worked example; BH rejects the four smallest at q 0.05
    bh95 = [0.0001, 0.0004, 0.0019, 0.0095, 0.0201, 0.0278, 0.0298, 0.0344, 0.0459, 0.3240, 0.4262, 0.5719,
            0.6528, 0.7590, 1.000]
    b = stats.bh(list(enumerate(bh95)))
    check([r["rejected"] for r in b] == [True] * 4 + [False] * 11, f"BH 1995 example: {b}")
    out["bh_1995_rejections"] = sum(r["rejected"] for r in b)
    rng, diffs = random.Random(20261203), 0
    for trial in range(400):
        m = rng.randint(1, 12)
        ps = [rng.choice([0.001, 0.01, 0.02, 0.04, 0.05, 0.2, 0.9]) if trial % 2 else rng.random() for _ in range(m)]
        diffs += not same(stats.holm(list(enumerate(ps))), *holm_brute(ps, 0.05))
        diffs += not same(stats.bh(list(enumerate(ps))), *bh_brute(ps, 0.05))
    check(diffs == 0, f"{diffs} differences from the brute-force definitions")
    out["brute_force_differences"] = diffs
    defs = {"holm": [], "bh": []}
    for f in sorted(EXP.rglob("*.py")):
        for name in defs:
            if re.search(r"^\s*def " + name + r"\s*\(", f.read_text(encoding="utf-8"), re.M):
                defs[name].append(f.relative_to(ROOT).as_posix())
    check(defs == {"holm": ["scripts/experiments/stats.py"], "bh": ["scripts/experiments/stats.py"]},
          f"Holm/BH definitions: {defs}")
    for src in ("freeze.py", "run_experiment.py"):
        code = "\n".join(ln.split("#", 1)[0] for ln in (EXP / src).read_text(encoding="utf-8").splitlines())
        check(not re.search(r"\b(?:holm|bh|adjust_families)\s*\(", code), f"{src} calls Holm or BH")
    out["definitions"] = defs
    notes["claim_families"] = out


PARTS = {"registry": part_registry, "unregistered": part_unregistered, "claim_families": part_claim_families}
NAMES = {"registry": "r6_multiplicity_registry", "unregistered": "r6_multiplicity_unregistered_refused",
         "claim_families": "r6_multiplicity_claim_families"}


def main(argv):
    part = argv[argv.index("--part") + 1] if "--part" in argv else None
    if part not in PARTS:
        print("usage: test_multiplicity.py --part registry|unregistered|claim_families [--evidence FILE]")
        return 2
    PARTS[part]()
    if "--evidence" in argv:
        ev = Path(argv[argv.index("--evidence") + 1])
        ev.parent.mkdir(parents=True, exist_ok=True)
        doc = json.loads(ev.read_text(encoding="utf-8")) if ev.is_file() else {}
        doc["schema"] = "midigenesis.r6.multiplicity_selftest.v1"
        doc.setdefault("parts", {})[part] = {"notes": notes.get(part), "failures": failures}
        ev.write_text(json.dumps(doc, indent=2, sort_keys=True, default=str) + "\n", encoding="utf-8")
    if failures:
        print(f"{NAMES[part]}: {len(failures)} failure(s)")
        return 1
    print(f"{NAMES[part]}: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
