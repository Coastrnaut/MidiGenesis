"""b104: build research's rows for the living coverage index (CR-11) as one TSV.

Run from the repo root:  python -I docs/lab/research-review-audit/agents-1210b/b104-make-tsv.py
Writes b104-coverage-rows.tsv beside this file, then checks the row counts (40, 102, 181) and
that no source_id repeats. Stdlib only; reads committed files and git.

Sources (all on research/paper unless noted):
  R19 titles and dependencies: steer.md 13.R3 §5 at origin/round8/integ 6fad041ef (git show).
  R19 dispositions: b102 part 2 §2.2 as amended by b103 part 2 §5.2 (table R19 below).
  Register rows: b76/r19-32-readiness-register.md §3.1 (parsed); codes and targets from b102 part 2
  §2.3 and R9 §2.5 (table REG below); R-02 reopened into Q9 by b103 part 2 §5.2.
  RP rows: docs/lab/paper/ledger.json (parsed); dispositions from b102 part 2 §2.4.
Codes (steer.md 13.R12, the R9 code set): VFY A AC F N RP B D S RT. Mapping of research words:
  keep -> the source row's own code (RP, B, A or N); merge -> RT, F or AC; defer -> D;
  close -> S when superseded, VFY when the ledger records it done (recorded scope only).
"""
import json
import re
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
B76 = HERE / "b76"
REGISTER = B76 / "r19-32-readiness-register.md"
B102 = HERE / "b102" / "part-2-coverage-receipts-funds.md"
B103 = HERE / "b103" / "part-2-endpoint-coverage-residuals.md"
B101 = HERE / "b101-v5-redteam.md"
LEDGER = ROOT / "docs" / "lab" / "paper" / "ledger.json"
OUT = HERE / "b104-coverage-rows.tsv"
STEER_REV = "6fad041ef"
COLUMNS = ["source_id", "requirement", "split_alias_of", "canonical", "disposition", "acceptance",
           "role", "evidence_status", "predecessors", "start_label", "owner_approval"]
CODES = {"VFY", "A", "AC", "F", "N", "RP", "B", "D", "S", "RT"}


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True,
                          encoding="utf-8", check=True).stdout


def sha(path):
    return git("log", "-1", "--format=%h", "--", str(path.relative_to(ROOT)).replace("\\", "/")).strip()


def words(text, n):
    """The first n words of text, with tabs, bold marks and backticks removed and runs of spaces made single."""
    text = " ".join(text.replace("\t", " ").replace("**", "").replace("`", "").split())
    parts = text.split(" ")[:n]
    while len(parts) > 1 and parts[-1].lower().strip(",;:") in ("and", "or", "the", "of", "with", "a", "to", "in"):
        parts.pop()
    return " ".join(parts).rstrip(",;:")


def is_word_char(ch):
    """True for a letter, a digit or an underscore (the characters that can be inside a word)."""
    return ch.isalnum() or ch == "_"


def owner_cited(text):
    """'y' when a word in text starts with "owner" or "Owner", otherwise 'n'."""
    for word in ("owner", "Owner"):
        start = text.find(word)
        while start != -1:
            if start == 0 or not is_word_char(text[start - 1]):
                return "y"
            start = text.find(word, start + 1)
    return "n"


def two_digits(s):
    """True when s is exactly two digit characters."""
    return len(s) == 2 and s.isdecimal()


