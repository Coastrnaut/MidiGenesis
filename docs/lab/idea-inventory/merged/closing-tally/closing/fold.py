"""Fold the full-review lane files into one full-review.tsv, and draft the mg_ledger commands.

Run (python -I, no third-party modules):
  python -I fold.py --dir <closing-tally folder> --out full-review.tsv --report fold-report.md \
      --ruling needs-research-ruling.tsv --alloc-map <alloc-cap-r8/map.tsv> --alloc-rows <alloc-cap-r8/rows.tsv> \
      --ledger <worktree>/.autonomy/ledger.json --commands ledger-commands.txt --root <worktree>

Steps:
 1. Build the item universe from the source files; one item = (item_set, item_id).
 2. Read every lane file; each row is a candidate verdict for one item (an id cell may list several ids, ';').
 3. Second checks: research-check-*.tsv new_verdict=change:<v> overrides the lane verdict; its AC text is kept.
 4. codex-adjustments.tsv wins over everything.
 5. Write one row per item, the report (missing, duplicates, conflicts, orphans), the needs-research-ruling list,
    and the mg_ledger command list (ledger-mapping.md explains each verdict). Nothing here edits a ledger.
"""
import argparse, glob, json, os, re, sys
from collections import defaultdict, OrderedDict

STD = ["entry_point", "start_state", "observable", "oracle", "test_ref", "evidence_type",
       "would_fail_on_plant", "residual"]
FLAGS = ["allocated", "acceptance_reviewed", "implemented", "tested"]
OUT_COLS = (["item_id", "item_set", "source_file:line", "reviewer_lane", "verdict", "evidence", "reason"]
            + STD + FLAGS + ["codex_status", "target", "mg_id", "ac_notes", "ac_text", "domain",
                             "needs_research_ruling", "lead_note"])

CLASS_A = ["covered", "a"]
R8_SETS = ["r8", "r8_covered"]
B_SETS = ["b_id", "pending_amend", "bundled", "pg", "c"]
# lane file pattern -> item sets the lane reviews (None = any set; Codex's returned pcps rows)
LANES = [
    ("full-review-cap*.tsv", ["cap"]),
    ("r8-full-review-*.tsv", R8_SETS), ("r8-review-l*.tsv", R8_SETS),
    ("covered-review-l*.tsv", ["r8_covered"]),
    ("full-review-a.tsv", CLASS_A), ("full-review-a2.tsv", CLASS_A), ("a-review-l*.tsv", CLASS_A),
    ("full-review-b.tsv", B_SETS),
    ("research-a-review-[0-9][0-9].tsv", ["research_a"]),   # -01..-12 only; -1/-2 are duplicates
    ("codex-pcps-review*.tsv", None), ("codex-review*.tsv", None),
    ("RECEIPTS/codex-r8-review-ac.tsv", R8_SETS),       # Codex's AC-level R8 review (its own 264 R8 ids)
]
CHECKS = [("research-check-*.tsv", ["cap"]), ("full-review-b-verify*.tsv", B_SETS),
          ("full-review-a-allunits-secondread*.tsv", CLASS_A)]   # second read: disagreements listed, no override
PLACEHOLDER = {"", "codex_pcps"}
EXTRA_DIRS = []   # set from --also
BATCH_ALLOC, BATCH_AMEND, STATES = [], [], {}   # rows for mg_ledger_batch allocate/amend-acceptance --from-tsv
ALIASES = {"item": "item_id", "unit_id": "item_id", "units": "item_id", "unit": "item_id", "ask": "item_id",
           "cap": "item_id", "kind": "item_set", "target_mg": "target", "passed_mg": "target",
           "corrected_ac": "ac_text", "ac": "ac_text", "new_ac": "ac_text", "acceptance": "ac_text", "receipt": "evidence"}


A_HEADER = ("item_id kind target_mg verdict evidence reason entry_point start_state observable oracle test_ref "
            "evidence_type would_fail_on_plant residual allocated acceptance_reviewed implemented tested domain").split()


def read_tsv(path):
    """(line number, row dict) for every data row; '#' lines are skipped, the first other line is the header.
    A class-a lane file written without a header (its first cell is an id) gets the full-review-a header."""
    with open(path, encoding="utf-8") as fh:
        lines = [(i + 1, l.rstrip("\r\n")) for i, l in enumerate(fh) if l.strip() and not l.startswith("#")]
    if not lines:
        return []
    head = lines[0][1].split("\t")
    if re.search(r"\d", head[0]) and head[1:2] in (["a"], ["covered"]):
        head = A_HEADER
        lines = [(0, "")] + lines
    return [(n, {h: (c[i].strip() if i < len(c) else "") for i, h in enumerate(head)})
            for n, c in ((n, l.split("\t")) for n, l in lines[1:])]


def norm(row):
    out = {}
    for k, v in row.items():
        k = ALIASES.get(k, k)
        if not out.get(k):
            out[k] = v
    return out


def build_universe(d):
    U, alias = OrderedDict(), {}

    def add(s, i, src, target="", **kw):
        if i and (s, i) not in U:
            U[(s, i)] = dict(src=src, target=target, **kw)

    unit_to_r8, unit_any = {}, {}
    for n, r in read_tsv(os.path.join(d, "c-allocation-draft.tsv")):
        did = r["draft_id"]
        ac = f"AC-{r['ac_no']}: {r['ac_action']}: {r['ac_acceptance']}"
        units = [u.strip() for u in re.split(r"[;,]\s*", r.get("unit_ids", "")) if u.strip()]
        if did.startswith("R8-"):     # R8 drafts are reviewed per AC row: R8-133/ac1
            k = f"{did}/ac{r['ac_no']}"
            add("r8", k, f"c-allocation-draft.tsv:{n}", r.get("nearest_mgs", ""), ac=[ac])
            for u in units:
                unit_to_r8.setdefault(u, k)
        elif did.startswith("CAP-"):  # CAP drafts are reviewed per feature
            if ("cap", did) in U:
                U[("cap", did)]["ac"].append(ac)
            else:
                add("cap", did, f"c-allocation-draft.tsv:{n}", r.get("nearest_mgs", ""), ac=[ac])
            for u in units:
                unit_any.setdefault(u, ("cap", did))
    for u, k in unit_to_r8.items():
        alias[("r8", u)] = k
        unit_any.setdefault(u, ("r8", k))
    alias["_unit_any"] = unit_any
    feat = defaultdict(list)          # R8-001 -> [R8-001/ac1, R8-001/ac2, ...] for lanes that review per feature
    for s_, k in U:
        if s_ == "r8":
            feat[k.split("/")[0]].append(("r8", k))
    alias["_r8_feature"] = feat
    for n, r in read_tsv(os.path.join(d, "rule8-ids.tsv")):   # pcps r8 rows are keyed by the rule-8 ask
        if r.get("first_unit") in unit_to_r8:
            alias.setdefault(("r8", r["ask"]), unit_to_r8[r["first_unit"]])
    for n, r in read_tsv(os.path.join(d, "e5-trace-eng.tsv")):
        if r["class"].startswith("a("):
            add("covered" if r["note"].startswith("pass") else "a", r["unit_id"], f"e5-trace-eng.tsv:{n}", r["target_id"])
        elif r["class"] == "b:id":
            add("b_id", r["unit_id"], f"e5-trace-eng.tsv:{n}", r["target_id"])
    dec = read_tsv(os.path.join(d, "r8-decisions.tsv"))
    for n, r in dec:   # bundled and covered rule-8 decisions are reviewed per decision row
        uid = r["units"] if r["units"] not in ("", "-") else f"r8-decisions.tsv:{n}"
        if r["decision"] == "covered":
            add("r8_covered", uid, f"r8-decisions.tsv:{n}", r["passed_mg"])
        elif r["decision"] == "bundled":
            add("bundled", uid, f"r8-decisions.tsv:{n}", r["target"])
    for n, r in read_tsv(os.path.join(d, "capability-regroup.tsv")):
        u, li = r["source_unit_id"], r["lands_in"]
        s = "pending_amend" if li.startswith("MG-") else "pg" if li.startswith(("PG", "DRAFT")) else None
        if s:
            add(s, u, f"capability-regroup.tsv:{n}", li, key=r.get("merged_key", ""))
    for n, r in read_tsv(os.path.join(d, "e5-c-destinations.tsv")):
        add("c", r["unit_id"], f"e5-c-destinations.tsv:{n}", r.get("destination", ""))
    for n, r in read_tsv(os.path.join(d, "research-current.tsv")):
        if r["class"].startswith("a("):
            add("research_a", r["unit_id"], f"research-current.tsv:{n}", r["item_or_route"], promise=r.get("summary", ""))
    return U, alias


def resolve(U, alias, sets, iid, kind):
    allsets = sorted({s for s, _ in U})
    head = re.split(r"[|\s]", iid.strip(), maxsplit=1)[0]
    for s in (sets or ([kind] if kind in allsets else []) + allsets):
        for x in (iid, head, re.sub(r":(child|copy\d*)$", "", head)):
            if (s, x) in U:
                return (s, x)
            if (s, x) in alias:
                return (s, alias[(s, x)])
    return None


def read_lanes(d, U, alias, patterns, skip_checks, receipts=""):
    rows_by_key, orphans, counts, seen = defaultdict(list), [], OrderedDict(), set()
    for pat, sets in patterns:
        if pat.startswith("RECEIPTS"):
            files = sorted(glob.glob(pat.replace("RECEIPTS", receipts)))
        else:   # --also folders first: a newer copy of a lane file there wins over the one in --dir
            files = [f for x in EXTRA_DIRS + [d] for f in sorted(glob.glob(os.path.join(x, pat)))]
        for f in files:
            name = os.path.basename(f)
            if name in seen or (skip_checks and re.search(r"verify|check", name)):
                continue
            seen.add(name)
            rows = read_tsv(f)
            counts[name] = len(rows)
            for n, r in rows:
                r = norm(r)
                r["_lane"], r["_codex"] = f"{name[:-4]}:{n}", name.startswith("codex")
                if r.get("ac_no") and re.fullmatch(r"R8-\d+", r.get("item_id", "")):
                    r["item_id"] = f"{r['item_id']}/ac{r['ac_no']}"      # AC-level R8 rows
                whole = r.get("item_id", "")
                if whole in ("", "-"):     # a '-' unit: the r8-decisions line in the evidence names the item
                    m = re.search(r"r8-decisions\.tsv:\d+", r.get("evidence", ""))
                    whole = m.group(0) if m else whole
                ids = [whole] if resolve(U, alias, sets, whole, "") else \
                    [x.strip() for x in whole.split(";") if x.strip()]
                hit = False
                for iid in ids:
                    key = resolve(U, alias, sets, iid, r.get("item_set", ""))
                    keys = [key] if key else alias["_r8_feature"].get(iid, []) if "r8" in (sets or []) else []
                    if not key and keys:
                        r["_feature_level"] = iid     # one verdict for the whole R8 feature
                    for key in keys:
                        rows_by_key[key].append(r)
                        hit = True
                if not hit:
                    orphans.append((name, n, r.get("item_id", "")))
    return rows_by_key, orphans, counts


