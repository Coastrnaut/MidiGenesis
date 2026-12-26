"""RP-176 re-read audit helper (standard library only, offline, writes nothing but stdout).

Run from the worktree root:

    python -I docs/lab/paper/tools/reread_audit.py cites CXX [--precise]
    python -I docs/lab/paper/tools/reread_audit.py check [CXX ...] [--complete] [--audit-dir DIR]
    python -I docs/lab/paper/tools/reread_audit.py counts [--markdown] [--audit-dir DIR]
    python -I docs/lab/paper/tools/reread_audit.py pin-check
    python -I docs/lab/paper/tools/reread_audit.py selftest

Contracts: specs/rp-176-reread-audit/contracts/reread-audit-cli.md and reread-file.md.
Citation matcher (research.md R4): first-author surname folded to ASCII (NFKD), case-insensitive, within 40
characters of the year (optional a/b suffix). A citation broken over a line end is found too: the year may sit on the
next line; the reported line is the one holding the surname. Line numbers refer to docs/lab/paper/manuscript.md at
the manifest pin (read with `git show <pin>:docs/lab/paper/manuscript.md`; the working file is used only when git
cannot supply it, with a note on stderr).
`cites --precise` (RP-735) is for a new reading: it leaves co-authors out, finds names without a year and marks
works with the same surname and year as unclear. The stored audit files were made with the plain matcher.
"""

from __future__ import annotations

import hashlib
import json
import string
import subprocess
import sys
import tempfile
import unicodedata
from collections import Counter
from pathlib import Path

PAPER = Path(__file__).resolve().parents[1]
ROOT = PAPER.parents[2]
MANIFEST = PAPER / "archive" / "reread-audit" / "manifest.json"
REGISTER = PAPER / "evidence-register.json"
MANUSCRIPT_REL = "docs/lab/paper/manuscript.md"
CLAIMS = [f"C{n:02d}" for n in range(1, 21)]
WINDOW = 40
SUFFIXES = {"jr", "jr.", "sr", "sr.", "ii", "iii", "iv"}
DIGITS = set(string.digits)
SMALL_LETTERS = set(string.ascii_lowercase)
LETTERS_AND_DIGITS = set(string.ascii_letters + string.digits)
NAME_CHARACTERS = SMALL_LETTERS | set("' -")  # characters of a co-author's name in a citation
MAX_QUOTE_WORDS = 25

DEFECT_FIELDS = {"identity", "locator", "finding", "entailment", "directness", "music_domain", "limitations",
                 "counterevidence", "manuscript", "reference", "full_text"}
FIX_KINDS = {"replace_text", "replace_locator", "uncount_via_review", "refetch"}
SEVERITY = {"minor": 1, "major": 2}
TOTAL_KEYS = ["links", "ok", "minor", "major", "hash_failed", "changes_counted", "manuscript_checks",
              "manuscript_non_ok"]


def out(text: str = "") -> None:
    sys.stdout.write(text + "\n")


def is_hex(text: str, length: int) -> bool:
    """True for a hash or commit id: exactly `length` characters, each 0-9 or a-f."""
    return len(text) == length and all(c in "0123456789abcdef" for c in text)


def is_date(text: str) -> bool:
    """True for a text shaped like 2026-12-04: three numbers of 4, 2 and 2 digits joined by dashes."""
    parts = text.split("-")
    return [len(p) for p in parts] == [4, 2, 2] and all(p.isdecimal() for p in parts)


def without_brackets(text: str) -> str:
    """Replace each bracketed part "( ... )" by a space; an opening bracket that is never closed stays."""
    start = text.find("(")
    end = text.find(")", start) if start >= 0 else -1
    if end < 0:
        return text
    return text[:start] + " " + without_brackets(text[end + 1:])


def whole_word_starts(text: str, word: str, word_characters: set) -> list[int]:
    """Where `word` stands on its own in `text`: no word character directly before or after it."""
    starts = []
    start = text.find(word)
    while start >= 0:
        end = start + len(word)
        alone = text[max(start - 1, 0):start] not in word_characters and text[end:end + 1] not in word_characters
        if alone:
            starts.append(start)
        start = text.find(word, end if alone else start + 1)
    return starts