# ---------------------------------------------------------------- R19 (40)
# id: (research word, code, canonical home, start label); b102 §2.2, amended by b103 §5.2.
R19 = {
    "01": ("keep", "B", "R19-01 (Receipt 1 stage 2)", "after T6 release"),
    "02": ("keep", "B", "R19-02 (A-J slots)", "after T6 release"),
    "03": ("merge", "RT", "R19-18", "with home R19-18"),
    "04": ("merge", "RT", "R19-02 + b95 plans", "with home R19-02"),
    "05": ("close", "S", "v5 prospective design (legacy H2/H3 kept, sealed)", "closed: superseded"),
    "06": ("keep", "RP", "R19-06 (F0a-1 census with lead)", "now ($0)"),
    "07": ("keep", "RP", "R19-07 (Q1-Q11 cases; Q9)", "now ($0); closes at F"),
    "08": ("merge", "RT", "R19-24", "with home R19-24"),
    "09": ("keep", "B", "R19-09 (A-D final)", "after T6 release"),
    "10": ("keep", "RP", "R19-02/R19-09 acceptance line (no id)", "inside R19-02 slot fill"),
    "11": ("keep", "B", "R19-11 (reproduction legs, T25 labels)", "after lead builds/receipts (H6)"),
    "12": ("merge", "RT", "b3/b17 literature packet", "with home b3/b17"),
    "13": ("merge", "RT", "R19-12", "with home R19-12"),
    "14": ("merge", "RT", "MG-1099/MG-1112..1126 census", "with home MG-1099"),
    "15": ("keep", "RP", "R19-15 (b98 part 1; FS-D/MG-1133)", "now ($0)"),
    "16": ("keep", "B", "R19-16 (writer custodian/pool/seal)", "after owner decision"),
    "17": ("keep", "RP", "R19-17 (limitations)", "slots fill after T6"),
    "18": ("merge", "F", "Receipt 4", "with home Receipt 4"),
    "19": ("keep", "RP", "R19-19 (method-10 grid)", "rerun at funded n"),
    "20": ("merge", "RT", "R19-07", "with home R19-07"),
    "21": ("defer", "D", "Round 9 funding amendment", "trigger: owner dated cap after F0 exit, B1/B2 closed"),
    "22": ("merge", "RT", "R19-12", "with home R19-12"),
    "23": ("merge", "RT", "separate-ledger decision (owner 13.9 item 3)", "with home ledger decision"),
    "24": ("keep", "B", "R19-24 (O4 session)", "after lane O, MG-1140, owner"),
    "25": ("keep", "B", "R19-25 (manuscript final)", "after T6 release"),
    "26": ("keep", "B", "R19-26 (technical report final)", "after R19-01/09/11"),
    "27": ("keep", "B", "R19-27 (songwriter guide)", "after lane O and O4"),
    "28": ("keep", "RP", "R19-28 (prereg coverage vs v5)", "now ($0)"),
    "29": ("keep", "RP", "R19-29 (b101 dispositions, non-writer)", "now ($0)"),
    "30": ("defer", "D", "Round 9 venue/artifact plan", "trigger: owner publication decision"),
    "31": ("merge", "RT", "R19-14", "with home R19-14"),
    "32": ("keep", "RP", "R19-32 (register refresh vs v5 + b101)", "now ($0)"),
    "33": ("keep", "B", "R19-33 (REV-17 final fact review)", "after filled text (R19-25/26/09)"),
    "34": ("merge", "RT", "R19-29", "with home R19-29"),
    "35": ("merge", "RT", "R19-32", "with home R19-32"),
    "36": ("keep", "RP", "R19-36 (REV table)", "final after T6 + REV-17"),
    "37": ("merge", "F", "MG-1099 (+ research record-survival review AC)", "before the X06 documentation cut"),
    "38": ("merge", "RT", "R19-18", "with home R19-18"),
    "39": ("merge", "F", "owner packet + Receipt 4", "with home Receipt 4"),
    "40": ("merge", "F", "Receipt 4", "with home Receipt 4"),
}
R19_ENGINEERING = {"14", "37"}  # homes named as engineering work in b102 §2.2 / b103 §5.2
R19_PARTIAL = {"06", "07", "17", "28", "32", "36"}  # b76 partial files
R19_ACCEPT_OVERRIDE = {
    "10": "claim-matrix patch applied in R19-02 slot fill, or owner allocates id (b103 5.2)",
    "37": "research signs record-survival list at the cut's sha (b103 5.2)",
}


def r19_table():
    text = git("show", f"{STEER_REV}:docs/lab/engineering/steer.md")
    rows = {}
    for line in text.splitlines():
        m = re.match(r"\| R19-(\d\d) / [A-E] / [^|]+\| (.+?) \| (.+?) \| (.+?) \| (.+?) \| (.+?) \|$", line)
        if m:
            rows[m.group(1)] = {"title": m.group(2), "accept": m.group(5), "deps": m.group(6)}
    return rows


