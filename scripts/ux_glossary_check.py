#!/usr/bin/env python3
"""MG-310: glossary and label-consistency checker for docs/lab/engineering/rounds/round3/ux.

Usage: python -I scripts/ux_glossary_check.py [--root DIR]
Parses docs/lab/engineering/rounds/round3/ux/glossary.md (terms with Label/Definition/Not/Avoid/Related, Today's labels, Relationships,
Sample workflows) and scans label contexts of every docs/lab/engineering/rounds/round3/ux/*.md for avoided words. The glossary's Avoid
fields are the single source of avoided words. Exit 0 ok, 1 defects ('ERROR <class> <where>: <reason>'), 2 unreadable.
No network.
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REQUIRED = ["Song", "Draft", "Accepted", "Version", "Branch", "Alternative", "Proposal", "Candidate", "Role",
            "Provider", "Session", "Task", "Revision", "Saved", "Saving", "Not saved", "Save failed"]
SUPPORTING = ["Lock", "Uncertain"]
FIELDS = ["Label", "Definition", "Not", "Avoid", "Related"]
MAX_DEF_WORDS = 40
MIN_WORKFLOWS = 6
MIN_WORKFLOW_TERMS = 3
CODE = re.compile(r"`[^`]*`")
QUOTE = re.compile(r'"([^"\n]+)"')
BOLD = re.compile(r"\*\*([^*]+)\*\*")
LABEL_HEADERS = {"Labels", "Label", "States shown", "Studio 2.0 label"}


def sections(text, level):
    """Split text into (heading, body, first_line_no) for headings of exactly `level` hashes."""
    out, cur, start, body = [], None, 0, []
    pat = re.compile(r"^" + "#" * level + r" (?!#)(.+)$")
    for n, line in enumerate(text.splitlines(), 1):
        m = pat.match(line)
        if m:
            if cur is not None:
                out.append((cur, "\n".join(body), start))
            cur, start, body = m.group(1).strip(), n, []
        elif cur is not None:
            if level > 2 and re.match(r"^#{1,%d} (?!#)" % (level - 1), line):
                out.append((cur, "\n".join(body), start))
                cur, body = None, []
            else:
                body.append(line)
    if cur is not None:
        out.append((cur, "\n".join(body), start))
    return out


def phrase_re(phrase):
    return re.compile(r"(?<![A-Za-z0-9])" + re.escape(phrase) + r"(?![A-Za-z0-9])", re.I)


def parse_glossary(text):
    errs, terms = [], {}
    top = {h: (b, s) for h, b, s in sections(text, 2)}
    tbody = top.get("Terms")
    if tbody is None:
        return {}, ["ERROR term glossary: missing '## Terms' section"], top
    for head, body, line in sections("## Terms\n" + tbody[0], 3):
        f = {}
        for m in re.finditer(r"^- (Label|Definition|Not|Avoid|Related):\s*(.*)$", body, flags=re.M):
            f[m.group(1)] = m.group(2).strip()
        f["_line"] = tbody[1] + line
        terms[head] = f
    for t in REQUIRED + SUPPORTING:
        if t not in terms:
            errs.append(f"ERROR term {t}: not defined in '## Terms'")
            continue
        for k in FIELDS:
            if not terms[t].get(k):
                errs.append(f"ERROR term {t}: missing field '{k}'")
    for t in terms:
        if t not in REQUIRED + SUPPORTING:
            errs.append(f"ERROR term {t}: not a required or supporting term")
    return terms, errs, top


def avoided(terms):
    out = []
    for t, f in terms.items():
        for w in (f.get("Avoid") or "").split(","):
            w = w.strip().strip(".")
            if w and w.lower() != "none":
                out.append((w, t, phrase_re(w)))
    return out


def find_avoided(text, avoid):
    text = CODE.sub("", text)
    return [(w, t) for w, t, rx in avoid if rx.search(text)]


def check_terms(terms, avoid):
    errs = []
    names = {t.lower() for t in terms} | {(f.get("Label") or "").lower() for f in terms.values()}
    for t, f in terms.items():
        d = f.get("Definition") or ""
        n = len(re.findall(r"[A-Za-z0-9'-]+", d))
        if n > MAX_DEF_WORDS:
            errs.append(f"ERROR length {t}: definition has {n} words (max {MAX_DEF_WORDS})")
        for w, owner in find_avoided(d, avoid):
            errs.append(f"ERROR jargon {t}: definition uses avoided word '{w}' (use '{owner}')")
        for r in (f.get("Related") or "").split(","):
            r = r.strip().strip(".")
            if r and r.lower() not in names:
                errs.append(f"ERROR related {t}: '{r}' is not a glossary term")
    return errs


def check_mapping(top, terms):
    errs = []
    sec = top.get("Today's labels")
    if sec is None:
        return ["ERROR mapping glossary: missing '## Today's labels' section"]
    labels = [(f.get("Label") or t).lower() for t, f in terms.items()] + [t.lower() for t in terms]
    rows = 0
    for n, line in enumerate(sec[0].splitlines(), sec[1] + 1):
        cells = [c.strip() for c in line.strip().strip("|").split("|")] if line.strip().startswith("|") else []
        if len(cells) != 3 or cells[0] in ("Today's label",) or set(cells[0]) <= {"-", ":"}:
            continue
        rows += 1
        new = cells[1].lower()
        if "(unchanged)" not in new and not any(phrase_re(lb).search(new) for lb in labels if lb):
            errs.append(f"ERROR mapping glossary.md:{n}: '{cells[1]}' contains no glossary label (or '(unchanged)')")
        if not cells[2]:
            errs.append(f"ERROR mapping glossary.md:{n}: missing reason")
    if rows == 0:
        errs.append("ERROR mapping glossary: no rows in '## Today's labels'")
    return errs


def check_relationships(top):
    sec = top.get("Relationships")
    if sec is None:
        return ["ERROR term glossary: missing '## Relationships' section"]
    return [f"ERROR term {t}: not mentioned in '## Relationships'" for t in REQUIRED
            if not phrase_re(t).search(sec[0]) and not phrase_re(t + "s").search(sec[0])]


def check_workflows(top, terms, avoid):
    errs = []
    sec = top.get("Sample workflows")
    if sec is None:
        return ["ERROR workflow glossary: missing '## Sample workflows' section"], 0
    flows = [(h, b) for h, b, _ in sections("## x\n" + sec[0], 4) if h.lower().startswith("workflow")]
    if len(flows) < MIN_WORKFLOWS:
        errs.append(f"ERROR workflow glossary: {len(flows)} workflows, at least {MIN_WORKFLOWS} required")
    names = {t.lower() for t in terms} | {(f.get("Label") or "").lower() for f in terms.values()}
    for h, b in flows:
        used = set()
        for m in BOLD.finditer(b):
            w = m.group(1).strip().lower()
            base = w[:-1] if w.endswith("s") and w[:-1] in names else w
            if base not in names:
                errs.append(f"ERROR workflow {h}: bold '{m.group(1)}' is not a glossary term")
            else:
                used.add(base)
        if len(used) < MIN_WORKFLOW_TERMS:
            errs.append(f"ERROR workflow {h}: uses {len(used)} glossary terms in bold, at least {MIN_WORKFLOW_TERMS} required")
        for w, owner in find_avoided(h + "\n" + b, avoid):
            errs.append(f"ERROR workflow {h}: avoided word '{w}' (use '{owner}')")
    return errs, len(flows)


def label_contexts(path, text):
    """Yield (line_no, snippet) for every label context of a docs/lab/engineering/rounds/round3/ux file."""
    is_map = path.name == "capability-map.md"
    is_gloss = path.name == "glossary.md"
    in_today = False
    label_cols = []  # indices of label columns in the current table (FR-005)
    for n, line in enumerate(text.splitlines(), 1):
        s = line.strip()
        if s.startswith("## "):
            in_today = is_gloss and s == "## Today's labels"
        if s.startswith("|"):
            cells = [c.strip() for c in CODE.sub("", s).strip("|").split("|")]
            if any(c in LABEL_HEADERS for c in cells):
                label_cols = [i for i, c in enumerate(cells) if c in LABEL_HEADERS]
            elif not set(s) <= set("|-: "):
                for i in label_cols:
                    if i < len(cells):
                        yield n, cells[i]
        else:
            label_cols = []
        if s.startswith("Today:") or s.startswith("- Avoid:") or s.startswith("- Not:"):
            continue
        clean = CODE.sub("", line)
        if in_today and s.startswith("|"):
            cells = clean.strip().strip("|").split("|")
            clean = "|".join(cells[1:])  # first column is today's label (exempt)
        for m in QUOTE.finditer(clean):
            yield n, m.group(1)
        if is_map and s.startswith("| `"):
            cells = [c.strip() for c in s.strip("|").split("|")]
            if len(cells) >= 6:
                yield n, cells[5]


def scan_labels(ux_dir, avoid):
    errs, files = [], 0
    for p in sorted(Path(ux_dir).glob("*.md")):
        files += 1
        for n, snippet in label_contexts(p, p.read_text(encoding="utf-8")):
            for w, owner in find_avoided(snippet, avoid):
                errs.append(f"ERROR label {p.name}:{n}: avoided word '{w}' in label \"{snippet}\" (use '{owner}')")
    return errs, files


def check(root):
    ux = Path(root) / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
    text = (ux / "glossary.md").read_text(encoding="utf-8")
    terms, errs, top = parse_glossary(text)
    avoid = avoided(terms)
    errs += check_terms(terms, avoid)
    errs += check_mapping(top, terms)
    errs += check_relationships(top)
    werrs, nflows = check_workflows(top, terms, avoid)
    errs += werrs
    lerrs, files = scan_labels(ux, avoid)
    errs += lerrs
    have = sum(1 for t in REQUIRED if t in terms)
    return errs, have, nflows, files


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args(argv)
    try:
        errs, have, nflows, files = check(a.root)
    except OSError as e:
        print(f"ERROR cannot read glossary: {e}")
        return 2
    for e in errs:
        print(e)
    print(f"glossary: {have}/{len(REQUIRED)} terms, {nflows} workflows, {files} files scanned, {len(errs)} defects")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