def year_places(text: str, year: str) -> list[tuple[int, int]]:
    """(start, end) of the year in `text`, with an a or b suffix (2024a) included; not inside a longer number."""
    places = []
    for start in whole_word_starts(text, year, DIGITS):
        end = start + len(year)
        has_suffix = text[end:end + 1] in {"a", "b"} and text[end + 1:end + 2] not in DIGITS
        places.append((start, end + 1 if has_suffix else end))
    return places


def load_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def fold(text: str) -> str:
    """NFKD-fold to ASCII and lower-case; keeps one output char per kept input char."""
    decomposed = unicodedata.normalize("NFKD", text)
    return "".join(c for c in decomposed if not unicodedata.combining(c)).encode("ascii", "ignore").decode().lower()


def first_author_surname(authors: str) -> str:
    authors = (authors or "").strip()
    if ";" in authors:
        first = authors.split(";")[0].strip()
    elif "," in authors:
        head = authors.split(",", 1)[0].strip()
        # "Surname, Given" (head is one word) versus "Given Surname, Given Surname, ..."
        if " " not in head:
            return fold(head)
        first = head
    else:
        first = authors
    tokens = [t for t in without_brackets(first).split() if t.lower() not in SUFFIXES]
    return fold(tokens[-1]) if tokens else ""


def manifest() -> dict:
    return load_json(MANIFEST)


def claim_entries(man: dict, claim: str) -> list:
    return man.get(claim, [])


def pinned_manuscript(man: dict) -> list[str]:
    commit = man.get("_pin", {}).get("commit", "")
    if commit:
        try:
            proc = subprocess.run(["git", "-C", str(ROOT), "show", f"{commit}:{MANUSCRIPT_REL}"],
                                  capture_output=True, check=True)
            return proc.stdout.decode("utf-8").splitlines()
        except (OSError, subprocess.CalledProcessError, UnicodeDecodeError):
            pass
    sys.stderr.write("note: manuscript at the pin not available from git; using the working file\n")
    return (ROOT / MANUSCRIPT_REL).read_text(encoding="utf-8").splitlines()


def match_lines(lines: list[str], surname: str, year) -> list[dict]:
    if not surname or not year:
        return []
    folded = [fold(l) for l in lines]
    hits = []
    for i, text in enumerate(folded):
        nxt = folded[i + 1] if i + 1 < len(folded) else ""
        window = text + " " + nxt
        years = year_places(window, str(year))
        found = False
        for name_start in whole_word_starts(text, surname, SMALL_LETTERS):
            name_end = name_start + len(surname)
            for year_start, year_end in years:
                gap = year_start - name_end if year_start >= name_end else name_start - year_end
                if gap <= WINDOW:
                    found = True
                    break
            if found:
                break
        if found:
            hits.append({"line": i + 1, "text": lines[i]})
    return hits


# --- Precise matching (RP-735). `check` keeps match_lines above: the stored audit files were made with it. ---------

def short_name(title: str) -> str:
    """The system name in front of a colon, such as StruSpec in "StruSpec: ...", else an empty text."""
    name, colon, _ = (title or "").partition(":")
    name = name.strip()
    looks_like_name = len(name) > 3 and " " not in name and any(c.isupper() or c.isdigit() for c in name[1:])
    return name if colon and looks_like_name else ""


def reference_entry(line: str):
    """(first author's surname, year, entry text) of a line "- Authors (year). Title...", else None."""
    authors, bracket, rest = line[2:].partition("(")
    year, after_year = rest[:4], rest[4:]
    if after_year[:1] in SMALL_LETTERS:  # the a of 2024a
        after_year = after_year[1:]
    has_year = len(year) == 4 and year.isdecimal() and after_year.startswith(")")
    if not (line.startswith("- ") and authors and bracket and has_year):
        return None
    for separator in (",", " and ", " et al"):  # keep the first author only
        authors = authors.split(separator)[0]
    first = authors.split()
    return (fold(first[-1]), year, fold(line)) if first else None


def year_follows(text: str, place: int, year: str) -> bool:
    """True if the year comes next at `place`, after an optional comma, space and opening bracket (in that order)."""
    for skipped in (",", " ", "("):
        if text.startswith(skipped, place):
            place += 1
    return text.startswith(year, place) and text[place + len(year):][:1] not in DIGITS