def fold(a):
    d = a.dir
    U, alias = build_universe(d)
    amap = {}
    if a.alloc_map and os.path.exists(a.alloc_map):
        for l in open(a.alloc_map, encoding="utf-8"):
            p = l.rstrip("\n").split("\t")
            if len(p) == 2:
                amap[p[0]] = p[1]
    receipts = a.receipts or os.path.normpath(os.path.join(d, "../../../engineering/idea-inventory/reader-receipts"))
    cand, orphans, counts = read_lanes(d, U, alias, LANES, True, receipts)
    checks, orph2, counts2 = read_lanes(d, U, alias, CHECKS, False)
    # research rulings (research-rulings-*.tsv in --dir, plus --rulings files): above research-check, below Codex
    rulings = defaultdict(list)
    for f in sorted(set(glob.glob(os.path.join(d, "research-rulings-*.tsv")) + (a.rulings or []))):
        rr = read_tsv(f)
        counts2[os.path.basename(f)] = len(rr)
        for n, r in rr:
            key = resolve(U, alias, ["cap"], r["item_id"], "")
            if key:
                r["_lane"] = f"{os.path.basename(f)[:-4]}:{n}"
                rulings[key].append(r)
            else:
                orph2.append((os.path.basename(f), n, r["item_id"]))
    orphans += orph2
    counts.update(counts2)

    pcps, pcps_by_id = {}, {}
    for n, r in read_tsv(os.path.join(d, "codex-pcps-split.tsv")):
        iid = r["item_id"][5:] if r["item_id"].startswith("b:id|") else r["item_id"]
        sa = re.sub(r"^[A-Z0-9]+:(?=[A-Z])", "", r["source_alias"])
        k = (resolve(U, alias, [r["item_set"]], r["item_id"], r["item_set"])
             or (resolve(U, alias, ["b_id"], iid, "b_id") if iid != r["item_id"] else None)
             or alias["_unit_any"].get(r["source_alias"]) or alias["_unit_any"].get(sa)
             or resolve(U, alias, ALL_SETS, iid, "") or resolve(U, alias, ALL_SETS, sa, "")
             or (r["item_set"], r["item_id"]))
        if pcps.get(k) != "codex_only":
            pcps[k] = "codex_only" if r["owner"] == "codex" else "joint"
        pcps_by_id[r["split_id"]] = k

    not_passed_targets = []
    own_path = os.path.join(receipts, "codex-r8-review.tsv")
    for n, r in (read_tsv(own_path) if os.path.exists(own_path) else []):
        for k in alias["_r8_feature"].get(r["item_id"], []):
            pcps[k] = "codex_only"
        if r.get("frozen_ledger_state") in ("pending", "absent"):
            not_passed_targets.append((r["item_id"], r["target"], r["frozen_ledger_state"], r["verdict"]))
    ho_units = {}
    ho = next((p for p in [os.path.join(x, "codex-handoff-2.tsv") for x in EXTRA_DIRS + [d]] if os.path.exists(p)), "")
    for n, r in (read_tsv(ho) if os.path.exists(ho) else []):
        sets = {"covered": ["r8_covered", "covered"], "class-a": CLASS_A}.get(r["set"], [r["set"]])
        k = resolve(U, alias, sets, r["unit_or_units"], "")
        if k:
            pcps[k] = "codex_only"
            ho_units[(r["set"], r["ordinal"])] = k
        else:
            orphans.append(("codex-handoff-2.tsv", n, r["unit_or_units"]))
    conflicts = []
    # Codex pcps full review (reader-receipts/codex-pcps-full-review.tsv), keyed on split_id: Codex-only rows decide,
    # joint rows are an independent read (Claude's verdict stays; a different Codex verdict is listed as a conflict)
    cpf = next((p_ for p_ in [os.path.join(x, "codex-pcps-full-review.tsv") for x in EXTRA_DIRS + [receipts, d]]
                if os.path.exists(p_)), "")
    for n, r in (read_tsv(cpf) if cpf else []):
        k = pcps_by_id.get(r["split_id"])
        if not k or k not in U:
            orphans.append(("codex-pcps-full-review.tsv", n, f"{r['split_id']} {r['item_id']}"))
            continue
        r = norm(r)
        r["item_id"] = k[1]
        r["_lane"], r["_codex"] = f"codex-pcps-full-review:{n}", True
        raw = r.get("verdict", "")
        if k[0] == "cap" and raw:           # Codex's per-AC words -> one CAP verdict; the raw words stay in reason
            r["verdict"] = codex_cap_verdict(raw)
            r["reason"] = f"codex: {raw} | {r.get('reason', '')}"
            if r["verdict"] in ("fix_ac", "split") and r.get("ac_notes"):
                r["ac_text"] = r["ac_notes"]
        cand[k].append(r)
        counts["codex-pcps-full-review.tsv"] = counts.get("codex-pcps-full-review.tsv", 0) + 1
    # Codex handoff-3 review (reader-receipts/codex-handoff-3-review.tsv; input codex-handoff-3.tsv@f72f9b7a2):
    # kind=verdict rows are Codex review rows for items with no verdict; kind=lost_ac rows say where a drafted CAP AC
    # goes (restore into a row, a named destination id, or dropped with a reason). Columns are read tolerantly.
    h3 = next((p_ for p_ in [os.path.join(x, "codex-handoff-3-review.tsv") for x in EXTRA_DIRS + [receipts, d]]
               if os.path.exists(p_)), "")
    for n, r in (read_tsv(h3) if h3 else []):
        iid = r.get("item_id") or r.get("unit_id") or ""
        st = r.get("set") or r.get("item_set") or ""
        if (r.get("kind") or "").startswith("lost"):
            acs = [int(x_) for x_ in re.findall(r"\d+", r.get("draft_ac") or r.get("ac_no") or r.get("ac") or "")]
            H3_LOST[iid].append(dict(r, _lane=f"codex-handoff-3-review:{n}", _acs=acs))
            counts["codex-handoff-3-review.tsv"] = counts.get("codex-handoff-3-review.tsv", 0) + 1
            continue
        k = resolve(U, alias, [st] if st else ALL_SETS, iid, st)
        if not k:
            orphans.append(("codex-handoff-3-review.tsv", n, f"{st}:{iid}"))
            continue
        r = norm(r)
        r["item_id"] = k[1]
        r["_lane"], r["_codex"] = f"codex-handoff-3-review:{n}", True
        if k[0] == "cap" and r.get("verdict", "").split(":")[0] in ("partial", "not_delivered", "not_covered"):
            # a CAP draft whose ask is not (fully) delivered stays allocated as drafted; Codex's oracle goes in the note
            r["reason"] = f"codex handoff-3: {r['verdict']}; oracle: {r.get('oracle', '')} | {r.get('reason', '')}".strip(" |")
            r["verdict"] = "keep"
        cand[k].append(r)
        counts["codex-handoff-3-review.tsv"] = counts.get("codex-handoff-3-review.tsv", 0) + 1
    PCPS_R6.clear()
    for p6 in sorted({os.path.basename(p_): p_ for x in reversed(EXTRA_DIRS + [receipts, d])
                      for p_ in glob.glob(os.path.join(x, "codex-pcps-r6*.tsv"))}.values()):
        for n, r in read_tsv(p6):
            k = resolve(U, alias, ["cap"], r.get("cap_id") or r.get("item_id", ""), "cap")
            if not k:
                orphans.append((os.path.basename(p6), n, r.get("cap_id", "")))
                continue
            PCPS_R6.setdefault(k, []).append(dict(r, _lane=f"{os.path.basename(p6)[:-4]}:{n}"))
            counts[os.path.basename(p6)] = counts.get(os.path.basename(p6), 0) + 1
    # Codex handoff-2 review: keyed by (set, ordinal) through codex-handoff-2.tsv; unit and target must agree
    h2 = next((p_ for p_ in [os.path.join(x, "codex-handoff-2-review.tsv") for x in EXTRA_DIRS + [receipts, d]]
               if os.path.exists(p_)), "")
    for n, r in (read_tsv(h2) if h2 else []):
        k = ho_units.get((r["set"], r["ordinal"]))
        if not k or (k[1] != r["unit_or_units"] and resolve(U, alias, [k[0]], r["unit_or_units"], "") != k):
            orphans.append(("codex-handoff-2-review.tsv", n, f"{r['set']}:{r['ordinal']} {r['unit_or_units']}"))
            continue
        if r["target"] and U[k]["target"] and r["target"] not in U[k]["target"]:
            conflicts.append((k, "handoff-2 target differs", f"review {r['target']} vs source {U[k]['target']}"))
        r = norm(r)
        r["_lane"], r["_codex"] = f"codex-handoff-2-review:{n}", True
        if r.get("verdict", "").split(":")[0] in ("partial", "not_covered") and not r.get("residual", "").strip("- "):
            r["residual"] = "; ".join(x_ for x_ in [r.get("observable", ""), r.get("oracle", ""),
                                                    f"caller {r.get('caller_ref')}" if r.get("caller_ref") else ""] if x_)
        cand[k].append(r)
        counts["codex-handoff-2-review.tsv"] = counts.get("codex-handoff-2-review.tsv", 0) + 1
    errata = os.path.join(receipts, "codex-r8-c-errata.tsv")
    errata_rows = read_tsv(errata) if os.path.exists(errata) else []
    out, dups = [], []
    for key, info in U.items():
        real = [r for r in cand.get(key, []) if r.get("verdict", "") not in PLACEHOLDER]
        cx = [r for r in real if r["_codex"]]
        eng = [r for r in real if not r["_codex"]]
        placeholder = next((r for r in cand.get(key, []) if r.get("verdict") == "codex_pcps"), None)
        if len(eng) > 1:
            dups.append((key, [r["_lane"] for r in eng]))
            if len({r["verdict"] for r in eng}) > 1:
                conflicts.append((key, "lanes disagree", "; ".join(f"{r['_lane']}={r['verdict']}" for r in eng)))
        cstat = pcps.get(key, "-")
        if cstat == "codex_only":
            pick = cx[0] if cx else (eng[0] if eng else None)   # lane verdict stays provisional until Codex returns
            if cx and cx[0]["verdict"] == "not_pcps":
                rest = [c for c in cx if c["verdict"] != "not_pcps"]
                pick = eng[0] if eng else (rest[0] if rest else None)
                cstat = "codex_only:not pcps (engineering verdict)"
                if pick is None and cx[0].get("ac_notes"):
                    # no engineering row exists: Codex's own read (its AC notes) stands, listed as such
                    pick = dict(cx[0], verdict="fix_ac", ac_text=" | ".join(
                        f"AC-{i}: {t.strip()}" for i, t in enumerate(cx[0]["ac_notes"].split(" || "), 1)))
                    cstat = "codex_only:not pcps, no engineering row (Codex read used)"
        else:
            pick = eng[0] if eng else (cx[0] if cx else None)
        if eng and cx and cx[0]["verdict"] != "not_pcps" and not (vclass(cx[0]["verdict"]) & vclass(eng[0]["verdict"])):
            conflicts.append((key, "codex vs lane" + (" (codex wins: own id)" if cstat == "codex_only" else ""),
                              f"{cx[0]['_lane']}={cx[0]['verdict']}; {eng[0]['_lane']}={eng[0]['verdict']}"))
        if cstat in ("codex_only", "joint"):
            cstat += ":returned" if cx else ":pending"
        rec = dict.fromkeys(OUT_COLS, "")
        rec.update({"item_id": key[1], "item_set": key[0], "source_file:line": info["src"], "codex_status": cstat})
        rec["cap_key"] = info.get("key", "")
        rec["_promise"] = info.get("promise", "")
        src = pick or placeholder
        if src:
            for c in OUT_COLS[3:]:
                if src.get(c):
                    rec[c] = src[c]
            rec["reviewer_lane"] = src["_lane"]
            rec["feature_level"] = src.get("_feature_level", "")
            if not pick:
                rec["verdict"] = ""
        rec["target"] = rec["target"] or info["target"]
        # Second checks. research-check rows are corrected AC rows (ac_no): change:<v> on a row changes that AC;
        # the whole item's verdict changes only when every check row of the item carries the same change:<v>.
        # verify lanes (full-review-b-verify): code-verified rows replace the lane row for the item
        for c in [c for c in checks.get(key, []) if "verify" in c["_lane"]]:
            nv = c.get("new_verdict", "")
            if nv and nv != "-":
                if rec["verdict"] and nv != rec["verdict"]:
                    rec["reason"] = f"{rec['reason']} | was {rec['verdict']} ({rec['reviewer_lane']})".strip(" |")
                rec["verdict"] = nv
            for col in OUT_COLS[5:]:
                if col not in ("verdict", "target") and c.get(col) and c[col] != "-":
                    rec[col] = c[col]
            rec["reviewer_lane"] = f"{c['_lane']}; {rec['reviewer_lane']}".strip("; ")
        crow = [c for c in checks.get(key, []) if "verify" not in c["_lane"]]
        if key in PCPS_R6:      # Codex 11.7.177: codex-pcps-r6 replaces research-check-R6 for these CAPs
            crow = [c for c in crow if not c["_lane"].startswith("research-check-R6")]
        changes = [c.get("new_verdict", "") for c in crow]
        if crow and all(x.startswith("change:") for x in changes) and len(set(changes)) == 1:
            rec["verdict"] = changes[0][len("change:"):]
        elif any(x == "change:split" for x in changes):
            rec["verdict"] = "split"
        elif any(x == "change:fix_ac" for x in changes) and rec["verdict"] == "keep":
            rec["verdict"] = "fix_ac"
        kept, dropped, parts = [], [], []
        for c in crow:
            nv = c.get("new_verdict", "")
            if c.get("verdict") and not nv and rec["verdict"] and c["verdict"] != rec["verdict"]:
                conflicts.append((key, "verify disagrees", f"{c['_lane']}={c['verdict']}; lane={rec['verdict']}"))
            if nv.startswith("change:"):
                rec["reviewer_lane"] = f"{rec['reviewer_lane']}; {c['_lane']}".strip("; ")
            if nv.split(":")[-1] in ("covered", "drop", "parked") or nv.startswith("change:merge_with") or \
                    c.get("ac_text", "").strip().lower().rstrip(".") in ("drop", "-"):
                dropped.append(f"AC-{c.get('ac_no', '?')} {nv[len('change:'):]}: {c.get('reason', '')}")
            elif c.get("ac_text"):
                m = re.search(r"[Ss]plit part (\d+)", c.get("reason", ""))
                part = m.group(1) if m else c.get("artifact", "")
                full = c["ac_text"].rstrip(".") + "." + (f" Test {c['test']}" if c.get("test") else "") + \
                    (f" [fail: {c['planted_failure']}]" if c.get("planted_failure") else "")
                kept.append(f"AC-{c.get('ac_no', '?')}: {full}")
                parts.append(f"{part}\x1f{c.get('artifact', '')}\x1fAC-{c.get('ac_no', '?')}: {full}")
            if c.get("needs_research_ruling", "").lower().startswith("y"):
                rec["needs_research_ruling"] = c["needs_research_ruling"]
        if crow:
            rec["ac_text"] = " | ".join(kept)
            rec["ac_parts"] = parts
            rec["ac_dropped"] = "; ".join(dropped)
            if dropped:
                rec["reason"] = f"{rec['reason']} | research check: {'; '.join(dropped)}".strip(" |")
        # Stricter verdict wins every conflict (lead 2026-12-12; replaces "Claude stands on joint rows" and "Codex
        # wins on its own ids"): not_delivered/not_covered > partial > delivered/covered > already_met/holdout_sealed.
        # Both partial: union of the residuals. The losing verdict and its source go into lead_note.
        if key[0] == "research_a" and rec["verdict"] == "wrong_target":
            rec["verdict"] = "wrong_target:new"
        rivals = [(r_, "codex" if r_["_codex"] else "lane") for r_ in real if r_ is not pick
                  and r_.get("verdict") != "not_pcps"]
        rivals += [(c, "secondread") for c in crow if c.get("verdict") and not c.get("new_verdict")]
        for r_, kind in rivals:
            mine, theirs = strict_rank(rec["verdict"]), strict_rank(r_["verdict"])
            if mine is None or theirs is None:
                continue
            if theirs > mine:
                lost = f"{rec['verdict']} ({rec['reviewer_lane']})"
                rec["verdict"] = r_["verdict"]
                for col in ("residual", "evidence", "test_ref", "would_fail_on_plant", "observable", "oracle"):
                    if r_.get(col):
                        rec[col] = r_[col]
                rec["lead_note"] = f"{rec.get('lead_note', '')} | stricter verdict from {r_['_lane']}; lost: {lost}".strip(" |")
                gap_ev = [r_.get(c_, "").strip("- ") for c_ in ("residual", "observable")]
                code_ev = [r_.get(c_, "").strip("- ") for c_ in ("evidence", "test_ref")]
                rec["strict_from"] = r_["_lane"]
                rec["strict_gap_evidence"] = "y" if any(gap_ev) and any(code_ev) else "n"
                STRICT[kind] += 1
            elif theirs == mine == 2 and r_.get("residual", "").strip("- ") and \
                    r_["residual"].strip() not in rec.get("residual", ""):
                rec["residual"] = f"{rec.get('residual', '').strip('- ')}; {r_['residual'].strip()}".strip("; ")
                rec["lead_note"] = f"{rec.get('lead_note', '')} | residual union with {r_['_lane']}".strip(" |")
                STRICT[kind + " residual union"] += 1
            elif theirs < mine:
                rec["lead_note"] = f"{rec.get('lead_note', '')} | lost to stricter: {r_['verdict']} ({r_['_lane']})".strip(" |")
        for ru in rulings.get(key, []):
            pr, no = ru.get("proposed_ruling", ""), ru.get("ac_no", "")
            rec["reviewer_lane"] = f"{rec['reviewer_lane']}; {ru['_lane']}".strip("; ")
            if pr == "rewrite_ac":
                text = f"AC-{no}: {ru['ruling_text']}"
                cur = re.split(r" \| (?=AC-\d+:)", rec["ac_text"]) if crow and rec["ac_text"] else list(info.get("ac", []))
                cur = [text if c.startswith(f"AC-{no}:") else c for c in cur]
                if text not in cur:
                    cur.append(text)
                rec["ac_text"] = " | ".join(cur)
                rec["ac_parts"] = [p if p.split(chr(31))[2].split(":")[0] != f"AC-{no}" else
                                   chr(31).join(p.split(chr(31))[:2] + [text]) for p in rec.get("ac_parts", [])]
                if rec["verdict"] in ("", "keep", "codex_pcps"):
                    rec["verdict"] = "fix_ac"
                rec["reason"] = f"{rec['reason']} | research ruling AC-{no}: rewrite_ac".strip(" |")
                rec["needs_research_ruling"] = f"ruled ({ru['_lane']})"
            elif pr in ("keep_as_written", "research_only"):
                cur = re.split(r" \| (?=AC-\d+:)", rec["ac_text"]) if crow and rec["ac_text"] else list(info.get("ac", []))
                orig = next((x_ for x_ in info.get("ac", []) if x_.startswith(f"AC-{no}:")), "")
                if pr == "keep_as_written":
                    if orig and orig not in cur:
                        cur = [orig if c.startswith(f"AC-{no}:") else c for c in cur]
                        if orig not in cur:
                            cur.append(orig)
                    rec["reason"] = f"{rec['reason']} | research ruling AC-{no}: keep_as_written".strip(" |")
                else:
                    cur = [c for c in cur if not c.startswith(f"AC-{no}:")] if no else []
                    rec["research_only"] = f"{rec.get('research_only', '')} AC-{no or 'all'}: {ru['ruling_text'][:160]}".strip()
                    rec["reason"] = f"{rec['reason']} | research ruling AC-{no or 'all'}: research_only".strip(" |")
                    if not cur:
                        rec["research_only_all"] = "y"
                rec["ac_text"] = " | ".join(cur)
                rec["ac_parts"] = [p for p in rec.get("ac_parts", []) if
                                   pr == "keep_as_written" or p.split(chr(31))[2].split(":")[0] != f"AC-{no}"]
                if rec["verdict"] in ("", "keep", "codex_pcps") and pr == "research_only":
                    rec["verdict"] = "fix_ac"
                rec["needs_research_ruling"] = f"ruled ({ru['_lane']})"
            elif pr == "owner_decision":
                rec["owner_conflict"] = f"owner decision: {ru['ruling_text']}"
                rec["needs_research_ruling"] = f"ruled: owner decision ({ru['_lane']})"
            else:
                rec["reason"] = f"{rec['reason']} | research ruling AC-{no}: {pr}: {ru['ruling_text']}".strip(" |")
        if key in PCPS_R6:      # Codex's residual is the CAP's acceptance (Codex > research rulings > research-check)
            c6 = PCPS_R6[key]
            rec["verdict"] = "fix_ac"
            rec["ac_text"] = " | ".join(
                f"AC-{i}: {c['residual'].rstrip('.')}. Fixture: {c['fixture']} Oracle: {c['oracle']} "
                f"Test {c['test_ref']} [fail: {c['proposed_plant']}]" for i, c in enumerate(c6, 1))
            rec["ac_parts"] = []
            for col in ("residual", "test_ref", "evidence_type", "would_fail_on_plant", "oracle"):
                rec[col] = c6[0].get(col, "") or rec.get(col, "")
            rec["reviewer_lane"] = f"{c6[0]['_lane']}; {rec['reviewer_lane']}".strip("; ")
            rec["codex_status"] = "codex_only:returned (codex-pcps-r6, Codex 11.7.177)"
        fid = key[1].split("/")[0]
        if key[0] in ("cap", "r8") and fid in amap:
            rec["allocated"], rec["mg_id"] = "y", amap[fid]
        if key[0] == "cap":
            rec["ac_drafted"] = " | ".join(info.get("ac", []))
        for c in FLAGS:
            rec[c] = "y" if rec[c].lower().startswith("y") else "n"
        out.append(rec)

    byk = {(r["item_set"], r["item_id"]): r for r in out}
    # lead notes (lead-notes.tsv beside this script): field corrections, rebind candidates, owner conflicts
    rebind, owner_conflict, coded_pending, stale, named_lists = [], [], set(), [], OrderedDict()
    notes_path = a.lead_notes or os.path.join(os.path.dirname(os.path.abspath(__file__)), "lead-notes.tsv")
    for n, ln in (read_tsv(notes_path) if os.path.exists(notes_path) else []):
        if ln["action"] == "coded_pending":     # ids coded but pending: never allocate a duplicate of them
            m = re.fullmatch(r"MG-(\d+)\.\.MG-(\d+)", ln["item_id"])
            coded_pending.update([f"MG-{i}" for i in range(int(m.group(1)), int(m.group(2)) + 1)] if m else [ln["item_id"]])
            continue
        if ln["action"] == "stale_spec":        # a list entry, not keyed to an item
            stale.append((ln["item_id"], ln["value"], ln["note"]))
            continue
        if ln["item_id"].startswith("ordinal:"):   # ordinal:<handoff set>:N or N..M in codex-handoff-2.tsv
            _, hs, rng = ln["item_id"].split(":", 2)
            lo, _, hi = rng.partition("..")
            want = {v_ for (hs_, o_), v_ in ho_units.items()
                    if (hs == "*" or hs_ == hs) and int(lo) <= int(o_) <= int(hi or lo)}
            hits = [r for r in out if (r["item_set"], r["item_id"]) in want]
        elif ln["item_id"].startswith("target:"):   # every item whose target is this group, optionally one verdict
            hits = [r for r in out if r["target"].startswith(ln["item_id"][7:])
                    and (not ln.get("value") or ln["action"] != "provisional" or r["verdict"] == ln["value"])]
        else:
            hits = [r for r in out if r["item_id"] == ln["item_id"] or r["item_id"].startswith(ln["item_id"] + "/")]
        if not hits:
            orphans.append(("lead-notes.tsv", n, ln["item_id"]))
        for r in hits:
            r["lead_note"] = f"{r['lead_note']}; {ln['action']} {ln['value']}: {ln['note']}".strip("; ")
            if ln["action"] == "set":
                for kv in ln["value"].split(";"):
                    f_, v_ = kv.split("=", 1)
                    r[f_.strip()] = v_.strip()
            elif ln["action"] == "rebind_candidate":
                rebind.append((r, ln["value"], ln["note"]))
            elif ln["action"] == "list":
                named_lists.setdefault(ln["value"], []).append((r, ln["note"]))
                if ln["value"] == "provenance":     # Codex 11.7.177: historical provenance creates no product id
                    r["note_only"] = f"provenance list: {ln['note']}"
            elif ln["action"] == "companion_only":
                r["companion_only"] = ln["note"]
                named_lists.setdefault("companion evidence only (certifies nothing)", []).append((r, ln["note"]))
            elif ln["action"] == "extra_residual":
                r["extra_residual"] = ln["value"]
            elif ln["action"] == "route_codex":
                if not r["codex_status"].startswith("codex_only"):
                    r["codex_status"] = "codex_only:pending (routed: " + ln["note"] + ")"
            elif ln["action"] == "provisional":
                r["provisional"] = ln["note"]
            elif ln["action"] == "conflict":
                conflicts.append(((r["item_set"], r["item_id"]), "lead note", f"{ln['value']}: {ln['note']}"))
            elif ln["action"] == "separate_list":
                r["separate_list"] = ln["value"]
            elif ln["action"] == "owner_conflict":
                r["owner_conflict"] = ln["value"]
                owner_conflict.append((r, ln["value"], ln["note"]))
    for n, e in errata_rows:
        for r in out:
            if r["item_id"] == f"{e['draft_id']}/ac{e['ac_no']}":
                r["lead_note"] = f"{r['lead_note']}; codex erratum {e['field']}: {e['superseding_finding']} ({e['pinned_evidence']})".strip("; ")
    for r in out:
        if r.get("owner_conflict") and not any(r is o[0] for o in owner_conflict):
            owner_conflict.append((r, r["owner_conflict"], "research ruling"))
    unresolved = []
    for n, adj in read_tsv(os.path.join(d, "codex-adjustments.tsv")):
        item, act, det, src = adj["item"], adj["action"], adj["detail"], adj["source"]
        keys = [pcps_by_id[item]] if item in pcps_by_id else [k for k in byk if k[1] == item]
        keys = [k for k in keys if k in byk]
        if not keys:
            unresolved.append((n, item, act, det))
            continue
        for k in keys:
            r = byk[k]
            r["codex_status"] = f"{r['codex_status']}; adj {src} {act}".lstrip("-; ")
            if act == "return_to_eng":
                r["codex_status"] = r["codex_status"].replace("codex_only", "eng_owned")
                if r["reviewer_lane"].startswith("codex") and not r["reviewer_lane"].startswith("codex-handoff-3"):
                    r["verdict"] = ""
            elif act == "drop_route":
                r["reason"] = f"{r['reason']} | codex {src} drop_route: {det}".strip(" |")
                if "MG-1096" in r["target"]:
                    r["verdict"] = "drop_route"
            else:
                r["verdict"], r["reason"] = act, f"codex {src}: {det}"
                if act == "partial":
                    r["residual"] = det

    lost = ac_coverage(U, checks, rulings, out)
    missing = [r for r in out if not r["verdict"] and not r["codex_status"].startswith("codex_only:pending")]
    awaiting = [r for r in out if r["codex_status"].startswith("codex_only:pending")]
    ruling = [r for r in out if r["needs_research_ruling"].lower().startswith("y")]
    unproven = [r for r in out if r["verdict"].split(":")[0] in ("covered", "delivered", "already_met")
                and r["would_fail_on_plant"].lower() not in ("yes", "y")]
    return out, dict(missing=missing, awaiting=awaiting, dups=dups, conflicts=conflicts, orphans=orphans,
                     unresolved=unresolved, ruling=ruling, counts=counts,
                     rebind=rebind, owner_conflict=owner_conflict, unproven=unproven,
                     lost=lost, not_passed=not_passed_targets, coded_pending=coded_pending, stale=stale, lists=named_lists, separate=[r for r in out if r.get("separate_list")])


