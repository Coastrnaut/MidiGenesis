"""MG-824 (R6-083) `evidence.py drift-check` on fixture manuscripts (never of record).

  test_drift.py clean|planted|unmarked   ->  governance.r6_drift_<case>

A fixture manuscript is the real docs/lab/paper/manuscript.md (read only) with a marked results section inserted after
the `## 5. Results` heading: prose without numerals, the two synthetic fragments of fixtures/tables/ (rendered by the
MG-821 renderer from tests/r6/paper/tables/fixtures/scenario.json) and one sentence per inline number. The planted case
is the former E27 study: 8 edit classes and 4 benign classes at 40 seeded positions each, one edit per manuscript.
"""
import json
import random
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
EVIDENCE = REPO / "scripts" / "experiments" / "evidence.py"
MANUSCRIPT = REPO / "docs" / "lab" / "paper" / "manuscript.md"
TABLES = HERE / "fixtures" / "tables"
GOLDEN = HERE / "report-golden.json"
sys.path.insert(0, str(EVIDENCE.parent))
import evidence as EV  # noqa: E402

POSITIONS = 40
NUMERAL = re.compile(r"(?<![\w.\-])-?\d+(?:\.\d+)?")
CELL_NUM = re.compile(r"(?<=\| )-?\d+(?:\.\d+)?(?= \|)")
EDITS = ("digit_change", "extra_digit", "interval_bound", "sign_flip", "outcome_word", "row_swap", "n_change",
         "unmarked_number")
BENIGN = ("whitespace", "reflow", "prose_outside_markers", "identical_repaste")
PROSE = "The planted results below are synthetic and labelled as such; they are not results of record."


class Checks:
    def __init__(self, name):
        self.name, self.fails, self.n = name, [], 0

    def expect(self, cond, what):
        self.n += 1
        if not cond:
            self.fails.append(what)

    def done(self):
        for f in self.fails[:40]:
            print(f"FAIL {f}")
        if self.fails:
            print(f"r6_drift_{self.name}: {len(self.fails)} failure(s)")
            return 1
        print(f"r6_drift_{self.name}: OK ({self.n} checks)")
        return 0


def fixture_lines() -> list:
    """The fixture manuscript as LF lines (the real manuscript is only read)."""
    real = MANUSCRIPT.read_bytes().decode("utf-8").replace("\r\n", "\n").split("\n")
    at = real.index("## 5. Results") + 1
    frags, nums = EV.drift_fragments(TABLES)
    block = ["", "<!-- r6:results-section -->", PROSE, ""]
    for tid in sorted(frags):
        block += frags[tid] + [""]
    for nid in sorted(nums):
        block.append(f"The value of {nid.split('/')[1]} is <!-- r6:num {nid} -->{nums[nid]} in this planted row.")
    block += ["<!-- /r6:results-section -->", ""]
    return real[:at] + block + real[at:]


def check(lines) -> dict:
    frags, nums = EV.drift_fragments(TABLES)
    return EV.drift_check("\n".join(lines), frags, nums)


def regions(lines):
    """[(start, end, table id)] of table regions (0-based inclusive), the results-section span, inline lines."""
    out = []
    for i, ln in enumerate(lines):
        m = EV.DRIFT_OPEN.match(ln)
        if m:
            out.append((i, lines.index(f"<!-- /r6:table {m.group(1)} -->", i), m.group(1)))
    rs = (lines.index("<!-- r6:results-section -->"), lines.index("<!-- /r6:results-section -->"))
    inline = [i for i, ln in enumerate(lines) if EV.DRIFT_NUM.search(ln)]
    return out, rs, inline


def region_of(regs, i):
    return next((tid for s, e, tid in regs if s <= i <= e), None)


def numeral_spots(lines, regs, inline, pattern=NUMERAL):
    """[(line, start, end, marker)] of numerals in table rows and inline values (never in marker lines)."""
    spots = []
    for s, e, tid in regs:
        for i in range(s + 1, e):
            spots += [(i, m.start(), m.end(), tid) for m in CELL_NUM.finditer(lines[i])]
    for i in inline:
        m = EV.DRIFT_NUM.search(lines[i])
        t = re.compile(r"-?\d+(?:\.\d+)?").match(lines[i], m.end())
        if t:
            spots.append((i, t.start(), t.end(), m.group(1)))
        b = re.compile(r"\[[^\]]*\]").match(lines[i], m.end())
        if b:
            spots += [(i, m.end() + x.start(), m.end() + x.end(), m.group(1)) for x in pattern.finditer(b.group(0))]
    return spots