def is_citation(text: str, start: int, surname: str, year: str) -> bool:
    """True if a citation with this first author and year starts at `start`, where the surname stands."""
    before = text[:start]
    if before[-1:] in SMALL_LETTERS or before.endswith("-"):
        return False  # inside a longer name
    for joiner in (" and ", " & "):
        if before.endswith(joiner) and before[:-len(joiner)][-1:] in SMALL_LETTERS:
            return False  # a co-author, as in "Other and Surname 2024"
    place = start + len(surname)
    if year_follows(text, place, year):  # "Surname 2024"
        return True
    if text.startswith(",", place):
        place += 1
    if text.startswith(" et al", place):  # "Surname et al. (2024)"
        place += len(" et al")
        return year_follows(text, place + 1 if text.startswith(".", place) else place, year)
    for joiner in (" and ", " & "):  # "Surname and Other 2024": try the year after each character of the other name
        if text.startswith(joiner, place):
            place += len(joiner)
            while text[place:place + 1] in NAME_CHARACTERS:
                place += 1
                if year_follows(text, place, year):
                    return True
    return False


def has_citation(line: str, next_line: str, surname: str, year: str) -> bool:
    """True if a citation starts on `line`; it may end on the next line."""
    both = line + " " + next_line
    return any(both.startswith(surname, start) and is_citation(both, start, surname, year)
               for start in range(len(line)))


def find_mentions(lines: list[str], entry: dict) -> list[dict]:
    """Lines that mention one work, each with a kind: reference (its list entry), citation (first author and year
    side by side), unclear (the same, but another listed work has that surname and year) or name (its name alone)."""
    surname, year = first_author_surname(entry.get("authors", "")), str(entry.get("year") or "")
    title_start = " ".join(fold(entry.get("title", "")).split()[:4])
    name = short_name(entry.get("title", ""))
    listed = [reference_entry(line) for line in lines]
    same_author_year = [e for e in listed if e and surname and e[:2] == (surname, year)]
    another_work = any(title_start not in e[2] for e in same_author_year)
    found = []
    for i, line in enumerate(lines):
        kind = ""
        if listed[i]:
            if listed[i] in same_author_year and title_start in listed[i][2]:
                kind = "reference"
        else:
            text = fold(line)
            next_text = fold(lines[i + 1]) if i + 1 < len(lines) else ""
            if surname and year and has_citation(text, next_text, surname, year):
                kind = "unclear" if another_work else "citation"
            elif name and whole_word_starts(line, name, LETTERS_AND_DIGITS):
                kind = "name"
        if kind:
            found.append({"line": i + 1, "kind": kind, "text": line})
    return found


def cmd_selftest(args: list[str]) -> int:
    """Planted lines, one per fault of RP-735."""
    spec = {"authors": "Wei Ding; Yi Wang", "year": 2026, "title": "StruSpec: Music Programs"}
    wang = {"authors": "Yi Wang; Bo Li", "year": 2026, "title": "Another Song Planner"}
    entry = "- Wei Ding and Yi Wang (2026). StruSpec: Music Programs. arXiv."
    cases = [
        ("citation", ["rules (Ding and Wang 2026)"], spec, ["citation"]),
        ("citation over two lines", ["as shown by Ding", "et al. (2026) before"], spec, ["citation"]),
        ("co-author in a citation", ["rules (Ding and Wang 2026)"], wang, []),
        ("co-author in another work's entry", [entry], wang, []),
        ("neighbour in a list of citations", ["rules (Wang 2013; Ding et al. 2026)"], wang, []),
        ("own entry", [entry], spec, ["reference"]),
        ("name alone", ["StruSpec writes programs"], spec, ["name"]),
        ("longer name", ["StruSpec2 writes programs"], spec, []),
        ("same surname and year, other work", ["(Ding 2026)", entry, "- Lu Ding (2026). Drums. arXiv."], spec,
         ["unclear", "reference"]),
    ]
    failed = 0
    for label, lines, work, want in cases:
        got = [m["kind"] for m in find_mentions(lines, work)]
        failed += got != want
        out(f"{'PASS' if got == want else 'FAIL'} {label}: {got}")
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder) / "source.pdf"
        digest = hashlib.sha256(b"abc").hexdigest()
        for label, content, want in [("source file unchanged", b"abc", (False, 1, 0)), ("source file changed", b"abd", (True, 1, 0)),
                                     ("source file missing", None, (False, 0, 1))]:
            source.unlink(missing_ok=True)
            if content is not None:
                source.write_bytes(content)
            chk = Checker({}, [])
            problem = chk.source_problem({"work_key": "w", "pdf": str(source), "sha256_actual": digest})
            got = (bool(problem), chk.hashed, len(chk.not_hashed))
            failed += got != want
            out(f"{'PASS' if got == want else 'FAIL'} {label}: {got}")
    return 1 if failed else 0