def r19_preds(deps):
    deps = re.sub(r"\$\d+\S*", "", deps)
    out = []
    for a, b in re.findall(r"(?<![\dH])(\d\d)(?:[–-](\d\d))?(?!\d)", deps):
        lo, hi = int(a), int(b or a)
        out += [f"R19-{i:02d}" for i in range(lo, hi + 1)]
    for a, b in re.findall(r"H(\d)(?:[–-](\d))?", deps):
        lo, hi = int(a), int(b or a)
        out += [f"H{i}" for i in range(lo, hi + 1)]
    if "T6" in deps:
        out.append("T6")
    return ";".join(dict.fromkeys(out)) or "none"


def readme_blockers():
    out = {}
    for line in (B76 / "README.md").read_text(encoding="utf-8").splitlines():
        # a table row "| NN | text |": two digits in the first cell, any text in the second
        if line.startswith("| ") and two_digits(line[2:4]) and line[4:7] == " | " and line.endswith(" |") \
                and len(line) > 9:
            out[line[2:4]] = line[7:-2]
    return out


def build_r19():
    steer, blockers = r19_table(), readme_blockers()
    s102, s103, s101 = sha(B102), sha(B103), sha(B101)
    rows = []
    for rid in sorted(R19):
        word, code, home, start = R19[rid]
        src = steer[rid]
        if rid in R19_PARTIAL:
            f = next(B76.glob(f"r19-{rid}-*.md"))
            ev = f"V {sha(f)}"
        elif rid == "29":
            ev = f"V {s101}"
        elif rid in ("10", "21", "37"):
            ev = f"R {s103}"
        elif word in ("merge", "close"):
            ev = f"R {s102}"
        else:
            ev = "U"
        alias = home.split(" (")[0] if code in ("RT", "F") else ("R19-02/R19-09" if rid == "10" else "-")
        title = src["title"].split(":")[0]
        rows.append({
            "source_id": f"R19-{rid}",
            "requirement": words(title, 12),
            "split_alias_of": alias,
            "canonical": home,
            "disposition": code,
            "acceptance": R19_ACCEPT_OVERRIDE.get(rid, words(src["accept"], 20)),
            "role": "engineering" if rid in R19_ENGINEERING else "research",
            "evidence_status": ev,
            "predecessors": r19_preds(src["deps"]),
            "start_label": start,
            "owner_approval": owner_cited(src["deps"] + " " + blockers.get(rid, "")),
            "_word": word,
        })
    return rows


