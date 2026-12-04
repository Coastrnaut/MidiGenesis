"""Validate the Round 6 proposal artefacts (RP-159..RP-162).

Usage: python -I docs/lab/round6/tools/validate_round6.py
Checks ledger-proposal.json (schema parity with a pending Round 5 record, DAG, batches), prompts.md (one section per
feature, brief headings, eight prompts in order), experiments-r6.md (all fields, 1:1 with the proposal), theme and
inventory coverage, and round6-plan.md coverage when present. Autonomy rules (owner 2026-12-03): every feature cost
"offline" with no blocker and no owner-run wording in scope or acceptance, every experiment cost "offline", and every
experiment feature depends (transitively) on the studio CLI core R6-061; each experiment is owned by exactly one
experiment feature and vice versa. Feature and experiment ids may be non-contiguous but must be unique and sorted.
Unresolved predecessors are errors. Review rules (2026-12-03): R6-060 depends on every feature that is not its own
descendant (R6-001 reached transitively); a feature's text may name only R6 ids in its predecessor closure or among its
descendants (errors for the base tables and ids R6-198..R6-205, warnings for block features); every experiment whose
design uses a replay arm states its coverage gate on the E33 census or names the explicit dataset path it reads
(`.autonomy/evidence/MG-NNN/...`; a bare MG id is not enough), and a gate on E33 is also checked in the DAG: the census
owner R6-112 must be an ancestor of the entry's feature; readiness entries report `not estimable`, never 'not
distinguished'; exit codes declared by a feature must not redefine the R6-061 table (codes 11+ may be added). Second
review (2026-12-03): the R6 ids named in an experiment entry (every field) must lie in its feature's predecessor closure
or among its descendants, like feature text; every entry with a confirmatory primary (an inferential test, not a
census) has the E40 calibration feature R6-127 in its feature's ancestry. Exit 1 on any error.
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(ROOT)))
PENDING_KEYS = {"id", "name", "phase", "predecessors", "slug", "spec_path", "scope", "acceptance", "state", "attempts",
                "source_revision", "started_utc", "updated_utc", "checks", "evidence", "blocker", "divergence", "notes",
                "real_validation", "next_action"}
EXTRA = {"speckit_prompts", "paper_claims", "theme", "experiments", "evidence_expected", "files", "kind", "cost"}
SKILLS = ["specify", "clarify", "plan", "checklist", "tasks", "analyze", "implement", "converge"]
BRIEF = ["Goal", "Paper claims served", "Phase, kind, cost, predecessors", "Files and area",
         "Preregistered hypothesis and analysis", "Acceptance tests", "Data and fixtures", "Null result", "Constraints"]
EXP_FIELDS = ["Research question", "Claims and reasons", "Features", "Design (arms, baselines, ablations)",
              "Units, sample size and power or precision", "Primary metric", "Secondary metrics", "Analysis plan",
              "Stopping rule", "Exclusion rules", "Seeds and pinning", "Cost class", "Falsifier",
              "Back to the paper if supported", "Back to the paper if null", "Back to the paper if contrary"]
SPLIT = re.compile(r"(?<!\\)\|")
HERE = os.path.dirname(os.path.abspath(__file__))
RID = re.compile(r"R6-\d{3}")
STUDIO_CLI = "R6-061"
CENSUS_OWNER = "R6-112"  # E33 replay census
CALIBRATION = "R6-127"  # E40 statistical-method calibration
DATASET = re.compile(r"\.autonomy/evidence/MG-\d{3}/")
CONFIRM = re.compile(r"Wilcoxon|McNemar|permutation test|TOST|one-sided|exact test|binomial test|Cochran|OLS|joint test",
                     re.I)
BANNED = ("owner-run", "owner approval", "owner gate")
errors = []
warnings = []


def err(m):
    errors.append(m)


def warn(m):
    warnings.append(m)


def owned(fid):
    """Features whose text lives in the base tables (r6_features.py) or the review follow-up ids."""
    n = int(fid[3:])
    return n <= 60 or 198 <= n <= 205


def load_tables():
    """Feature text fields from the source tables (the rendered ledger keeps only scope and acceptance)."""
    if HERE not in sys.path:
        sys.path.insert(0, HERE)
    import build_proposal  # noqa: E402  (loads base tables and blocks; renders nothing on import)
    return {"R6-%03d" % f["n"]: f for f in build_proposal.FEATURES}


def feature_text(f):
    parts = [f["scope"], f["accept"], f["hyp"], f["null"], f["fixtures"], f["plan"]]
    parts += [q + " " + a for q, a in f["clarify"]]
    return " ".join(parts)


def studio_exit_table(f):
    """Parse '(0 ok, 2 usage, 3 io, ...)' after 'exit-code table' in the R6-061 scope; {} when absent."""
    m = re.search(r"exit-code table[^(]*\(([^)]*)\)", f["scope"]) if f else None
    if not m:
        return {}
    return {int(c): w.strip().split()[0].split("/")[0] for c, w in re.findall(r"(\d+) ([a-z][a-z /-]*)", m.group(1))}


def confirmatory(fields):
    """An entry has a confirmatory primary when its analysis plan names an inferential test and it is not a census.
    Shared with build_proposal.py, which adds R6-127 (E40) as a predecessor of every such entry's feature."""
    units = fields.get("Units, sample size and power or precision", "")
    analysis = fields.get("Analysis plan", "")
    if units.startswith("Descriptive census") or analysis.startswith("Descriptive census"):
        return False
    return bool(CONFIRM.search(analysis))