STRICT = defaultdict(int)
STRICT_HELD = defaultdict(int)
H3_LOST = defaultdict(list)
RESEARCH_ONLY = []
RECORDED = set()
PCPS_R6 = {}
H3_LOG = []
NOTES_BATCH = []


def h3_restore(rows_corr, amend):
    """codex-handoff-3-review lost_ac rows (Codex traced every lost drafted AC). Per AC part (" || "):
    already met or a named non-product destination -> accounted and listed; a corrected or named receiving row ->
    the receiving acceptance must be in that row, else it is appended; a donor failure criterion or explicit residual
    (CAP-0124 AC2 -> CAP-0120 AC3, CAP-0448 AC3 -> CAP-0357 AC1) is appended to the receiving row as its own AC."""
    norm_ = lambda t: re.sub(r"[^a-z0-9]+", " ", t.lower()).strip()
    done = defaultdict(int)
    split_ = lambda t: [re.sub(r"^AC\d+\s+", "", x_.strip()) for x_ in (t or "").split(" || ")]
    for cap, rows in H3_LOST.items():
        for r in rows:
            disp, dest, recv = split_(r.get("disposition")), split_(r.get("destination")), split_(r.get("receiving_acceptance"))
            orig, keep = split_(r.get("original_acceptance")), split_(r.get("preservation_note"))
            acs = [x_.strip() for x_ in (r.get("draft_ac") or "").split("||")]
            for i, d_ in enumerate(disp):
                ac = acs[i] if i < len(acs) else "?"
                pick = lambda lst: lst[i] if i < len(lst) else (lst[-1] if lst else "")
                where = pick(dest)
                if re.search(r"already met|non-product", d_):
                    H3_LOG.append([cap, ac, d_, where, "accounted, no product row"])
                    done["accounted (already met or non-product)"] += 1
                    continue
                m = re.search(r"(CAP-\d+|R8-\d+)(?:\s+corrected)?(?:\s+AC-?(\d+))?", where)
                if not m:
                    H3_LOG.append([cap, ac, d_, where, "UNPLACED"])
                    done["unplaced"] += 1
                    continue
                cands = [x_ for x_ in rows_corr if x_[0] == m.group(1) or x_[0].startswith(m.group(1) + "-p")]
                if not cands:
                    H3_LOG.append([cap, ac, d_, where, "UNPLACED (row not in rows-corrected)"])
                    done["unplaced"] += 1
                    continue
                rt = pick(recv)
                row = next((x_ for x_ in cands if norm_(rt)[:60] and norm_(rt)[:60] in norm_(x_[5])), None)
                donor = re.search(r"donor|explicit residual", d_)
                if row and not donor:
                    H3_LOG.append([cap, ac, d_, row[0], "receiving acceptance already in the row"])
                    done["already in the receiving row"] += 1
                    continue
                row = row or cands[0]
                text = (f"{pick(orig)} (restored from {cap} AC{ac}, Codex handoff-3): {pick(keep)}" if donor
                        else f"{rt} (restored from {cap} AC{ac}, Codex handoff-3)")
                n_ = len(re.findall(r"(?:^| \| )AC-\d+:", row[5])) + 1
                row[5] = f"{row[5]} | AC-{n_}: {text}"
                row[6] = f"{row[6]} Restored {cap} AC{ac} ({r['_lane']})."
                H3_LOG.append([cap, ac, d_, row[0], f"appended as AC-{n_}"])
                done["donor criterion appended" if donor else "appended to the receiving row"] += 1
    return done