def cites_for_claim(man: dict, claim: str, lines: list[str]) -> dict:
    result = {}
    for e in sorted(claim_entries(man, claim), key=lambda x: x["work_key"]):
        if e["work_key"] in result:
            continue
        result[e["work_key"]] = match_lines(lines, first_author_surname(e.get("authors", "")), e.get("year"))
    return result


def cmd_cites(args: list[str]) -> int:
    precise = args[1:] == ["--precise"]
    if not args or args[0] not in CLAIMS or (len(args) > 1 and not precise):
        sys.stderr.write("usage: cites CXX (C01..C20) [--precise]\n")
        return 2
    man = manifest()
    lines = pinned_manuscript(man)
    if precise:
        res = {e["work_key"]: find_mentions(lines, e) for e in claim_entries(man, args[0])}
    else:
        res = cites_for_claim(man, args[0], lines)
    out(json.dumps(res, indent=2, sort_keys=True, ensure_ascii=False))
    return 0


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def _s(v) -> str:
    return v if isinstance(v, str) else ""


class Checker:
    def __init__(self, man: dict, lines: list[str]):
        self.man = man
        self.lines = lines
        self.violations: list[tuple] = []
        self._cites: dict = {}
        self._hash_cache: dict = {}
        self.hashed = 0
        self.not_hashed: list[str] = []  # links whose source file is missing

    def v(self, claim: str, key: str, rule: str, msg: str) -> None:
        self.violations.append((claim, key or "-", rule, msg))

    def cites(self, claim: str) -> dict:
        if claim not in self._cites:
            self._cites[claim] = cites_for_claim(self.man, claim, self.lines)
        return self._cites[claim]

    def actual_hash(self, pdf: str) -> str | None:
        if pdf not in self._hash_cache:
            p = Path(pdf)
            self._hash_cache[pdf] = sha256_file(p) if p.is_file() else None
        return self._hash_cache[pdf]

    def source_problem(self, link: dict) -> str:
        """Hash the source file again; a file that isn't there is remembered by name and never counts as checked."""
        pdf = link.get("pdf")
        real = self.actual_hash(pdf) if isinstance(pdf, str) and pdf else None
        if real is None:
            self.not_hashed.append(f"{link.get('work_key')}: {pdf}")
            return ""
        self.hashed += 1
        if _s(link.get("sha256_actual")) and real != link["sha256_actual"]:
            return "sha256_actual differs from the digest recomputed from the pdf file"
        return ""

    def schema_link(self, c: str, k: str, link: dict) -> None:
        def need(obj, field, kind, where):
            if not isinstance(obj, dict) or field not in obj:
                self.v(c, k, "schema", f"{where}.{field} missing")
                return False
            if kind is not None and not isinstance(obj[field], kind):
                self.v(c, k, "schema", f"{where}.{field} has wrong type")
                return False
            return True

        def enum(obj, field, allowed, where):
            if isinstance(obj, dict) and field in obj and obj[field] not in allowed:
                self.v(c, k, "schema", f"{where}.{field}={obj[field]!r} not in {sorted(map(str, allowed))}")

        for f, kind in [("reason", str), ("work_key", str), ("pdf", str), ("sha256_expected", str),
                        ("sha256_actual", str), ("hash_ok", bool), ("text_method", str), ("identity", dict),
                        ("locator", dict), ("numbers", list), ("quotes", list), ("entailment", dict),
                        ("directness", dict), ("music_domain", dict), ("manuscript", list), ("not_cited", bool),
                        ("reference_entry", dict), ("defects", list), ("verdict", str), ("changes_counted", bool)]:
            need(link, f, kind, "link")
        enum(link, "text_method", {"pdftotext", "page_images", "xml_text", "html_text", "docx_text", "markdown_text", "none"}, "link")
        enum(link, "verdict", {"ok", "minor", "major"}, "link")
        for sub in ("identity", "entailment"):
            if isinstance(link.get(sub), dict):
                need(link[sub], "result", str, sub)
                need(link[sub], "note", str, sub)
                enum(link[sub], "result", {"ok", "defect"}, sub)
        loc = link.get("locator")
        if isinstance(loc, dict):
            for f in ("result", "pages", "note"):
                need(loc, f, str, "locator")
            enum(loc, "result", {"ok", "off_by_one", "missing"}, "locator")
        d = link.get("directness")
        if isinstance(d, dict):
            for f in ("recorded", "result", "note"):
                need(d, f, str, "directness")
            enum(d, "result", {"ok", "defect"}, "directness")
        md = link.get("music_domain")
        if isinstance(md, dict):
            need(md, "recorded", bool, "music_domain")
            need(md, "result", str, "music_domain")
            need(md, "note", str, "music_domain")
            enum(md, "result", {"ok", "defect"}, "music_domain")
        for i, n in enumerate(link.get("numbers") or []):
            w = f"numbers[{i}]"
            for f, kind in [("field", str), ("value", str), ("found", bool), ("page", str), ("note", str)]:
                need(n, f, kind, w)
            enum(n, "field", {"finding", "entailment", "limitations", "counterevidence"}, w)
        for i, q in enumerate(link.get("quotes") or []):
            w = f"quotes[{i}]"
            for f, kind in [("field", str), ("text", str), ("found", bool), ("page", str)]:
                need(q, f, kind, w)
            enum(q, "field", {"finding", "entailment", "limitations", "counterevidence"}, w)
            if isinstance(q, dict) and len(_s(q.get("text")).split()) > MAX_QUOTE_WORDS:
                self.v(c, k, "schema", f"{w}.text longer than {MAX_QUOTE_WORDS} words (FR-017)")
        for i, m in enumerate(link.get("manuscript") or []):
            w = f"manuscript[{i}]"
            for f, kind in [("line", int), ("sentence", str), ("verdict", str), ("note", str), ("fix", str)]:
                need(m, f, kind, w)
            enum(m, "verdict", {"ok", "minor", "major", "false_match"}, w)
        ref = link.get("reference_entry")
        if isinstance(ref, dict):
            if "line" not in ref or not (ref["line"] is None or isinstance(ref["line"], int)):
                self.v(c, k, "schema", "reference_entry.line must be an integer or null")
            need(ref, "result", str, "reference_entry")
            need(ref, "note", str, "reference_entry")
            enum(ref, "result", {"ok", "defect", "absent"}, "reference_entry")
        for i, d in enumerate(link.get("defects") or []):
            w = f"defects[{i}]"
            for f, kind in [("n", int), ("field", str), ("severity", str), ("current", str), ("problem", str),
                            ("fix", str), ("fix_kind", str), ("changes_counted", bool)]:
                need(d, f, kind, w)
            if isinstance(d, dict):
                if "line" not in d or not (d["line"] is None or isinstance(d["line"], int)):
                    self.v(c, k, "schema", f"{w}.line must be an integer or null")
                if d.get("n") != i + 1:
                    self.v(c, k, "schema", f"{w}.n should be {i + 1}")
            enum(d, "field", DEFECT_FIELDS, w)
            enum(d, "severity", set(SEVERITY), w)
            enum(d, "fix_kind", FIX_KINDS, w)

    def check_file(self, claim: str, path: Path) -> list:
        """Validate one reread file; return its (reason, lower work_key) pairs for coverage."""
        c = claim
        try:
            data = load_json(path)
        except (OSError, ValueError) as exc:
            self.v(c, "-", "schema", f"cannot parse {path.name}: {exc}")
            return []
        if not isinstance(data, dict):
            self.v(c, "-", "schema", "top level is not an object")
            return []
        for f, kind in [("claim", str), ("reader", str), ("date", str), ("pin", dict), ("links", list),
                        ("totals", dict), ("engineering_opportunities", list)]:
            if not isinstance(data.get(f), kind):
                self.v(c, "-", "schema", f"{f} missing or wrong type")
        if isinstance(data.get("date"), str) and not is_date(data["date"]):
            self.v(c, "-", "schema", "date is not YYYY-MM-DD")
        # Rule 10
        if data.get("claim") != claim:
            self.v(c, "-", "R10", f"claim {data.get('claim')!r} does not match file name {path.name}")
        if data.get("reader") != f"reread-{claim}":
            self.v(c, "-", "R10", f"reader {data.get('reader')!r} is not 'reread-{claim}'")
        pin = self.man.get("_pin", {})
        dpin = data.get("pin") if isinstance(data.get("pin"), dict) else {}
        if dpin.get("commit") != pin.get("commit") or dpin.get("register_sha256") != pin.get("register_sha256"):
            self.v(c, "-", "R10", "pin does not equal the manifest _pin commit and register_sha256")

        links = [l for l in (data.get("links") or []) if isinstance(l, dict)]
        if len(links) != len(data.get("links") or []):
            self.v(c, "-", "schema", "links holds a non-object item")
        expected = {(e["reason"], e["work_key"].lower()): e for e in claim_entries(self.man, claim)}
        seen = Counter((_s(l.get("reason")), _s(l.get("work_key")).lower()) for l in links)
        # Rule 1
        for pair in sorted(expected):
            if seen[pair] == 0:
                self.v(c, expected[pair]["work_key"], "R1", f"manifest link {pair[0]} missing from links")
        for pair, n in sorted(seen.items()):
            if n > 1:
                self.v(c, pair[1], "R1", f"link {pair[0]} appears {n} times")
            if pair not in expected:
                self.v(c, pair[1], "R1", f"link {pair[0]} is not a counted manifest link of {claim}")

        cites = self.cites(claim)
        cites_lower = {wk.lower(): v for wk, v in cites.items()}
        tot = Counter()
        for link in links:
            k = _s(link.get("work_key")) or "-"
            self.schema_link(c, k, link)
            m = expected.get((_s(link.get("reason")), k.lower()))
            defects = [d for d in (link.get("defects") or []) if isinstance(d, dict)]
            # Rule 2
            if m is not None:
                if link.get("sha256_expected") != m["sha256"]:
                    self.v(c, k, "R2", "sha256_expected differs from the manifest sha256")
                if link.get("pdf") != m["pdf"]:
                    self.v(c, k, "R2", "pdf differs from the manifest pdf path")
            exp_h, act_h = _s(link.get("sha256_expected")), _s(link.get("sha256_actual"))
            if act_h and not is_hex(act_h, 64):
                self.v(c, k, "R2", "sha256_actual is not 64 lower-case hex digits")
            if link.get("hash_ok") is not (bool(act_h) and act_h == exp_h):
                self.v(c, k, "R2", "hash_ok must be true iff sha256_actual == sha256_expected")
            problem = self.source_problem(link)
            if problem:
                self.v(c, k, "R2", problem)
            # Rule 3
            sev = max((SEVERITY.get(d.get("severity"), 0) for d in defects), default=0)
            want = "ok" if not defects else ("major" if sev == 2 else "minor")
            if link.get("verdict") != want:
                self.v(c, k, "R3", f"verdict {link.get('verdict')!r} should be {want!r} from the defects")
            # Rule 4
            any_cc = any(d.get("changes_counted") is True for d in defects)
            if link.get("changes_counted") is not any_cc:
                self.v(c, k, "R4", "changes_counted must equal any defect's changes_counted")
            for d in defects:
                if d.get("changes_counted") is True and d.get("severity") != "major":
                    self.v(c, k, "R4", f"defect {d.get('n')} changes_counted but is not major")
            # Rule 5
            for d in defects:
                for f in ("current", "problem", "fix"):
                    if not _s(d.get(f)).strip():
                        self.v(c, k, "R5", f"defect {d.get('n')} has empty {f}")
            # Rule 6
            if link.get("hash_ok") is False and not any(
                    d.get("field") == "full_text" and d.get("severity") == "major" for d in defects):
                self.v(c, k, "R6", "hash_ok false without a major full_text defect")
            # Rule 7
            checks = [x for x in (link.get("manuscript") or []) if isinstance(x, dict)]
            ms_defect_lines = {d.get("line") for d in defects if d.get("field") == "manuscript"}
            for x in checks:
                if x.get("verdict") in ("minor", "major"):
                    if not _s(x.get("fix")).strip():
                        self.v(c, k, "R7", f"manuscript line {x.get('line')} is {x.get('verdict')} without a fix")
                    if x.get("line") not in ms_defect_lines:
                        self.v(c, k, "R7", f"manuscript line {x.get('line')} has no manuscript defect with that line")
            check_lines = {x.get("line") for x in checks}
            for hit in cites_lower.get(k.lower(), []):
                if hit["line"] not in check_lines:
                    self.v(c, k, "R7", f"cites line {hit['line']} not in manuscript checks")
            cited = any(x.get("verdict") != "false_match" for x in checks)
            if link.get("not_cited") is not (not cited):
                self.v(c, k, "R7", "not_cited must be true iff no manuscript check other than false_match")
            # totals
            tot["links"] += 1
            if link.get("verdict") in ("ok", "minor", "major"):
                tot[link["verdict"]] += 1
            tot["hash_failed"] += link.get("hash_ok") is False
            tot["changes_counted"] += link.get("changes_counted") is True
            tot["manuscript_checks"] += len(checks)
            tot["manuscript_non_ok"] += sum(x.get("verdict") in ("minor", "major") for x in checks)
        # Rule 8
        totals = data.get("totals") if isinstance(data.get("totals"), dict) else {}
        for key in TOTAL_KEYS:
            if totals.get(key) != tot[key]:
                self.v(c, "-", "R8", f"totals.{key}={totals.get(key)!r} should be {tot[key]}")
        # Rule 9
        opps = data.get("engineering_opportunities")
        if isinstance(opps, list):
            if len(opps) > 3:
                self.v(c, "-", "R9", f"{len(opps)} engineering opportunities (at most 3)")
            for i, o in enumerate(opps):
                if not isinstance(o, dict):
                    self.v(c, "-", "R9", f"opportunity {i + 1} is not an object")
                    continue
                for f in ("title", "gap", "proposal"):
                    if not _s(o.get(f)).strip():
                        self.v(c, "-", "R9", f"opportunity {i + 1} has empty {f}")
                srcs = o.get("sources")
                good = [s for s in srcs if isinstance(s, dict) and _s(s.get("work_key")).strip()
                        and _s(s.get("locator")).strip()] if isinstance(srcs, list) else []
                if not good or len(good) != len(srcs):
                    self.v(c, "-", "R9", f"opportunity {i + 1} needs >= 1 source, each with work_key and locator")
        return [p for p in seen.elements()]