def read(p):
    with open(p, encoding="utf-8") as fh:
        return fh.read()


def gapped_reasons():
    cl, out = None, {}
    for line in read(os.path.join(ROOT, "inventory.md")).splitlines():
        m = re.match(r"### (C\d\d) ", line)
        if m:
            cl = m.group(1)
        m = re.match(r"\| (R\d) \|", line)
        if m and cl:
            cells = SPLIT.split(line.strip())[1:-1]
            out[cl + "-" + m.group(1)] = cells[5].strip()
    return out


def conflicts(a, b):
    return any(x == y or x.startswith(y.rstrip("/") + "/") or y.startswith(x.rstrip("/") + "/") for x in a for y in b)


def main():
    prop = json.loads(read(os.path.join(ROOT, "ledger-proposal.json")))
    r5 = json.loads(read(os.path.join(REPO, "docs", "round5", "ledger-append.json")))
    for k in ("format", "historical_count", "new_count", "cumulative_count", "plan", "warning", "features"):
        if k not in prop:
            err("wrapper missing " + k)
    if set(r5["features"][0]) != PENDING_KEYS:
        err("Round 5 reference record keys changed; update PENDING_KEYS")
    feats = prop["features"]
    ids = [f["id"] for f in feats]
    if prop["new_count"] != len(feats) or prop["cumulative_count"] != prop["historical_count"] + len(feats):
        err("counts inconsistent")
    if len(set(ids)) != len(ids):
        err("duplicate ids")
    if ids != sorted(ids):
        err("feature ids not sorted")
    for i in ids:
        if not re.fullmatch(r"R6-\d{3}", i):
            err("bad feature id " + i)
    byid = {f["id"]: f for f in feats}
    for f in feats:
        keys = set(f)
        if keys - PENDING_KEYS - EXTRA or PENDING_KEYS - keys or EXTRA - keys:
            err("%s keys differ: extra %s missing %s" % (f["id"], sorted(keys - PENDING_KEYS - EXTRA),
                                                         sorted((PENDING_KEYS | EXTRA) - keys)))
        if f["state"] != "pending" or f["attempts"] != 0 or f["checks"] or f["evidence"]:
            err(f["id"] + " not a pending default record")
        for k in ("scope", "acceptance", "phase"):
            if not f[k]:
                err(f["id"] + " empty " + k)
        if "ctest" not in f["acceptance"]:
            err(f["id"] + " acceptance names no ctest")
        for p in f["predecessors"]:
            if p != "MG-643" and p not in byid:
                err("%s unknown predecessor %s" % (f["id"], p))
        if f["kind"] not in ("build", "experiment", "research-only"):
            err(f["id"] + " bad kind")
        if f["cost"] != "offline":
            err(f["id"] + " cost is not offline (full autonomy)")
        if f["blocker"] is not None:
            err(f["id"] + " has a blocker (full autonomy)")
        if f["real_validation"] != {"state": "not_applicable"}:
            err(f["id"] + " real_validation is not not_applicable (full autonomy)")
        for k in ("scope", "acceptance"):
            low = f[k].lower()
            for bad in BANNED:
                if bad in low:
                    err("%s %s contains '%s' (full autonomy)" % (f["id"], k, bad))
        if f["kind"] == "experiment" and not f["experiments"]:
            err(f["id"] + " experiment feature without entry")
        if f["experiments"] and "null or contrary" not in f["acceptance"]:
            err(f["id"] + " experiment acceptance lacks the null-result rule")
        if not f["speckit_prompts"].startswith("docs/lab/round6/prompts.md#"):
            err(f["id"] + " speckit_prompts not pointing at prompts.md")
    if not any("MG-643" in f["predecessors"] for f in feats):
        err("no feature depends on MG-643")
    # DAG
    state = {}

    def visit(i, stack):
        if state.get(i) == 1:
            err("cycle at " + i)
            return
        if state.get(i) == 2 or i not in byid:
            return
        state[i] = 1
        for p in byid[i]["predecessors"]:
            visit(p, stack)
        state[i] = 2
    for i in ids:
        visit(i, [])

    def ancestors(i):
        out, todo = set(), list(byid[i]["predecessors"])
        while todo:
            p = todo.pop()
            if p in out:
                continue
            out.add(p)
            if p in byid:
                todo += byid[p]["predecessors"]
        return out
    for f in feats:
        if f["kind"] == "experiment" and STUDIO_CLI not in ancestors(f["id"]):
            err("%s experiment feature does not depend on the studio CLI %s" % (f["id"], STUDIO_CLI))
    desc = {i: set() for i in ids}
    for i in ids:
        for a in ancestors(i):
            if a in desc:
                desc[a].add(i)
    # R6-060 closes the round: every feature except R6-001 and its own descendants is a predecessor (finding 7).
    if "R6-060" in byid:
        want = {i for i in ids if i not in ("R6-001", "R6-060") and i not in desc["R6-060"]}
        have = set(byid["R6-060"]["predecessors"])
        if want - have:
            err("R6-060 misses predecessors: %s" % ", ".join(sorted(want - have)))
        if have - want - {"MG-643"}:
            err("R6-060 has unexpected predecessors: %s" % ", ".join(sorted(have - want)))
    # R6-090 (evidence release) depends on every experiment feature that is not its own descendant.
    if "R6-090" in byid:
        miss = sorted(f["id"] for f in feats if f["kind"] == "experiment" and f["id"] not in desc["R6-090"]
                      and f["id"] not in byid["R6-090"]["predecessors"])
        if miss:
            err("R6-090 misses experiment predecessors: %s" % ", ".join(miss))
    # Named ids outside the predecessor closure (finding 7): a feature may name its ancestors and its descendants.
    tables = load_tables()
    for i in ids:
        if i in ("R6-060",) or i not in tables:
            continue
        ok = ancestors(i) | desc[i] | {i, "R6-004"}  # R6-004 fixtures are named descriptively by many features
        bad = sorted(set(RID.findall(feature_text(tables[i]))) - ok)
        if bad:
            (err if owned(i) else warn)("%s names %s outside its predecessor closure (add the edge or drop the name)" % (
                i, ", ".join(bad)))
    # Exit codes (finding 13): a feature may not redefine the R6-061 table; new codes start at 11.
    table = studio_exit_table(tables.get(STUDIO_CLI))
    if not table:
        warn("TODO exit-code rule skipped: R6-061 exit-code table not found in its scope text")
    else:
        for i in ids:
            if i == STUDIO_CLI or i not in tables:
                continue
            text = feature_text(tables[i])
            for m in re.finditer(r"exit[- ]?codes?[^.;()]{0,60}\(([^)]*)\)", text, flags=re.I):
                pairs = re.findall(r"(?:^|[,;])\s*(\d+) ([a-z][a-z/-]*)", m.group(1))
                if len(pairs) < 2:
                    continue  # prose in parentheses, not a code list
                for c, w in pairs:
                    c = int(c)
                    if c in table and w.split("/")[0] != table[c]:
                        err("%s exit code %d '%s' redefines R6-061 '%s'" % (i, c, w, table[c]))
                    elif c not in table and c < 11:
                        err("%s exit code %d '%s' is not in the R6-061 table (new codes start at 11)" % (i, c, w))
            for m in re.finditer(r"\bexit(?:s| with| code| status)? (\d+)\b", text, flags=re.I):
                c = int(m.group(1))
                if c not in table and c < 11:
                    err("%s uses exit code %d, which the R6-061 table does not define" % (i, c))
    # batches
    seen, pos = [], {"MG-643": 0}
    for b in prop["batches"]:
        members = [byid[i] for i in b["features"]]
        nb = sum(m["kind"] != "research-only" for m in members)
        if nb > 6 or len(members) - nb > 2:
            err("batch %d over capacity" % b["index"])
        for a in range(len(members)):
            for c in range(a + 1, len(members)):
                if conflicts(members[a]["files"], members[c]["files"]):
                    err("batch %d shares files: %s %s" % (b["index"], members[a]["id"], members[c]["id"]))
        for m in members:
            for p in m["predecessors"]:
                if p != "MG-643" and p not in byid:
                    continue  # already reported as an unknown predecessor
                if pos.get(p, 10 ** 6) >= b["index"]:
                    err("batch %d: %s predecessor %s not earlier" % (b["index"], m["id"], p))
        for m in members:
            pos[m["id"]] = b["index"]
        seen += b["features"]
    if sorted(seen) != sorted(ids):
        err("batches do not cover every feature exactly once")
    # themes and coverage
    themes = prop["themes"]
    for t in sorted(themes, key=lambda x: int(x[1:])):
        if not any(f["theme"] == t for f in feats):
            err("theme %s has no feature" % t)
    for f in feats:
        if f["theme"] not in themes:
            err(f["id"] + " unknown theme")
    gap = gapped_reasons()
    covered = {r for f in feats for r in f["paper_claims"]}
    excluded = {r for r, t in gap.items() if t == "none"}
    for r, t in gap.items():
        if r not in covered and r not in excluded:
            err("gapped reason %s (%s) not covered" % (r, t))
    for r in covered:
        if r not in gap:
            err("unknown reason id " + r)
    n_gapped = sum(1 for t in gap.values() if t != "none")
    # experiments
    text = read(os.path.join(ROOT, "experiments-r6.md"))
    entries = re.split(r"^## (E\d\d)\s*$", text, flags=re.M)
    ent = {entries[k]: entries[k + 1] for k in range(1, len(entries) - 1, 2)}
    for e, body in ent.items():
        for fl in EXP_FIELDS:
            m = re.search(r"^- \*\*%s\*\*: (.+)$" % re.escape(fl), body, flags=re.M)
            if not m or not m.group(1).strip():
                err("%s missing field %s" % (e, fl))
    eids = re.findall(r"^## (E\d\d)\s*$", text, flags=re.M)
    if len(set(eids)) != len(eids):
        err("duplicate experiment ids")
    if eids != sorted(eids):
        err("experiment ids not sorted")
    for e, body in ent.items():
        m = re.search(r"^- \*\*Cost class\*\*: (.+)$", body, flags=re.M)
        if not m or m.group(1).strip() != "offline":
            err("%s cost class is not offline (full autonomy)" % e)
    owners = {}
    for f in feats:
        if f["kind"] == "experiment" and len(f["experiments"]) != 1:
            err("%s experiment feature must reference exactly one experiment (has %d)" % (f["id"], len(f["experiments"])))
        if f["kind"] != "experiment" and f["experiments"]:
            err("%s is not an experiment feature but references %s" % (f["id"], ", ".join(f["experiments"])))
        for x in f["experiments"]:
            owners.setdefault(x, []).append(f["id"])
    for e, body in ent.items():
        fs = owners.get(e, [])
        if len(fs) != 1:
            err("%s is referenced by %d experiment features (%s), need exactly one" % (e, len(fs), ", ".join(fs) or "-"))
        m = re.search(r"^- \*\*Features\*\*: (.+)$", body, flags=re.M)
        listed = set(re.findall(r"R6-\d{3}", m.group(1))) if m else set()
        for fid in fs:
            if fid not in listed:
                err("%s Features field does not list its experiment feature %s" % (e, fid))
        for fid in listed:
            if fid not in byid:
                err("%s Features field names unknown feature %s" % (e, fid))
    # Replay arms must be coverage-gated (finding 1); readiness entries never report 'not distinguished'.
    for e, body in ent.items():
        fld = {}
        for fl in ("Design (arms, baselines, ablations)", "Units, sample size and power or precision", "Analysis plan",
                   "Stopping rule", "Back to the paper if null"):
            m = re.search(r"^- \*\*%s\*\*: (.+)$" % re.escape(fl), body, flags=re.M)
            fld[fl] = m.group(1) if m else ""
        design = fld["Design (arms, baselines, ablations)"]
        gate_txt = " ".join(fld[k] for k in fld if k != "Back to the paper if null")
        design = re.sub(r"replay arm (is )?not applicable|no replay arm", "", design, flags=re.I)
        if e != "E33" and re.search(r"\breplay (arm|stratum|cell)|\(replay\)|replay of stored", design, flags=re.I):
            gated_e33 = "E33" in gate_txt
            if not gated_e33 and not DATASET.search(gate_txt):
                err("%s uses a replay arm but states no coverage gate on E33 or an explicit dataset path" % e)
            if gated_e33:
                for fid in owners.get(e, []):
                    if CENSUS_OWNER in byid and CENSUS_OWNER not in ancestors(fid):
                        err("%s is gated on E33 but its feature %s does not depend on the census owner %s" % (
                            e, fid, CENSUS_OWNER))
        if "readiness entry" in design.lower():
            null = fld["Back to the paper if null"].lower()
            if "not estimable" not in null or "not distinguished" in null.replace("never reported as 'not distinguished'", ""):
                err("%s is a readiness entry but its null text is not the 'not estimable' wording" % e)
    # Entry text closure (second review N10) and calibration before confirmatory analyses (N5).
    for e, body in ent.items():
        fs = owners.get(e, [])
        if len(fs) != 1 or fs[0] not in byid:
            continue
        fid = fs[0]
        ok = ancestors(fid) | desc[fid] | {fid, "R6-004"}
        flds = dict(re.findall(r"^- \*\*([^*]+)\*\*: (.+)$", body, flags=re.M))
        bad = sorted(set(RID.findall(" ".join(flds.values()))) - ok)
        if bad:
            err("%s (feature %s) names %s outside the feature's predecessor closure (add the edge or drop the name)" % (
                e, fid, ", ".join(bad)))
        if CALIBRATION in byid and fid != CALIBRATION and confirmatory(flds) and CALIBRATION not in ancestors(fid):
            err("%s has a confirmatory primary but its feature %s does not depend on the calibration feature %s (E40)" % (
                e, fid, CALIBRATION))
    named = {x for f in feats for x in f["experiments"]}
    if named != set(ent):
        err("experiments not 1:1: proposal-only %s, entries-only %s" % (sorted(named - set(ent)),
                                                                        sorted(set(ent) - named)))
    for kw in ("Freeze rule", "Holm", "Wilson", "No listening", "no human participants"):
        if kw.lower() not in text.lower():
            err("conventions miss " + kw)
    # prompts
    ptext = read(os.path.join(ROOT, "prompts.md"))
    secs = re.split(r"^## (R6-\d{3}) - .*$", ptext, flags=re.M)
    sec = {secs[k]: secs[k + 1] for k in range(1, len(secs) - 1, 2)}
    if list(sec) != ids:
        err("prompts.md sections %d do not match features %d in order" % (len(sec), len(ids)))
    for i, body in sec.items():
        f = byid.get(i)
        if not f:
            continue
        if '<a id="%s"></a>' % f["speckit_prompts"].split("#")[1] not in ptext:
            err(i + " anchor missing")
        for h in BRIEF:
            if not re.search(r"^- \*\*%s\*\*: \S" % re.escape(h), body, flags=re.M):
                err("%s brief missing %s" % (i, h))
        heads = re.findall(r"^#### (\d)\. /speckit-(\w+)$", body, flags=re.M)
        if [s for _, s in heads] != SKILLS or [int(n) for n, _ in heads] != list(range(1, 9)):
            err(i + " prompts not the eight skills in order")
        blocks = re.findall(r"```text\n(.*?)\n```", body, flags=re.S)
        if len(blocks) != 8:
            err(i + " needs 8 fenced prompts")
        for s, b in zip(SKILLS, blocks):
            if not b.startswith("/speckit-%s %s" % (s, i)):
                err("%s prompt %s does not start with its command and id" % (i, s))
        if len(blocks) == 8:
            impl = blocks[6]
            if f["kind"] == "research-only":
                if "governance|docs" not in impl:
                    err(i + " research-only implement lacks governance/docs ctest")
            else:
                for kw in ("windows-msvc-release", "windows-msvc-core-release", "-j 8", "belownormal",
                           "no Debug core build"):
                    if kw not in impl:
                        err("%s implement prompt lacks %s" % (i, kw))
            if "100% ticked" not in blocks[3]:
                err(i + " checklist prompt lacks the checklist rule")
            if f["experiments"]:
                low = body.lower()
                for kw in ("seed", "sha256", "diagnostic", "null", "owner cap", "silent provider fallback"):
                    if kw not in low:
                        err("%s experiment prompts lack %s" % (i, kw))
                for x in f["experiments"]:
                    if x not in blocks[5]:
                        err("%s analyze prompt does not compare with %s" % (i, x))
    for bad in ("Co-Authored-By", "Generated with", "Owner gate"):
        for name, t in (("prompts.md", ptext), ("experiments-r6.md", text)):
            if bad.lower() in t.lower():
                err("%s contains %s" % (name, bad))
    # plan coverage (RP-159)
    plan_p = os.path.join(ROOT, "round6-plan.md")
    if os.path.exists(plan_p):
        plan = read(plan_p)
        for r, t in gap.items():
            if t != "none" and r not in plan:
                err("round6-plan.md does not map " + r)
        for t in themes:
            if not re.search(r"^### %s\b" % t, plan, flags=re.M):
                err("round6-plan.md lacks theme section " + t)
        for kw in ("Hypothesis", "Falsifier", "Baselines and ablations", "Cost class", "Why worth building",
                   "Results back to the paper"):
            if plan.count("**%s**" % kw) < len(themes):
                err("round6-plan.md: field %s not in every theme" % kw)
        for kw in ("Round 6 evidence release", "Full autonomy", "Scriptable studio CLI", STUDIO_CLI):
            if kw not in plan:
                err("round6-plan.md lacks " + kw)
        for bad in ("Owner gate", "Owner-gated"):
            if bad in plan:
                err("round6-plan.md contains " + bad)
    print("features %d, batches %d, experiments %d, prompt sections %d, gapped reasons %d covered %d" % (
        len(feats), len(prop["batches"]), len(ent), len(sec), n_gapped, len(covered & set(gap))))
    for w in warnings:
        print("WARNING " + w)
    for e in errors:
        print("ERROR " + e)
    print("errors: %d" % len(errors))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