def strict_rank(v):
    b = (v or "").split(":")[0]
    if b in ("not_delivered", "not_covered", "new_r8_needed", "can_allocate", "unbundle") or v == "wrong_target:new":
        return 3
    if b == "partial":
        return 2
    if b in ("delivered", "covered", "fits", "bundle_ok"):
        return 1
    if b in ("already_met", "holdout_sealed"):
        return 0
    return None


def vclass(v):
    """Verdict classes, so Codex's words (retain, amend, narrow, merge with ...) compare with the lanes' verdicts."""
    out = set()
    for part in re.split(r"\|\||;", v or ""):
        w = part.strip().lower()
        if not w:
            continue
        if re.match(r"(retain|supported|existing|keep|fits|bundle_ok|covered|delivered|already_met|verify existing)", w):
            out.add("retain")
        elif re.match(r"(amend|narrow|partial|limited|combine|fix_ac|amend_ac|wrong_target:mg|rewrite_ac)", w):
            out.add("amend")
        elif re.match(r"(split|unbundle)", w):
            out.add("split")
        elif re.match(r"merge", w):
            out.add("merge")
        elif re.match(r"(not pcps)", w):
            out.add("not_pcps")
        elif re.match(r"(not_covered|new_r8_needed|can_allocate|wrong_target:new|not_delivered)", w):
            out.add("new")
        else:
            out.add(w.split()[0])
    return out