def parse_opts(args: list[str]) -> tuple[list[str], set, Path]:
    flags, rest, audit_dir = set(), [], PAPER / "archive" / "reread-audit"
    it = iter(args)
    for a in it:
        if a == "--audit-dir":
            audit_dir = Path(next(it, "."))
        elif a.startswith("--"):
            flags.add(a)
        else:
            rest.append(a)
    return rest, flags, audit_dir


def present_files(audit_dir: Path, claims: list[str]) -> dict:
    return {c: audit_dir / f"reread-{c}.json" for c in claims if (audit_dir / f"reread-{c}.json").is_file()}


def cmd_check(args: list[str]) -> int:
    names, flags, audit_dir = parse_opts(args)
    bad = [n for n in names if n not in CLAIMS]
    if bad or flags - {"--complete"}:
        sys.stderr.write("usage: check [CXX ...] [--complete] [--audit-dir DIR]\n")
        return 2
    man = manifest()
    chk = Checker(man, pinned_manuscript(man))
    targets = sorted(set(names)) if names else CLAIMS
    files = present_files(audit_dir, targets)
    for c in targets:
        if names and c not in files:
            chk.v(c, "-", "R10", f"file reread-{c}.json not found in {audit_dir}")
    pairs = Counter()
    for c in sorted(files):
        for p in chk.check_file(c, files[c]):
            pairs[(c,) + p] += 1
    counted = [(c, e["reason"], e["work_key"].lower()) for c in CLAIMS for e in claim_entries(man, c)]
    cset = set(counted)
    covered = sum(1 for p in cset if pairs[p] == 1)
    missing = sum(1 for p in cset if pairs[p] == 0)
    duplicated = sum(1 for p in cset if pairs[p] > 1)
    extra = sum(n for p, n in pairs.items() if p not in cset)
    for claim, key, rule, msg in sorted(chk.violations):
        out(f"{claim} {key} {rule}: {msg}")
    all_files = present_files(audit_dir, CLAIMS)
    out(f"covered={covered}/{len(counted)} missing={missing} duplicated={duplicated} extra={extra} "
        f"files={len(all_files)}/20")
    for name in chk.not_hashed:
        out(f"source file missing, not checked: {name}")
    out(f"source files hashed again={chk.hashed} missing={len(chk.not_hashed)}")
    failed = bool(chk.violations)
    if "--complete" in flags and (len(all_files) != 20 or covered != len(counted) or duplicated or extra or chk.not_hashed):
        failed = True
    return 1 if failed else 0