# ---------------------------------------------------------------- register (102)
# (first, last, R9 code, research word, canonical target); b102 §2.3 + R9 §2.5.
REG = [
    ("O", 1, 5, "B", "keep", "owner design decision (F0a-2)"),
    ("O", 6, 6, "D", "defer", "owner-only appendix decision (later)"),
    ("O", 7, 10, "B", "keep", "owner: retry, registration, cap, keys after F0"),
    ("O", 11, 14, "B", "keep", "owner: design principles; pricing after F0b-4"),
    ("O", 15, 17, "B", "keep", "owner: reviewer, publication, parity"),
    ("O", 18, 21, "B", "keep", "owner: pilot band, N, Q11, floor before freeze"),
    ("L", 1, 1, "B", "keep", "T6/X06 receipts"),
    ("L", 2, 2, "A", "keep", "B0/B1 main consolidation and ledger move"),
    ("L", 3, 4, "B", "keep", "ledger allocation (owner authority)"),
    ("L", 5, 5, "A", "keep", "MG-1137 (MG-1136/1138 distinct)"),
    ("L", 6, 6, "B", "keep", "F0b-4 priced bounds, same-ceiling pilot"),
    ("L", 7, 7, "RP", "keep", "proposed RP-190 (label, not allocated)"),
    ("L", 8, 9, "B", "keep", "F0a/F0b GEN adapter census"),
    ("L", 10, 11, "B", "keep", "MG-1110 + isolated brief writer"),
    ("L", 12, 12, "AC", "merge", "MG-1134"),
    ("L", 13, 13, "B", "keep", "F0 exit"),
    ("E", 1, 4, "A", "keep", "MG-1078/1079/1101/1127/1128"),
    ("E", 5, 6, "AC", "merge", "MG-1133 (FS-B+)"),
    ("E", 7, 7, "A", "keep", "MG-1134"),
    ("E", 8, 8, "N", "keep", "FS-D (new contract, no id)"),
    ("E", 9, 9, "N", "keep", "NE5' (new contract, no id)"),
    ("E", 10, 10, "N", "keep", "NE6' (new contract, no id)"),
    ("E", 11, 11, "F", "merge", "MG-1133/1134/NE5'/NE6' (NE7' folded)"),
    ("E", 12, 15, "A", "keep", "MG-1129/1037/1038/1110/1141"),
    ("E", 16, 16, "B", "keep", "MG-1135 (reserved)"),
    ("E", 17, 17, "AC", "merge", "MG-1051/1044"),
    ("E", 18, 21, "N", "keep", "GEN adapter census + FS-D/MG-1101 (new)"),
    ("E", 22, 23, "AC", "merge", "MG-1141/1134/1133"),
    ("E", 24, 25, "AC", "merge", "MG-1133/FS-D"),
    ("E", 26, 27, "AC", "merge", "MG-1127/1079/1133"),
    ("E", 28, 29, "AC", "merge", "MG-1134"),
    ("E", 30, 31, "AC", "merge", "FS-D; MG-1141/1134"),
    ("E", 32, 33, "AC", "merge", "MG-1134"),
    ("E", 34, 36, "AC", "merge", "MG-1127; MG-1079 (PB-36)"),
    ("E", 37, 38, "AC", "merge", "GEN adapter census; NE5' Q9"),
    ("E", 39, 39, "AC", "merge", "MG-1134"),
    ("R", 1, 1, "RP", "keep", "research: brief grammar, isolated writer, overlap"),
    ("R", 2, 2, "F", "merge", "Q9 (R19-07, F0b-2)"),  # b103 §5.2: reopened, merged into Q9
    ("R", 3, 3, "RP", "keep", "research: brief grammar, isolated writer, overlap"),
    ("R", 4, 8, "RP", "keep", "research: new amendment, Q9/Q10/Q11, edge rules"),
    ("R", 9, 12, "RP", "keep", "research: independent cases, pins, method minima"),
    ("R", 13, 16, "RP", "keep", "research: access log, model/prices, tool set, grid"),
    ("R", 17, 21, "RP", "keep", "research: same-ceiling pilot, B2, retry, sensitivity"),
    ("R", 22, 24, "RP", "keep", "research: reporting, red-team dispositions, precision"),
    ("R", 25, 26, "RP", "keep", "research: full design freeze; public hash"),
    ("R", 27, 29, "RP", "keep", "research: method-10 review, access log, v6 draft"),
]
GATES = {"F": "before F (freeze)", "P": "before P (pilot send)", "M": "before M (main set)",
         "A": "before A (analysis)", "opt": "optional part only", "F, P": "before F and P"}


def reg_lookup(rid):
    side, num = rid[0], int(rid[2:])
    for s, lo, hi, code, word, target in REG:
        if s == side and lo <= num <= hi:
            return code, word, target
    raise KeyError(rid)