def codex_cap_verdict(raw):
    c = vclass(raw)
    if c == {"not_pcps"}:
        return "not_pcps"                               # Codex hands the row back: the engineering verdict stands
    if "split" in c:
        return "split"
    if c == {"merge"}:
        m = re.search(r"merge (?:with )?(\d{4})", raw)
        return f"merge_with:CAP-{m.group(1)}" if m else "merge_with:?"
    if c & {"amend", "merge"}:
        return "fix_ac"
    if c == {"retain"}:
        return "keep"
    return raw


def ac_coverage(U, checks, rulings, out):
    """Every drafted AC of every CAP must reach rows-corrected or name where it went. A check row accounts for the
    drafted ACs its reason names ("Renumbered from AC6", "Was AC5", "Merged AC4 and AC5", "AC1 and AC2 merged",
    "Draft AC3", "AC4+5"), otherwise for its own ac_no. A merge_with CAP accounts for all its ACs.
    Returns (cap, lost AC numbers, drafted count, check rows, hint)."""
    verdict = {r["item_id"]: r["verdict"] for r in out if r["item_set"] == "cap"}
    lost = []
    for (s_, cap), info in U.items():
        if s_ != "cap" or verdict.get(cap, "").startswith("merge_with"):
            continue
        crow = [c for c in checks.get((s_, cap), []) if "verify" not in c["_lane"]]
        if (s_, cap) in PCPS_R6:      # Codex 11.7.177: Codex residual replaces the drafted ACs; none are lost
            continue
        if not crow:
            continue          # rows-corrected keeps the drafted ACs (fix_ac without text is listed as needs_ac_text)
        drafted = {int(m.group(1)) for m in (re.match(r"AC-(\d+)", a_) for a_ in info.get("ac", [])) if m}
        seen, hints = set(), []
        for c in crow + rulings.get((s_, cap), []):
            why = c.get("reason", "")
            refs = set()
            own = re.sub(r"(?:CAP|R8|MG)-\d+\s+AC-?\d+", " ", why)          # ACs of other drafts are not this CAP's
            if re.search(r"draft|was AC|renumber|merg|drop|already met|same ask|dup|moved|split part", own, re.I):
                for m in re.finditer(r"AC-?(\d+)((?:\s*(?:,|and|\+|/|-)\s*(?:AC-?)?\d+)*)", own):
                    refs.add(int(m.group(1)))
                    refs |= {int(x_) for x_ in re.findall(r"\d+", m.group(2))}
            if refs:
                seen |= refs
            elif c.get("ac_no", "").isdigit():
                seen.add(int(c["ac_no"]))
            if re.search(r"moved|merged into|merged away|dropped", why, re.I):
                hints.append(f"{c['_lane']}: {why[:160]}")
        for h in H3_LOST.get(cap, []):
            seen |= set(h["_acs"]) or drafted
        gone = sorted(drafted - seen)
        if gone:
            lost.append((cap, gone, len(drafted), len(crow), " | ".join(hints)[:400]))
    return lost


def write_tsv(path, rows):
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\t".join(OUT_COLS) + "\n")
        for r in rows:
            fh.write("\t".join(str(r.get(c, "")).replace("\t", " ").replace("\n", " ") for c in OUT_COLS) + "\n")


def report(out, x):
    per = defaultdict(lambda: [0, 0])
    vc = defaultdict(int)
    for r in out:
        per[r["item_set"]][0] += 1
        per[r["item_set"]][1] += bool(r["verdict"])
        vc[(r["item_set"], r["verdict"].split(":")[0] or "(none)")] += 1
    summary = (f"rows {len(out)}; with verdict {sum(bool(r['verdict']) for r in out)}; missing {len(x['missing'])}; "
               f"awaiting codex {len(x['awaiting'])}; duplicates {len(x['dups'])}; conflicts {len(x['conflicts'])}; "
               f"orphan lane rows {len(x['orphans'])}; unresolved adjustments {len(x['unresolved'])}; "
               f"needs research ruling {len(x['ruling'])}; owner conflicts {len(x['owner_conflict'])}; "
               f"rebind candidates {len(x['rebind'])}; covered without plant proof {len(x['unproven'])}; "
               f"ACs lost in merges {sum(len(g) for _, g, _, _, _ in x['lost'])}")
    rep = ["# full-review fold report", "", summary, "", "## Lane files read"]
    rep += [f"- {k}: {v} rows" for k, v in x["counts"].items()]
    rep += ["", "## Items per set (items, with verdict)"]
    rep += [f"- {s}: {v[0]}, {v[1]}" for s, v in sorted(per.items())]
    rep += ["", "## Verdict counts"] + [f"- {s} {v}: {n}" for (s, v), n in sorted(vc.items())]
    rep += ["", "## Codex adjustments with no item (apply by hand)"]
    rep += [f"- codex-adjustments.tsv:{n} {i}: {act}: {det}" for n, i, act, det in x["unresolved"]]
    rep += ["", "## Owner-conflict list (lead notes; no ledger change until the owner rules)"]
    rep += [f"- {r['item_set']} {r['item_id']} ({r['verdict']}): {v}: {nt}" for r, v, nt in x["owner_conflict"]]
    rep += ["", "## Separate list: R8 ids whose target is not passed (Codex frozen_ledger_state pending or absent)"]
    rep += [f"- {i} -> {t} ({st}), codex verdict {v}" for i, t, st, v in x["not_passed"]]
    rep += [f"- {r['item_id']}: {r['separate_list']}" for r in x["separate"]]
    rep += ["", f"## ACs lost in merges ({sum(len(g) for _, g, _, _, _ in x['lost'])} ACs in {len(x['lost'])} CAPs): "
                "drafted AC with no rows-corrected row and no named destination"]
    rep += [f"- {cap}: drafted AC {', '.join(map(str, g))} of {n} ({m} check rows){'; ' + h if h else ''}"
            for cap, g, n, m, h in x["lost"]]
    rep += ["", "## Stale specs (spec and test disagree; list for a new id)"]
    rep += [f"- {i}: {v}: {nt}" for i, v, nt in x["stale"]]
    for name, items in x["lists"].items():
        rep += ["", f"## List: {name} ({len(items)})"]
        rep += [f"- {r['item_set']} {r['item_id']} ({r['verdict'] or '-'}, {r['target']}): {nt}" for r, nt in items]
    rep += ["", "## Rebind candidates (listed for the lead, not applied)"]
    rep += [f"- {r['item_set']} {r['item_id']} ({r['verdict']}, now {r['target']}) -> {v}: {nt}" for r, v, nt in x["rebind"]]
    rep += ["", f"## Covered or delivered without would_fail_on_plant=yes ({len(x['unproven'])}; not a pass)"]
    rep += [f"- {r['item_set']} {r['item_id']} ({r['reviewer_lane']}): would_fail_on_plant={r['would_fail_on_plant'] or '-'}"
            for r in x["unproven"]]
    rep += ["", "## Conflicts"] + [f"- {k[0]} {k[1]}: {why}: {dd}" for k, why, dd in x["conflicts"]]
    rep += ["", "## Duplicates"] + [f"- {k[0]} {k[1]}: {', '.join(l)}" for k, l in x["dups"]]
    rep += ["", "## Orphan lane rows (id not found in the lane's item sets)"]
    rep += [f"- {f}:{n} {i}" for f, n, i in x["orphans"]]
    rep += ["", "## Missing (no verdict), by set"]
    ms = defaultdict(list)
    for r in x["missing"]:
        ms[r["item_set"]].append(r["item_id"])
    for s, ids in sorted(ms.items()):
        rep.append(f"- {s} ({len(ids)}): " + ", ".join(ids[:30]) + (" ..." if len(ids) > 30 else ""))
    rep += ["", "## Awaiting Codex (codex-only pcps items with no returned row)",
            ", ".join(f"{r['item_set']}:{r['item_id']}" for r in x["awaiting"])]
    return summary, "\n".join(rep) + "\n"


# ------------------------------------------------------------------------------------------ mg_ledger commands
def q(s):
    s = re.sub(r"\s+", " ", str(s)).strip().rstrip(".").replace(" \u2014 ", " - ")
    return "'" + s.replace("'", "'\\''") + "'"


def slug(s):
    return re.sub(r"-+", "-", re.sub(r"[^a-z0-9]+", "-", s.lower())).strip("-")[:60] or "review-item"