def cmd_counts(args: list[str]) -> int:
    names, flags, audit_dir = parse_opts(args)
    if names or flags - {"--markdown"}:
        sys.stderr.write("usage: counts [--markdown] [--audit-dir DIR]\n")
        return 2
    keys = ["links", "ok", "minor", "major", "hash_failed", "changes_counted", "manuscript_non_ok"]
    table = {}
    for c, path in sorted(present_files(audit_dir, CLAIMS).items()):
        try:
            data = load_json(path)
        except (OSError, ValueError):
            continue
        row = Counter()
        for l in data.get("links") or []:
            if not isinstance(l, dict):
                continue
            row["links"] += 1
            if l.get("verdict") in ("ok", "minor", "major"):
                row[l["verdict"]] += 1
            row["hash_failed"] += l.get("hash_ok") is False
            row["changes_counted"] += l.get("changes_counted") is True
            row["manuscript_non_ok"] += sum(isinstance(x, dict) and x.get("verdict") in ("minor", "major")
                                            for x in l.get("manuscript") or [])
        table[c] = {k: row[k] for k in keys}
    total = {k: sum(r[k] for r in table.values()) for k in keys}
    if "--markdown" in flags:
        out("| Claim | " + " | ".join(keys) + " |")
        out("|---|" + "---:|" * len(keys))
        for c in sorted(table):
            out(f"| {c} | " + " | ".join(str(table[c][k]) for k in keys) + " |")
        out("| **Total** | " + " | ".join(f"**{total[k]}**" for k in keys) + " |")
    else:
        out(json.dumps({"claims": table, "total": total}, indent=2, sort_keys=True))
    return 0