def column_cells(lines, regs, heading):
    """[(line, start, end, marker)] of the cells under one column heading in every table."""
    cells = []
    for s, e, tid in regs:
        head = next(i for i in range(s, e) if lines[i].startswith("| "))
        names = [c.strip() for c in lines[head].strip("|").split("|")]
        if heading not in names:
            continue
        k = names.index(heading)
        for i in range(head + 2, e):
            bars = [j for j, ch in enumerate(lines[i]) if ch == "|" and lines[i][j - 1] != "\\"]
            a, b = bars[k] + 2, bars[k + 1] - 1
            if lines[i][a:b] != "-":
                cells.append((i, a, b, tid))
    return cells


def plant(lines, cls, rng):
    """(edited lines, expected line 1-based, expected marker or None) for one edit of class cls."""
    regs, rs, inline = regions(lines)
    new = list(lines)

    def put(i, a, b, text):
        new[i] = new[i][:a] + text + new[i][b:]

    if cls in ("digit_change", "extra_digit", "sign_flip"):
        i, a, b, mk = rng.choice(numeral_spots(lines, regs, inline))
        tok = lines[i][a:b]
        if cls == "digit_change":
            ds = [k for k, ch in enumerate(tok) if ch.isdigit()]
            k = rng.choice(ds)
            tok = tok[:k] + str((int(tok[k]) + rng.randint(1, 9)) % 10) + tok[k + 1:]
        elif cls == "extra_digit":
            tok = tok + ("" if "." in tok else ".") + str(rng.randint(1, 9))
        else:
            tok = tok[1:] if tok.startswith("-") else "-" + tok
        put(i, a, b, tok)
        return new, i + 1, mk
    if cls == "interval_bound":
        spots = [(i, a, b, mk) for i, a, b, mk in numeral_spots(lines, regs, inline)
                 if re.search(r"\[[^\]]*$", lines[i][:a])]
        spots += [(i, m.start(), m.end(), tid) for s, e, tid in regs for i in range(s + 1, e)
                  for c in re.finditer(r"\[[^\]]*\]", lines[i]) for m in NUMERAL.finditer(lines[i], c.start(), c.end())]
        i, a, b, mk = rng.choice(sorted(set(spots)))
        tok = lines[i][a:b]
        put(i, a, b, f"{float(tok) + rng.choice((-1, 1)) * rng.randint(1, 50) / 100:.{len(tok.split('.')[1])}f}")
        return new, i + 1, mk
    if cls == "outcome_word":
        i, a, b, mk = rng.choice(column_cells(lines, regs, "Outcome"))
        word = lines[i][a:b]
        put(i, a, b, rng.choice([w for w in ("support", "null", "contrary", "not_run", "not_estimable") if w != word]))
        return new, i + 1, mk
    if cls == "row_swap":
        pairs = [(i, tid) for s, e, tid in regs for i in range(s + 1, e - 1)
                 if lines[i].startswith("| E") and lines[i + 1].startswith("| E") and lines[i] != lines[i + 1]]
        i, mk = rng.choice(pairs)
        new[i], new[i + 1] = lines[i + 1], lines[i]
        return new, i + 1, mk
    if cls == "n_change":
        spots = column_cells(lines, regs, "n") + [(i, a, b, mk) for i, a, b, mk in numeral_spots(lines, regs, inline)
                                                   if mk.endswith("/n")]
        i, a, b, mk = rng.choice(spots)
        put(i, a, b, str(int(lines[i][a:b]) + rng.choice((-1, 1)) * rng.randint(1, 9)))
        return new, i + 1, mk
    if cls == "unmarked_number":
        spots = [i for i in range(rs[0] + 1, rs[1] + 1) if region_of(regs, i) is None]
        i = rng.choice(spots)
        new.insert(i, f"We also counted {rng.randint(2, 99)} cases by hand.")
        return new, i + 1, None
    raise ValueError(cls)