def commands(out, a, unresolved, coded_pending=frozenset()):
    states = {}
    RECORDED.clear()
    if a.ledger and os.path.exists(a.ledger):
        for f in json.load(open(a.ledger, encoding="utf-8"))["features"]:
            states[f["id"]] = f["state"]
            if f["state"] == "pass" or f.get("checks") or f.get("evidence"):
                RECORDED.add(f["id"])      # recorded on a gate: amend-acceptance refuses it (lead fix 11:15)

    def fill(r, text):
        """Lead fix 11:10/11:15: an empty acceptance takes the reviewed residual, or the promise text when the
        residual is only "whole promise", worded to need a test that fails when planted out."""
        t = (text or "").strip(" -")
        if t:
            return t
        t = (r.get("residual") or "").strip(" -")
        if t in ("", "whole promise"):
            t = "whole promise: " + (r.get("_promise") or "").strip() if r.get("_promise") else ""
        t = t or (r.get("observable") or r.get("reason") or "").strip(" -")
        return (t.replace("**", "") + " -- covered by a test assertion that fails when the behaviour is planted out.") if t else ""
    caps = {}
    if a.alloc_rows and os.path.exists(a.alloc_rows):
        for l in open(a.alloc_rows, encoding="utf-8"):
            p = l.rstrip("\n").split("\t")
            if len(p) >= 7:
                caps[p[0]] = p
    mgid = {r["item_id"]: r["mg_id"] for r in out if r["item_set"] == "cap" and r["mg_id"]}
    STATES.clear()
    STATES.update(states)
    E = f"{a.ledger_exe} --root {a.root}"
    L, tally = [], defaultdict(int)

    def emit(kind, line):
        tally[kind] += 1
        L.append(line)

    pending_notes = OrderedDict()    # one set call per MG at the end: each call rewrites the whole ledger

    def note(mg, text):
        if not states.get(mg):
            emit("manual", f"# MANUAL {mg} not in the ledger; note wanted: {text}")
        else:
            pending_notes.setdefault(mg, []).append(text)
            L.append(f"#   note -> {mg} (batched below)")

    def alloc(r, accept, why, deps=""):
        accept = fill(r, accept)
        tg = re.search(r"MG-\d+", r["target"] or "")
        if r.get("note_only"):
            STRICT_HELD["provenance (note only)"] += 1
            if tg and states.get(tg.group(0)):
                note(tg.group(0), f"full review {r['item_set']} {r['item_id']}: {r['note_only']}; {accept}"[:900])
            else:
                emit("manual", f"# NOTE-ONLY {r['item_id']}: {r['note_only']}; no product id")
            return
        if r.get("strict_from") and r.get("strict_gap_evidence") != "y":
            # Codex 11.7.177: the stricter verdict wins the ask, but a NEW id needs separate evidence of a product gap
            STRICT_HELD["stricter verdict without gap evidence"] += 1
            msg = f"stricter verdict from {r['strict_from']} without separate product-gap evidence; no new id: {accept}"
            if tg and states.get(tg.group(0)):
                note(tg.group(0), f"full review {r['item_set']} {r['item_id']}: {msg}"[:900])
            else:
                emit("manual", f"# STRICT-NO-GAP {r['item_id']}: {msg}"[:900])
            return
        hit = sorted(set(re.findall(r"MG-\d+", " ".join([r["target"], r["reason"], r["evidence"], r["test_ref"], deps])))
                     & coded_pending)
        if hit:
            emit("manual", f"# CODED-PENDING {r['item_id']}: {', '.join(hit)} coded but pending; check before allocating a duplicate")
            return
        tgt = r["target"] if re.fullmatch(r"MG-\d+", r["target"] or "") and r["target"] in states else ""
        deps = deps or tgt or "none"
        title = (r["observable"] or r["residual"] or r["reason"] or r["item_id"])[:70]
        name = f"Review {r['item_set']} {r['item_id']}: {title}".replace(" \u2014 ", " - ")[:110]
        note_text = f"full review {r['item_set']} {r['item_id']} ({r['reviewer_lane']}); backlog only, owner-start"
        scope = f"{why}; source {r['source_file:line']}; entry {r['entry_point'] or '-'}; start {r['start_state'] or '-'}"
        m_ = re.search(r"MG-\d+", deps if deps != "none" else r["target"] or "")
        BATCH_ALLOC.append(dict(row=[f"{r['item_set']}:{r['item_id']}", name, slug(r['item_set'] + '-' + r['item_id']),
                                     deps, scope, accept, note_text, "Backlog"],
                                set=r["item_set"], item=r["item_id"], tmg=m_.group(0) if m_ else "",
                                verdict=r["verdict"], accept=accept, title=title,
                                risk="pcps" if r.get("domain") == "pcps" or r["codex_status"] != "-" else "eng",
                                cap_key=r.get("cap_key", "")))
        emit("allocate", f"{E} allocate --apply --name {q(name)} --slug {slug(r['item_set'] + '-' + r['item_id'])} "
                         f"--deps {deps} --scope {q(scope)} --acceptance {q(accept)} "
                         f"--note {q(note_text)} --phase Backlog")

    cur = {}

    def gap(mg, what, text):
        # drop status phrases (the pending MG still owns its run); keep any real residual ask that remains
        status = (r"(target )?MG(-\d+)? (is )?pending[^;]*|feature pending|MG-\d+ ledger state pending|"
                  r"no run of record or result on main|run of record and its result file are not on main[^;]*|"
                  r"analysis tested on planted data only|only the analysis harness is tested on [^;]*")
        rest = "; ".join(p_.strip() for p_ in (text or "").split(";") if p_.strip() and not re.fullmatch(status, p_.strip()))
        if not rest:
            emit("manual", f"# PENDING-TARGET {cur['r']['item_id']}: {mg} pending owns the ask; no acceptance edit ({text})")
            return
        text = rest
        text = fill(cur["r"], text)
        if mg in RECORDED or mg not in states:   # rule 8 / gate-recorded / not in the ledger: the work gets a new id
            alloc(cur["r"], text, f"addition to passed {mg} (rule 8, never reopened)", mg)
        else:
            emit("gap", f"# GAP acceptance-edit {mg} ({states.get(mg, 'not in ledger')}): {what}: {text}")
            r_ = cur["r"]
            BATCH_AMEND.append([mg, "replace" if what.startswith(("replace", "reword")) else "add", text,
                                f"full review {r_['item_set']} {r_['item_id']} ({r_['reviewer_lane']}): {what}"])

    def ac_of(r):
        return r["ac_text"] or (f"{r['observable']}; oracle: {r['oracle']}" if r["observable"] else "")

    for r in out:
        v = r["verdict"]
        base = v.split(":")[0]
        arg = v.split(":", 1)[1] if ":" in v else ""
        iid, s, tgt, lane = r["item_id"], r["item_set"], r["target"], r["reviewer_lane"]
        cur["r"] = r
        tag = f"full review {s} {iid} ({lane})"
        L.append(f"## {s} {iid} verdict={v or '-'}")
        if r["verdict"] == "holdout_sealed":
            emit("manual", f"# HOLDOUT-SEALED {iid} ({tgt}): gate-verified structure only; unreviewable until the holdout release; nothing allocated")
            continue
        if r.get("companion_only"):
            emit("manual", f"# COMPANION {iid} ({v}, {tgt}): companion evidence only, certifies nothing; no note, no allocation")
            continue
        if r.get("extra_residual"):
            alloc(r, r["extra_residual"], f"separate residual kept by Codex handoff-2 ({tgt})")
        if r.get("provisional"):
            emit("manual", f"# PROVISIONAL {iid} ({v}, {tgt}): {r['provisional']}")
        elif r.get("separate_list"):
            emit("manual", f"# SEPARATE {iid} ({v}): {r['separate_list']}; route by hand, not a rule-8 allocation")
        elif r.get("owner_conflict") and not (s in ("cap", "r8") and (a.replay or (s == "r8" and not r["mg_id"]))):
            q_ = re.sub(r"^owner decision:\s*", "", r["owner_conflict"])[:200]
            alloc(r, ac_of(r) or r["residual"] or r["reason"], "blocker: owner decision " + q_)
        elif not v:
            emit("wait", f"# WAIT no verdict yet ({r['codex_status']})")
        elif s in ("cap", "r8") and (a.replay or (s == "r8" and not r["mg_id"])):
            emit("replay", f"# REPLAY {iid}: applied through rows-corrected.tsv at allocation (no ledger edit after)")
        elif s == "cap":
            mg = r["mg_id"]
            if not mg:
                emit("manual", f"# MANUAL {iid} not allocated yet: allocate from alloc-cap-r8/rows.tsv with the verdict applied")
            elif base == "keep":
                note(mg, f"{tag}: keep, acceptance as drafted"
                         + (f"; dropped: {r['ac_dropped']}" if r.get("ac_dropped") else ""))
                if r.get("ac_dropped"):
                    gap(mg, "remove dropped ACs", r["ac_dropped"])
            elif base == "fix_ac":
                if r["ac_text"]:
                    gap(mg, "replace acceptance", r["ac_text"])
                    note(mg, f"{tag}: fix_ac; corrected acceptance: {r['ac_text']}"
                             + (f"; dropped: {r['ac_dropped']}" if r.get("ac_dropped") else ""))
                else:
                    emit("manual", f"# MANUAL {mg} fix_ac needs the corrected AC text (research-check); notes: {r['ac_notes']}")
            elif base == "split":
                groups = OrderedDict()
                for p in r.get("ac_parts", []):
                    part, art, text = p.split("\x1f")
                    groups.setdefault(part, (art, []))[1].append(text)
                if len(groups) < 2:
                    emit("manual", f"# MANUAL {mg} split needs corrected AC rows naming two or more parts (research-check); notes: {r['ac_notes']}")
                else:
                    orig = caps.get(iid, [iid, iid, slug(iid), "none", "", "", ""])
                    first, *rest = list(groups.items())
                    for i, (part, (art, texts)) in enumerate(rest, 2):
                        emit("allocate", f"{E} allocate --apply --name {q(f'{orig[1]} (part {i}: {art})')} --slug {slug(orig[2])[:48]}-part-{i} "
                                         f"--deps none --scope {q(orig[4] + f'; split from {mg} ({iid}) by the full review; artifact {art}')} "
                                         f"--acceptance {q('; '.join(texts))} --note {q(tag + f': split part {i} of {mg}')} --phase Backlog")
                    gap(mg, "reword to part 1", "; ".join(first[1][1]))
                    note(mg, f"{tag}: split; this id keeps part 1 ({first[1][0]}); {len(rest)} other part(s) allocated as new ids"
                             + (f"; dropped: {r['ac_dropped']}" if r.get("ac_dropped") else ""))
            elif base == "merge_with":
                into = mgid.get(arg, arg)
                note(mg, f"merged into {into} ({arg}) by the {tag}; never deleted")
            else:
                note(mg, f"{tag}: {v}; {r['reason']}")
        elif s == "r8" and r["mg_id"]:          # the R8 draft is already allocated as a backlog id: keep the id
            mg = r["mg_id"]
            ac = iid.split("/")[-1].upper().replace("AC", "AC-")
            if base == "covered" and r["would_fail_on_plant"].lower() in ("yes", "y"):
                note(mg, f"{tag}: {ac} covered by {tgt} {r['test_ref'] or r['evidence']}"[:900])
            elif base == "covered":
                emit("manual", f"# MANUAL {iid} covered without would_fail_on_plant=yes: not a pass; {mg} keeps {ac}")
            elif base == "partial":
                gap(mg, f"narrow {ac} to the residual", r["residual"] or r["reason"])
                note(mg, f"{tag}: {ac} partial; residual: {r['residual'] or r['reason']}"[:900])
            else:
                note(mg, f"{tag}: {ac} {v}; acceptance stands"[:900])
        elif base in ("covered", "delivered", "already_met") and s != "cap" and \
                r["would_fail_on_plant"].lower() not in ("yes", "y"):
            emit("manual", f"# MANUAL {iid} {v} without would_fail_on_plant=yes ({r['would_fail_on_plant'] or '-'}): "
                           f"not a pass; reviewer adds the plant proof or it becomes partial")
        elif base in ("covered", "delivered", "already_met", "fits", "bundle_ok"):
            target = mgid.get(tgt, tgt)
            m = re.search(r"MG-\d+", target or "")
            ev = r["test_ref"] or r["evidence"]
            if m:
                note(m.group(0), f"{tag}: {v}; covered by {m.group(0)} {ev}"[:900])
            else:
                emit("manual", f"# MANUAL {iid} {v}: target {tgt} has no MG id yet; note it when the group is allocated")
        elif base == "partial":
            m = re.search(r"MG-\d+", tgt or "")
            resid = r["residual"] or r["reason"]
            if m and states.get(m.group(0)) == "pass":
                alloc(r, resid, f"residual of passed {m.group(0)} (rule 8, never reopened)", m.group(0))
                note(m.group(0), f"{tag}: partial; residual allocated as a new id: {resid}"[:900])
            elif m:
                gap(m.group(0), "narrow or add acceptance for the residual", resid)
                note(m.group(0), f"{tag}: partial; residual to cover: {resid}"[:900])
            else:
                alloc(r, resid, "partial residual")
        elif base in ("not_covered", "new_r8_needed", "unbundle", "can_allocate", "not_delivered") or \
                (base == "wrong_target" and arg == "new"):
            m = re.search(r"already allocated[^.]*?(MG-\d+)", r["reason"])
            if m:
                note(m.group(1), f"{tag}: {v}; already allocated here")
            elif base == "can_allocate" and re.match(r"(PG|DRAFT)", tgt or ""):
                emit("manual", f"# MANUAL {iid}: AC row of {tgt}; it lands when {tgt} is allocated (check its plan entry)")
            else:
                alloc(r, ac_of(r) or r["reason"], f"{v} after the full review")
        elif base == "wrong_target":
            gap(arg, "add acceptance", ac_of(r) or r["reason"])
            note(arg, f"{tag}: moved here from {tgt}; {r['reason']}"[:900])
        elif base == "amend_ac":
            m = re.search(r"MG-\d+", tgt or "")
            text = re.sub(r"^add AC to MG-\d+:\s*", "", r["reason"])
            if m:
                gap(m.group(0), "add acceptance", text)
                note(m.group(0), f"{tag}: amend_ac; added AC: {text}"[:900])
            else:
                emit("manual", f"# MANUAL {iid} amend_ac without an MG target ({tgt})")
        elif base == "dup-eng":
            twin = next((x for x in out if x["item_set"] in ("a", "covered") and x["item_id"] == iid), None)
            emit("manual", f"# DEDUPE {iid}: research duplicate of the engineering row "
                           f"{(twin['item_set'] + ':' + twin['item_id'] + ' (' + twin['verdict'] + ')') if twin else '(engineering row not found)'}; nothing allocated")
        elif base == "drop_route":
            note("MG-1096", f"{tag}: route dropped (codex 11.7.150): {r['reason']}"[:900])
        elif base == "needs_owner":
            alloc(r, ac_of(r) or r["residual"] or r["reason"], f"blocker: owner decision {r['reason'][:200]}")
        else:
            emit("manual", f"# MANUAL {iid} unmapped verdict {v}")
    L.append("## batched notes: one set call per MG (state unchanged)")
    NOTES_BATCH.clear()
    for mg, texts in pending_notes.items():
        NOTES_BATCH.append([mg, "full review 2026-12-12: " + " || ".join(texts)])
        emit("note", f"{E} set {mg} {states[mg]} --note {q('full review 2026-12-12: ' + ' || '.join(texts))}")
    for n, item, act, det in unresolved:
        emit("manual", f"# MANUAL codex-adjustments.tsv:{n} {item} {act}: {det}")
    L += [f"{E} validate", f"{E} evidence", f"{E} owner-review --write"]
    head = ["# Dry-run mg_ledger command list generated by fold.py. NOT for execution as is: regenerate after the",
            "# lanes finish. '# GAP' lines are acceptance edits mg_ledger cannot make (see ledger-mapping.md).",
            "# counts: " + ", ".join(f"{k} {n}" for k, n in sorted(tally.items())), ""]
    open(a.commands, "w", encoding="utf-8", newline="\n").write("\n".join(head + L) + "\n")
    return tally