def build_register():
    s_reg, s103 = sha(REGISTER), sha(B103)
    rows = []
    for line in REGISTER.read_text(encoding="utf-8").splitlines():
        # keep only register rows, which start "| X-NN |" with X one of O, L, E or R
        if not (line.startswith("| ") and line[2:3] in ("O", "L", "E", "R") and line[3:4] == "-"
                and two_digits(line[4:6]) and line[6:8] == " |"):
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        rid, prereq, side, evid, stop, state = cells[:6]
        code, word, target = reg_lookup(rid)
        gate = re.search(r"\(((?:F|P|M|A|opt)(?:, P)?)\)\s*$", stop)
        m = re.search(r"(?:blocked on|depends on) ([^;(]+)", state)
        preds = m.group(1).strip() if m else "none"
        ids = re.findall(r"[OLER]-\d\d(?:\.\.[OLER]-\d\d)?", preds)
        if ids and len(" ".join(ids)) >= len(preds) - 12:
            preds = ";".join(ids)
        alias = "-"
        if rid == "R-02":
            ev, alias, accept = f"R {s103}", "Q9", "Q9 provenance and calibration receipts (b103 4.1)"
            start, preds = "before F (freeze)", "R19-07"
        else:
            ev = f"R {s_reg}" if state.startswith("drafted") else "U"
            accept = words(evid, 20)
            start = GATES[gate.group(1)] if gate else "none (no gate)"
        if rid == "E-11":
            alias = "NE7'"
        if rid == "L-07":
            alias = "RP-190 (label)"
        rows.append({
            "source_id": f"REG:{rid}",
            "requirement": words(re.sub(r"\s*\([^)]*\)", "", prereq).split(";")[0], 12),
            "split_alias_of": alias,
            "canonical": target,
            "disposition": code,
            "acceptance": accept,
            "role": side.split(" ")[0],
            "evidence_status": ev,
            "predecessors": words(preds, 12),
            "start_label": start,
            "owner_approval": "y" if side == "owner" else owner_cited(prereq + " " + evid + " " + target),
            "_word": word,
        })
    return rows


# ---------------------------------------------------------------- RP ledger (181)
def build_rp():
    data = json.loads(LEDGER.read_text(encoding="utf-8"))
    s_led = sha(LEDGER)
    rx = re.compile(r"[Oo]wner(?:'s)? (?:20\d\d-|approv|decision|chose|words|confirm|direct|ruling|authori|OK|cap)")
    rows = []
    for f in data["features"]:
        done = f["status"] == "done"
        blockers = f.get("blockers") or []
        rows.append({
            "source_id": f["id"],
            "requirement": words(f["title"], 12),
            "split_alias_of": "-",
            "canonical": f["id"] + (" (recorded scope only)" if done else ""),
            "disposition": "VFY" if done else "A",
            "acceptance": words(str(f.get("acceptance", "")), 20) or "-",
            "role": "engineering" if f.get("kind") == "engineering-support" else "research",
            "evidence_status": f"V {s_led}",
            # a done record's blockers field is historical text, not a live predecessor
            "predecessors": "none" if done else (";".join(map(str, blockers)) or "T6 release;receipts 1-4"),
            "start_label": "closed (recorded done)" if done else "closes after T6 release and receipts",
            "owner_approval": "y" if rx.search(json.dumps(f, ensure_ascii=False)) else "n",
            "_word": "close" if done else "keep",
        })
    return rows


def main():
    sets = {"R19": build_r19(), "register": build_register(), "RP ledger": build_rp()}
    expect = {"R19": 40, "register": 102, "RP ledger": 181}
    allrows = [r for rows in sets.values() for r in rows]
    ids = [r["source_id"] for r in allrows]
    dup = sorted({i for i in ids if ids.count(i) > 1})
    problems = [f"{k}: {len(v)} rows, expected {expect[k]}" for k, v in sets.items() if len(v) != expect[k]]
    problems += [f"duplicate source_id {d}" for d in dup]
    problems += [f"{r['source_id']}: bad code {r['disposition']}" for r in allrows if r["disposition"] not in CODES]
    problems += [f"{r['source_id']}: requirement over 12 words" for r in allrows if len(r["requirement"].split()) > 12]
    with OUT.open("w", encoding="utf-8", newline="\n") as fh:
        fh.write("\t".join(COLUMNS) + "\n")
        for r in allrows:
            fh.write("\t".join(str(r[c]).replace("\t", " ") for c in COLUMNS) + "\n")
    for name, rows in sets.items():
        codes, words_ = {}, {}
        for r in rows:
            codes[r["disposition"]] = codes.get(r["disposition"], 0) + 1
            words_[r["_word"]] = words_.get(r["_word"], 0) + 1
        print(f"{name}: {len(rows)} rows; codes {dict(sorted(codes.items()))}; words {dict(sorted(words_.items()))}")
    print(f"total {len(allrows)} rows -> {OUT.name}")
    print("CHECK FAIL: " + "; ".join(problems) if problems else "CHECK PASS: counts 40/102/181, no duplicate source_id")
    raise SystemExit(1 if problems else 0)


if __name__ == "__main__":
    main()