def benign(lines, cls, rng):
    regs, rs, inline = regions(lines)
    outside = [i for i in range(1, len(lines)) if region_of(regs, i) is None and region_of(regs, i - 1) is None
               or any(i == e + 1 for _, e, _ in regs)]
    new = list(lines)
    if cls == "whitespace":
        if rng.random() < 0.5:
            i = rng.randrange(len(lines))
            new[i] = new[i] + " " * rng.randint(1, 4)
        else:
            new.insert(rng.choice(outside), "")
    elif cls == "reflow":
        cands = [(i, m.start()) for i, ln in enumerate(lines) if region_of(regs, i) is None and "<!--" not in ln
                 and not EV.DRIFT_HEADING.match(ln) and not ln.startswith("|")
                 for m in re.finditer(r" (?=[A-Za-z])", ln) if m.start() > 0]
        i, k = rng.choice(cands)
        new[i:i + 1] = [lines[i][:k], lines[i][k + 1:]]
    elif cls == "prose_outside_markers":
        new.insert(rng.choice(outside), "A sentence added during editing, with no numerals in it.")
    elif cls == "identical_repaste":
        frags, _ = EV.drift_fragments(TABLES)
        at = rng.choice(outside)
        new[at:at] = [""] + frags[rng.choice(sorted(frags))] + [""]
    return new


def study() -> dict:
    base = fixture_lines()
    report = {"positions": POSITIONS, "edits": {}, "benign": {}}
    for k, cls in enumerate(EDITS):
        rng = random.Random(20261203 + k)
        det = mis = 0
        for _ in range(POSITIONS):
            lines, line, mk = plant(base, cls, rng)
            rep = check(lines)
            hit = any(it["line"] == line and it["marker"] == mk for it in rep["items"])
            det += rep["outcome"] == "drift" and hit
            mis += rep["outcome"] == "drift" and not hit
        report["edits"][cls] = {"planted": POSITIONS, "detected": det, "misplaced": mis}
    for k, cls in enumerate(BENIGN):
        rng = random.Random(20261203 + len(EDITS) + k)
        alarms = sum(check(benign(base, cls, rng))["outcome"] != "clean" for _ in range(POSITIONS))
        report["benign"][cls] = {"planted": POSITIONS, "alarms": alarms}
    return report


def cli(*args):
    r = subprocess.run([sys.executable, "-I", str(EVIDENCE), "drift-check", *map(str, args)], capture_output=True,
                       text=True, timeout=120)
    try:
        r.doc = json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        r.doc = None
    return r


def case_clean(ck, tmp):
    before = MANUSCRIPT.read_bytes()
    ms = tmp / "manuscript.md"
    ms.write_text("\n".join(fixture_lines()), encoding="utf-8", newline="\n")
    copy = ms.read_bytes()
    r = cli("--manuscript", ms, "--tables", TABLES)
    doc = r.doc or {}
    ck.expect(r.returncode == 0 and doc.get("outcome") == "clean", f"clean: exit {r.returncode} {doc.get('items')}"
              f" {r.stderr[-300:]}")
    cov = doc.get("coverage") or {}
    ck.expect(cov.get("ratio") == 1.0 and cov.get("total", 0) > 0, f"coverage {cov}")
    ck.expect(doc.get("regions") == {"numbers": 19, "tables": 2}, f"regions {doc.get('regions')}")
    ck.expect(doc.get("warnings") == [], f"warnings {doc.get('warnings')}")
    crlf = tmp / "manuscript-crlf.md"
    crlf.write_bytes(b"\r\n".join(ln.encode("utf-8") + b"  " for ln in fixture_lines()))
    r = cli("--manuscript", crlf, "--tables", TABLES)
    ck.expect(r.returncode == 0 and (r.doc or {}).get("outcome") == "clean", f"CRLF: {(r.doc or {}).get('items')}")
    ck.expect(ms.read_bytes() == copy, "the fixture manuscript changed")
    ck.expect(MANUSCRIPT.read_bytes() == before, "the real manuscript changed")