def corrected_rows(path_in, path_out, out):
    """Rewrite the allocation rows (alloc-cap-r8/rows.tsv format: key name slug deps scope acceptance note) with the
    verdicts applied, so a fresh allocation on current main needs no acceptance edits afterwards."""
    cap = {r["item_id"]: r for r in out if r["item_set"] == "cap"}
    r8 = defaultdict(dict)
    for r in out:
        if r["item_set"] == "r8":
            f, ac = r["item_id"].split("/")
            r8[f][ac.replace("ac", "")] = r
    res, tally = [], defaultdict(int)
    for line in open(path_in, encoding="utf-8"):
        k, name, sl, deps, scope, acc, note = line.rstrip("\n").split("\t")
        r = cap.get(k)
        rows = [[k, name, sl, deps, scope, acc, note]]
        if r and r["verdict"]:
            v = r["verdict"]
            base, arg = v.split(":")[0], v.split(":", 1)[1] if ":" in v else ""
            extra = f" Full review: {v} ({r['reviewer_lane']})."
            if base == "fix_ac" and r["ac_text"]:
                rows[0][5] = r["ac_text"]
            elif base == "split" and len({p.split(chr(31))[0] for p in r.get("ac_parts", [])}) > 1:
                groups = OrderedDict()
                for p in r["ac_parts"]:
                    part, art, text = p.split(chr(31))
                    groups.setdefault(part, (art, []))[1].append(text)
                (_, (art0, t0)), *more = groups.items()
                rows[0][5] = " | ".join(t0)
                for i, (_, (art, texts)) in enumerate(more, 2):
                    rows.append([f"{k}-p{i}", f"{name} (part {i}: {art})", f"{slug(sl)[:48]}-part-{i}", deps,
                                 f"{scope}; split from {k} by the full review; artifact {art}", " | ".join(texts),
                                 f"{note} Split part {i} of {k} by the full review."])
            elif base in ("fix_ac", "split"):
                tally["needs_ac_text"] += 1
                extra += " Corrected AC text pending."
            elif base == "merge_with":
                extra = f" Full review: merged into {arg}; kept, never deleted ({r['reviewer_lane']})."
            if r.get("ac_dropped"):
                extra += f" Dropped ACs: {r['ac_dropped']}."
            rows[0][6] = note + extra
            tally[base] += 1
        elif k in r8 and {r_["feature_level"] for r_ in r8[k].values()} == {k}:
            fr = next(iter(r8[k].values()))       # the lane reviewed the R8 feature as a whole
            vb = fr["verdict"].split(":")[0]
            if vb == "partial" and fr["residual"]:
                rows[0][5] = f"AC-1: {fr['residual']} (residual after {fr['target']})"
                rows[0][6] = note + f" Full review: partial ({fr['reviewer_lane']}); acceptance narrowed to the residual; drafted: {acc}"
            elif fr["verdict"]:
                rows[0][6] = note + f" Full review: {fr['verdict']} ({fr['reviewer_lane']})" + \
                    (f"; covered by {fr['target']} {fr['test_ref']}" if vb == "covered" else "") + "."
            tally["r8_feature_" + (vb or "none")] += 1
        elif k in r8:
            segs = re.split(r" \| (?=AC-\d+:)", acc)
            notes = []
            for i, sg in enumerate(segs):
                n_ = re.match(r"AC-(\d+):", sg)
                rr = r8[k].get(n_.group(1)) if n_ else None
                if not rr or not rr["verdict"]:
                    continue
                vb = rr["verdict"].split(":")[0]
                if vb == "partial" and rr["residual"]:
                    segs[i] = f"AC-{n_.group(1)}: {rr['residual']} (residual after {rr['target']})"
                notes.append(f"AC-{n_.group(1)} {rr['verdict']}"
                             + (f" by {rr['target']} {rr['test_ref']}" if vb == "covered" else ""))
                tally["r8_" + vb] += 1
            rows[0][5] = " | ".join(segs)
            if notes:
                rows[0][6] = note + " Full review: " + "; ".join(notes) + "."
        else:
            tally["unchanged"] += 1
        if r and r.get("research_only_all"):
            RESEARCH_ONLY.append((k, r["research_only"]))
            tally["research_only (removed)"] += 1
            continue
        if r and r.get("research_only"):
            RESEARCH_ONLY.append((k, r["research_only"]))
            rows[0][6] = f"{rows[0][6]} Research-only ACs removed: {r['research_only'][:200]}."
        if r and r.get("provisional"):
            for row_ in rows:
                row_[6] = f"{row_[6]} provisional: {r['provisional'][:200]}".strip()
            tally["provisional note"] += 1
        oc = [x for x in ([r] if r else []) + list(r8.get(k, {}).values()) if x.get("owner_conflict")]
        if oc:      # owner items no longer hold allocation (owner via PM 2026-12-12): allocate pending with a blocker
            q = re.sub(r"^owner decision:\s*", "", oc[0]["owner_conflict"])
            for row_ in rows:
                row_[6] = f"{row_[6]} blocker: owner decision {q[:200]}".strip()
            tally["owner_blocker"] += 1
        res += rows
    with open(path_out, "w", encoding="utf-8", newline="\n") as fh:
        for row in res:
            fh.write("\t".join(re.sub(r"\s+", " ", c).strip() for c in row) + "\n")
    return len(res), tally


ALL_SETS = ["b_id", "bundled", "r8_covered", "pending_amend", "pg", "c", "a", "covered", "research_a", "r8", "cap"]
PASSED_RESIDUAL_SETS = {"a", "research_a", "covered", "r8_covered", "b_id"}
CATEGORY = {"r8_covered": "covered-residual", "a": "class-a residual (eng)", "covered": "class-a residual (eng)",
            "research_a": "class-a residual (research)", "b_id": "b/c/bundled", "pending_amend": "b/c/bundled",
            "bundled": "b/c/bundled", "pg": "b/c/bundled", "c": "b/c/bundled"}