def cmd_pin_check(args: list[str]) -> int:
    if args:
        sys.stderr.write("usage: pin-check\n")
        return 2
    man = manifest()
    pin = man.get("_pin", {})
    reg = load_json(REGISTER)
    reg_pairs = Counter((l["claim"], l["reason"], l["work_key"].lower()) for l in reg.get("links", [])
                        if l.get("counted") is True)
    man_pairs = Counter((c, e["reason"], e["work_key"].lower()) for c in CLAIMS for e in claim_entries(man, c))
    digest = sha256_file(REGISTER)
    ok = True
    for p in sorted((reg_pairs - man_pairs).elements()):
        out(f"{p[0]} {p[2]} pin: counted in register but not in manifest ({p[1]})")
        ok = False
    for p in sorted((man_pairs - reg_pairs).elements()):
        out(f"{p[0]} {p[2]} pin: in manifest but not counted in register ({p[1]})")
        ok = False
    n_man = sum(man_pairs.values())
    if pin.get("counted_links") != n_man:
        out(f"- - pin: _pin.counted_links={pin.get('counted_links')!r} but the manifest lists {n_man}")
        ok = False
    for key, length in (("commit", 40), ("register_sha256", 64)):
        if not isinstance(pin.get(key), str) or not is_hex(pin[key], length):
            out(f"- - pin: _pin.{key} missing or malformed")
            ok = False
    drift = digest != pin.get("register_sha256")
    if drift:
        out(f"- - pin: drift: evidence-register.json sha256 {digest} differs from _pin.register_sha256")
        ok = False
    not_ok = sum(1 for c in CLAIMS for e in claim_entries(man, c) if not (e.get("pdf_exists") and e.get("sha_ok")))
    out(f"counted_register={sum(reg_pairs.values())} manifest={n_man} pairs_equal="
        f"{str(reg_pairs == man_pairs).lower()} drift={str(drift).lower()} entries_not_ok={not_ok} "
        f"commit={pin.get('commit')}")
    return 0 if ok else 1


def main(argv: list[str]) -> int:
    try:
        sys.stdout.reconfigure(encoding="utf-8", newline="\n")
    except (AttributeError, ValueError):
        pass
    commands = {"cites": cmd_cites, "check": cmd_check, "counts": cmd_counts, "pin-check": cmd_pin_check,
                "selftest": cmd_selftest}
    if not argv or argv[0] not in commands:
        sys.stderr.write("usage: reread_audit.py {cites CXX [--precise] | check [CXX ...] [--complete] | counts [--markdown] "
                         "| pin-check | selftest}\n")
        return 2
    return commands[argv[0]](argv[1:])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