def case_planted(ck, tmp):
    t0 = time.monotonic()
    rep = study()
    spent = time.monotonic() - t0
    for cls, r in rep["edits"].items():
        ck.expect(r["detected"] == POSITIONS and r["misplaced"] == 0, f"{cls}: {r}")
    for cls, r in rep["benign"].items():
        ck.expect(r["alarms"] == 0, f"benign {cls}: {r}")
    text = json.dumps(rep, indent=2, sort_keys=True) + "\n"
    ck.expect(json.dumps(study(), indent=2, sort_keys=True) + "\n" == text, "the study is not deterministic")
    ck.expect(GOLDEN.is_file() and GOLDEN.read_text(encoding="utf-8") == text,
              f"report differs from {GOLDEN.name}:\n{text}")
    ck.expect(spent < 60, f"study took {spent:.1f} s")


def case_unmarked(ck, tmp):
    lines = fixture_lines()
    _, rs, _ = regions(lines)
    lines.insert(rs[0] + 2, "Hand-typed: 12 of 40 briefs, and -0.5 overall.")
    rep = check(lines)
    um = [it for it in rep["items"] if it["kind"] == "unmarked"]
    ck.expect([(it["line"], it["manuscript"]) for it in um] == [(rs[0] + 3, "12"), (rs[0] + 3, "40"),
                                                                (rs[0] + 3, "-0.5")], f"unmarked {um}")
    cov = rep["coverage"]
    ck.expect(cov["total"] == cov["marked"] + 3 and cov["ratio"] == round(cov["marked"] / cov["total"], 4) < 1,
              f"coverage {cov}")
    # numerals outside the results section and in comments are ignored
    ck.expect(check(fixture_lines()[:2] + ["In 2015 see section 4 [12]. <!-- 99 -->"] + fixture_lines()[2:])
              ["outcome"] == "clean", "numerals outside a results section were flagged")
    # the real manuscript: no marker, clean, coverage 0, a warning
    before = MANUSCRIPT.read_bytes()
    r = cli("--manuscript", MANUSCRIPT, "--tables", TABLES)
    doc = r.doc or {}
    ck.expect(r.returncode == 0 and doc.get("outcome") == "clean" and doc.get("coverage") ==
              {"marked": 0, "ratio": 0, "total": 0} and doc.get("warnings") == ["no r6 marker in the manuscript"],
              f"real manuscript: exit {r.returncode} {doc}")
    ck.expect(MANUSCRIPT.read_bytes() == before, "the real manuscript changed")
    # unclosed region, unknown ids, missing files, bad arguments
    base = fixture_lines()
    regs, _, _ = regions(base)
    s, e, tid = regs[0]
    rep = check(base[:e] + base[e + 1:])
    ck.expect(any(it["kind"] == "unclosed" and it["line"] == s + 1 and it["marker"] == tid for it in rep["items"]),
              f"unclosed {rep['items']}")
    for bad in ("<!-- r6:table no-such-table -->", "Value <!-- r6:num E-99/estimate -->1.0 here."):
        ms = tmp / "bad.md"
        ms.write_text("\n".join(base + [bad]), encoding="utf-8")
        r = cli("--manuscript", ms, "--tables", TABLES)
        ck.expect(r.returncode == 3, f"unknown id {bad}: exit {r.returncode}")
    ck.expect(cli("--manuscript", tmp / "none.md", "--tables", TABLES).returncode == 3, "missing manuscript")
    ck.expect(cli("--manuscript", MANUSCRIPT, "--tables", tmp / "none").returncode == 3, "missing tables folder")
    ck.expect(cli("--no-such-option").returncode == 2, "bad arguments")


CASES = {"clean": case_clean, "planted": case_planted, "unmarked": case_unmarked}


def main():
    name = sys.argv[1] if len(sys.argv) > 1 else ""
    if name not in CASES:
        print(f"usage: test_drift.py {'|'.join(CASES)}")
        return 2
    ck = Checks(name)
    with tempfile.TemporaryDirectory(prefix="r6-drift-") as tmp:
        try:
            CASES[name](ck, Path(tmp))
        except Exception as e:  # a crash is a failure, never an OK
            ck.expect(False, f"crash: {type(e).__name__}: {e}")
    return ck.done()


if __name__ == "__main__":
    sys.exit(main())