def bundle(rows_corr, extra, amend):
    """Bundling rules (lead 2026-12-12):
    1. a residual on a PASSED target (sets a, research_a, covered, r8_covered, b_id) becomes an added AC of the R8 id
       of the same passed MG when that R8 row is in this batch; otherwise one new id per passed MG per risk class.
    2. a residual on a PENDING target never gets a new id: it becomes an amend row (add) on that MG.
    3. wrong_target:new rows stay new ids, grouped by capability (label and artifact of the merged key).
    Returns (allocation rows, amend rows, stats)."""
    r8_by_mg = {}
    for i, r in enumerate(rows_corr):
        if r[0].startswith("R8-") and re.fullmatch(r"MG-\d+", r[3]):
            r8_by_mg.setdefault(r[3], i)
    groups, single, stats = OrderedDict(), [], defaultdict(int)
    for e in extra:
        st, base = STATES.get(e["tmg"], ""), e["verdict"].split(":")[0]
        unit = f"{e['accept']} [{e['set']} {e['item']}]"
        if e["verdict"] == "wrong_target:new":
            parts = e["cap_key"].split("|")
            cap = f"{parts[0]}|{parts[-1]}" if len(parts) >= 3 else (e["cap_key"] or e["tmg"] or e["item"])
            groups.setdefault(("capability", cap, e["risk"]), []).append(e)
        elif (st == "pass" or e["tmg"] in RECORDED) and e["set"] in PASSED_RESIDUAL_SETS:
            if e["tmg"] in r8_by_mg:
                row = rows_corr[r8_by_mg[e["tmg"]]]
                n_ = len(re.findall(r"(?:^| \| )AC-\d+:", row[5])) + 1
                row[5] = f"{row[5]} | AC-{n_}: {unit}"
                row[6] = f"{row[6]} Full review adds AC-{n_} from {e['set']} {e['item']}."
                stats["folded into an R8 id"] += 1
            else:
                groups.setdefault(("passed", e["tmg"], e["risk"]), []).append(e)
        elif st and st != "pass" and e["tmg"] not in RECORDED:
            amend.append([e["tmg"], "add", e["accept"], f"full review {e['set']} {e['item']}: residual on pending {e['tmg']} (no new id)"])
            stats["moved to amend (pending target)"] += 1
        else:
            single.append(e)
    out_rows, cat = [], defaultdict(int)
    for (kind, k, risk), es in groups.items():
        acs = " | ".join(f"AC-{i}: {e['accept']} [{e['set']} {e['item']}]" for i, e in enumerate(es, 1))
        sets = sorted({e["set"] for e in es})
        if kind == "passed":
            name = f"Additions to passed {k} ({risk}): {es[0]['title'][:60]}"
            row = [f"bundle:{k}:{risk}", name, slug(f"additions-{k}-{risk}"), k,
                   f"Rule-8 additions to passed {k} from the full review ({len(es)} asks, sets {', '.join(sets)})",
                   acs, "full review bundle: " + "; ".join(f"{e['set']} {e['item']}" for e in es), "Backlog"]
        else:
            name = f"New capability {k.replace('|', ': ')} ({risk})"[:110]
            row = [f"capability:{k}:{risk}", name, slug(f"cap-{k}-{risk}"), "none",
                   f"Wrong-target asks grouped by capability {k} ({len(es)} asks)", acs,
                   "full review bundle: " + "; ".join(f"{e['set']} {e['item']}" for e in es), "Backlog"]
        out_rows.append(row)
        cat[CATEGORY.get(sets[0], sets[0]) + (" (mixed sets)" if len(sets) > 1 else "")] += 1
    for e in single:
        out_rows.append(e["row"])
        cat[CATEGORY.get(e["set"], e["set"])] += 1
    stats["groups"] = len(groups)
    stats["single"] = len(single)
    return out_rows, cat, stats


def write_batches(a, extra_alloc, amend, rebind=()):
    """alloc-batch.tsv: rows-corrected (CAP and R8, verdicts applied), then the review's bundled new ids, once, on a
    fresh main. amend-batch.tsv: acceptance edits on ids that already exist and are not passed (add or replace)."""
    os.makedirs(a.batch_dir, exist_ok=True)
    clean = lambda c: re.sub(r"\s+", " ", str(c)).strip().rstrip(".").replace(" \u2014 ", " - ")
    rows_corr = []
    if a.corrected_rows and os.path.exists(a.corrected_rows):
        for l in open(a.corrected_rows, encoding="utf-8"):
            rows_corr.append(l.rstrip("\n").split("\t")[:7] + ["Backlog"])
    amend = list(amend)
    restored = h3_restore(rows_corr, amend)
    extra_rows, cat, stats = bundle(rows_corr, extra_alloc, amend)
    rows = rows_corr + extra_rows
    seen, n_dup = set(), 0
    with open(os.path.join(a.batch_dir, "alloc-batch.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("key\tname\tslug\tdeps\tscope\tacceptance\tnote\tphase\n")
        for r in rows:
            if r[2] in seen:
                n_dup += 1
                r = r[:2] + [f"{r[2][:52]}-{n_dup}"] + r[3:]
            seen.add(r[2])
            fh.write("\t".join(clean(c) for c in r) + "\n")
    with open(os.path.join(a.batch_dir, "amend-batch.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("id\tmode\tacceptance\tnote\n")
        for r in amend:
            fh.write("\t".join(clean(c) for c in r) + "\n")
    with open(os.path.join(a.batch_dir, "notes-batch.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("id\tnote\n")      # one note per MG; mg_ledger_batch note never changes state
        for r in NOTES_BATCH:
            fh.write("\t".join(clean(c) for c in r) + "\n")
    with open(os.path.join(a.batch_dir, "lost-ac-restore.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("cap\tdraft_ac\tcodex_disposition\treceiving_row\taction\n")
        for r in H3_LOG:
            fh.write("\t".join(clean(c) for c in r) + "\n")
    empty_a = sum(1 for r in rows if not r[5].strip())
    empty_m = sum(1 for r in amend if not str(r[2]).strip())
    if empty_a or empty_m:
        print(f"WARNING: {empty_a} alloc rows and {empty_m} amend rows have an empty acceptance")
    n_cap = sum(1 for r in rows_corr if r[0].startswith("CAP-"))
    n_r8 = sum(1 for r in rows_corr if r[0].startswith("R8-"))
    summary = [f"bundling: review new ids before {len(extra_alloc)}, after {len(extra_rows)} "
               f"({stats['groups']} bundles, {stats['single']} single, {stats['folded into an R8 id']} ACs folded "
               f"into R8 ids, {stats['moved to amend (pending target)']} moved to amend)",
               f"unique new ids by source: CAP {n_cap}; R8 {n_r8}; " +
               "; ".join(f"{k} {v}" for k, v in sorted(cat.items())) + f"; rebinds 0 ({len(rebind)} listed, not applied)",
               f"total new ids {len(rows)}; amend rows {len(amend)}; slugs suffixed {n_dup}",
               "handoff-3 lost-AC rows: " + (", ".join(f"{k} {v}" for k, v in restored.items()) or "none yet"),
               "stricter-verdict changes: " + (", ".join(f"{k} {v}" for k, v in sorted(STRICT.items())) or "none"),
               "allocations held back (note only): " + (", ".join(f"{k} {v}" for k, v in sorted(STRICT_HELD.items())) or "none")]
    open(os.path.join(a.batch_dir, "bundling-summary.txt"), "w", encoding="utf-8").write("\n".join(summary) + "\n")
    print("\n".join(summary))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dir", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report")
    ap.add_argument("--ruling")
    ap.add_argument("--alloc-map")
    ap.add_argument("--alloc-rows")
    ap.add_argument("--ledger")
    ap.add_argument("--also", nargs="*", default=[], help="extra folders with newer lane/check files (searched first)")
    ap.add_argument("--receipts", help="reader-receipts folder (default: docs/lab/engineering/idea-inventory/reader-receipts)")
    ap.add_argument("--rulings", nargs="*", help="extra research-rulings files (the --dir glob is always read)")
    ap.add_argument("--lead-notes", help="default: lead-notes.tsv beside fold.py")
    ap.add_argument("--commands")
    ap.add_argument("--anti-join", help="final ledger.json: list items with a verdict whose id is not found in it")
    ap.add_argument("--batch-dir", help="write alloc-batch.tsv and amend-batch.tsv here (with --commands --replay)")
    ap.add_argument("--replay", action="store_true",
                    help="CAP and R8 verdicts go in through rows-corrected.tsv (fresh allocation); no commands for them")
    ap.add_argument("--corrected-rows", help="write alloc rows with the verdicts applied (needs --alloc-rows)")
    ap.add_argument("--ledger-exe", default="C:/GIT/MidiGenesis-tmp/rec-bin/mg_ledger_mm.exe")
    ap.add_argument("--root", default="C:/GIT/MidiGenesis-tmp/alloc-wt")
    ap.add_argument("--no-trace", help="no-trace.tsv from trace.py (default: beside --out)")
    a = ap.parse_args()
    EXTRA_DIRS.extend(a.also)
    out, x = fold(a)
    write_tsv(a.out, out)
    if a.ruling:
        write_tsv(a.ruling, x["ruling"])
    summary, text = report(out, x)
    if a.report:
        open(a.report, "w", encoding="utf-8", newline="\n").write(text)
    print(summary)
    # hand-out lists beside the report: items with no verdict, and drafted CAP ACs not accounted for
    hd = os.path.dirname(os.path.abspath(a.report or a.out))
    cl = lambda t: re.sub(r"\s+", " ", str(t)).strip()
    with open(os.path.join(hd, "missing.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("item_set\titem_id\tsource_file:line\ttarget\tstatus\tcodex_status\n")
        for r in x["missing"] + x["awaiting"]:
            st = "awaiting codex" if r in x["awaiting"] else "no verdict"
            fh.write("\t".join(cl(c) for c in [r["item_set"], r["item_id"], r["source_file:line"], r["target"], st,
                                                 r["codex_status"]]) + "\n")
    drafted = {r["item_id"]: r.get("ac_drafted", "") for r in out if r["item_set"] == "cap"}
    with open(os.path.join(hd, "lost-acs.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("cap\tlost_ac\tdrafted_acs\tcheck_rows\tdrafted_text\thint\n")
        for cap, g, n_, m_, h in x["lost"]:
            segs = {int(mm.group(1)): t for t in drafted.get(cap, "").split(" | ")
                    for mm in [re.match(r"AC-(\d+)", t)] if mm}
            for ac in g:
                fh.write("\t".join(cl(c) for c in [cap, ac, n_, m_, segs.get(ac, ""), h]) + "\n")
    if a.corrected_rows and a.alloc_rows:
        n, t = corrected_rows(a.alloc_rows, a.corrected_rows, out)
        print(f"corrected rows: {n}; " + ", ".join(f"{k} {v}" for k, v in sorted(t.items())))
    if RESEARCH_ONLY:
        with open(os.path.join(os.path.dirname(os.path.abspath(a.report or a.out)), "research-only.tsv"), "w",
                  encoding="utf-8", newline="\n") as fh:
            fh.write("key\tresearch_only_acs\n")
            for k_, t_ in RESEARCH_ONLY:
                fh.write(f"{k_}\t{re.sub(r'[\t\n]', ' ', t_)}\n")
    if a.anti_join:
        text = open(a.anti_join, encoding="utf-8").read()
        # items in no-trace.tsv (companion, holdout_sealed, provisional, fits/already_met without an MG, research-only)
        # need no ledger change: they go in the closing record, so the anti-join counts only (a) and (b) items
        nt = a.no_trace or os.path.join(os.path.dirname(os.path.abspath(a.out)), "no-trace.tsv")
        skip = {tuple(l.rstrip("\n").split("\t")[:2]) for l in open(nt, encoding="utf-8")} if os.path.exists(nt) else set()
        lost = [r for r in out if r["verdict"] and (r["item_set"], r["item_id"]) not in skip
                and r["item_id"].split("/")[0] not in text]
        path = os.path.join(os.path.dirname(os.path.abspath(a.out)), "anti-join-missing.tsv")
        write_tsv(path, lost)
        print(f"anti-join: {len(lost)} items with a verdict not traceable in {a.anti_join} -> {path}")
    if a.commands:
        BATCH_ALLOC.clear()
        BATCH_AMEND.clear()
        t = commands(out, a, x["unresolved"], x["coded_pending"])
        print("commands: " + ", ".join(f"{k} {n}" for k, n in sorted(t.items())))
        if a.batch_dir:
            write_batches(a, BATCH_ALLOC, BATCH_AMEND, x["rebind"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
