"""MG-661 (R6-049) governance.r6_style_band_sources.

Checks the frozen human-reference band file docs/lab/engineering/rounds/round6/style-bands-sources.json against the
verified paper literature records (docs/lab/paper/lit/C13.json, C15.json, C16.json), the metric registry
(docs/metrics/metric-registry.json) and the built-in C++ table (src/analysis/metric_style.cpp):

- every listed source key exists in the lit records and keys are unique; a band's source must still carry the same
  finding (quote) and locator as its lit record (strict); for literature-only sources, quote or locator drift and lit
  links with numbers added after the freeze are printed as WARN lines, not failures (the list is a dated snapshot and
  the lit records are research-owned; re-copy the snapshot when a WARN appears);
- mapping rows name listed sources and registered metric ids (or none);
- every band cites a listed source, has a mapping row with definition_match true, quoted_low/quoted_high occur in the
  source quote and low/high equal the quoted value divided by scale; statuses agree with the bands;
- the C++ table lists the same source keys and mapping rows and the same number of bands.

A self-test first applies the checks to mutated in-memory copies (changed band number, unlisted source, band on a
mismatched mapping row, missing lit link) and requires each to be detected. Offline; run with python -I.
"""
import copy
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
FROZEN = ROOT / "docs/lab/engineering/rounds/round6/style-bands-sources.json"
LIT = [ROOT / f"docs/lab/paper/lit/{c}.json" for c in ("C13", "C15", "C16")]
REGISTRY = ROOT / "docs/metrics/metric-registry.json"
CPP = ROOT / "src/analysis/metric_style.cpp"
SCHEMA = "mg.style_bands_sources.v1"
LIT_ONLY = "literature-only, not transcribed"


def load_lit():
    links = {}
    for p in LIT:
        d = json.loads(p.read_text(encoding="utf-8"))
        for r in d["reasons"]:
            for link in r.get("links", []):
                links[r["id"] + ":" + link["work_key"]] = link
    return links


def number(text):
    return float(text.replace(",", ""))


def problems(doc, lit, metric_ids, cpp_text, warnings=None):
    out = []
    warn = warnings if warnings is not None else []
    banded_keys = {b.get("source_key") for b in doc.get("bands", [])}
    if doc.get("schema") != SCHEMA:
        out.append("schema is not " + SCHEMA)
    sources = doc.get("sources", [])
    keys = [s.get("source_key", "") for s in sources]
    if len(keys) != len(set(keys)):
        out.append("duplicate source keys")
    for s in sources:
        k = s.get("source_key", "")
        link = lit.get(k)
        if link is None:
            out.append(f"source {k}: no such link in the lit records")
            continue
        sink = out if k in banded_keys else warn
        if s.get("quote") != link.get("finding"):
            sink.append(f"source {k}: quote differs from the lit finding")
        if s.get("locator") != link.get("locator"):
            sink.append(f"source {k}: locator differs from the lit record")
        if s.get("status") not in ("band", LIT_ONLY):
            out.append(f"source {k}: bad status {s.get('status')!r}")
    for k, link in lit.items():
        if re.search(r"\d", link.get("finding", "")) and k not in keys:
            warn.append(f"lit link {k} quotes numbers but is not listed (added after the freeze)")
    mapping = doc.get("mapping", [])
    for m in mapping:
        if m.get("source_key") not in keys:
            out.append(f"mapping row {m.get('measure')!r}: source {m.get('source_key')} not listed")
        mid = m.get("metric_id")
        if mid is not None and mid not in metric_ids:
            out.append(f"mapping row {m.get('measure')!r}: metric {mid} not registered")
        if not m.get("reason"):
            out.append(f"mapping row {m.get('measure')!r}: no reason")
    banded = set()
    seen = set()
    by_key = {s.get("source_key"): s for s in sources}
    for b in doc.get("bands", []):
        name = f"band {b.get('style')}/{b.get('metric_id')}"
        k = b.get("source_key", "")
        if not k or not b.get("measure") or not b.get("locator") or not b.get("quote"):
            out.append(name + ": missing citation")
            continue
        if k not in by_key:
            out.append(name + f": source {k} not listed")
            continue
        rows = [m for m in mapping if m.get("source_key") == k and m.get("measure") == b.get("measure") and m.get("metric_id") == b.get("metric_id")]
        if not rows:
            out.append(name + ": unmapped measure")
        elif not rows[0].get("definition_match"):
            out.append(name + ": mismatched measure definition")
        quote = by_key[k].get("quote", "")
        if b.get("quote") != quote:
            out.append(name + ": quote differs from the source quote")
        scale = b.get("scale", 1)
        for bound in ("low", "high"):
            q = str(b.get("quoted_" + bound, ""))
            if not q or q not in quote:
                out.append(name + f": quoted_{bound} {q!r} not in the source quote")
                continue
            try:
                if abs(number(q) / scale - float(b.get(bound))) > 1e-9:
                    out.append(name + f": {bound} {b.get(bound)} != {q} / {scale}")
            except (ValueError, TypeError, ZeroDivisionError):
                out.append(name + f": quoted_{bound} {q!r} is not a number")
        if (b.get("style"), b.get("metric_id")) in seen:
            out.append(name + ": duplicate")
        seen.add((b.get("style"), b.get("metric_id")))
        banded.add(k)
    for s in sources:
        if (s.get("status") == "band") != (s.get("source_key") in banded):
            out.append(f"source {s.get('source_key')}: status {s.get('status')!r} disagrees with the bands")
    # C++ table
    m = re.search(r"// BEGIN MG-661 frozen table(.*?)// END MG-661 frozen table", cpp_text, re.S)
    if not m:
        out.append("metric_style.cpp: frozen table markers missing")
    else:
        body = m.group(1)
        sk = re.search(r"kFrozenSourceKeys\[\] = \{(.*?)\};", body, re.S)
        cpp_keys = re.findall(r'"([^"]*)"', sk.group(1)) if sk else []
        if cpp_keys != keys:
            out.append(f"metric_style.cpp: source keys differ from the file ({len(cpp_keys)} vs {len(keys)})")
        mp = re.search(r"kFrozenMapping\[\] = \{(.*?)\n\};", body, re.S)
        rows = re.findall(r'\{"([^"]*)", "([^"]*)", "([^"]*)", (true|false),', mp.group(1)) if mp else []
        want = [(r.get("source_key"), r.get("measure"), r.get("metric_id") or "", "true" if r.get("definition_match") else "false") for r in mapping]
        if rows != want:
            out.append(f"metric_style.cpp: mapping rows differ from the file ({len(rows)} vs {len(want)})")
        cpp_bands = len(re.findall(r"^\s*\{\"[^\"]*\", \"[a-z_]+\.[a-z0-9_]+\", [0-9.]+, [0-9.]+,", body.split("kFrozenBands")[1] if "kFrozenBands" in body else "", re.M))
        if cpp_bands != len(doc.get("bands", [])):
            out.append(f"metric_style.cpp: {cpp_bands} bands vs {len(doc.get('bands', []))} in the file")
    return out


def self_test(doc, lit, metric_ids, cpp_text):
    """Each mutation must be detected; returns a list of undetected mutations."""
    missed = []
    src = next(s for s in doc["sources"] if s["source_key"] == "C15-R1:doi:10.1109/access.2021.3065831")
    good_band = {"style": "pop_rock", "metric_id": "song.melody_chord_tone_time", "low": 0.7142, "high": 0.7253,
                 "source_key": src["source_key"], "measure": "chord tone ratio", "quoted_low": "71.42", "quoted_high": "72.53",
                 "scale": 100, "locator": src["locator"], "quote": src["quote"]}

    def with_band(band, match):
        d = copy.deepcopy(doc)
        for m in d["mapping"]:
            if m["source_key"] == band["source_key"] and m["measure"] == band["measure"] and m["metric_id"] == band["metric_id"]:
                m["definition_match"] = match
        for s in d["sources"]:
            if s["source_key"] == band["source_key"]:
                s["status"] = "band"
        d["bands"] = [band]
        return d

    def detected(d, needle):
        return any(needle in p for p in problems(d, lit, metric_ids, cpp_text))

    if not detected(with_band(dict(good_band, low=0.70), True), "low 0.7 != 71.42"):
        missed.append("changed band number")
    if not detected(with_band(dict(good_band, source_key="C99-R9:doi:unlisted"), True), "not listed"):
        missed.append("unlisted source")
    if not detected(with_band(good_band, False), "mismatched measure definition"):
        missed.append("mismatched mapping row")
    d = copy.deepcopy(doc)
    d["sources"][0]["source_key"] = "C13-R1:doi:no-such-link"
    if not detected(d, "no such link in the lit records"):
        missed.append("source key not in the lit records")
    d = with_band(good_band, True)
    for s in d["sources"]:
        if s["source_key"] == good_band["source_key"]:
            s["quote"] += " (edited)"
    d["bands"][0]["quote"] = d["bands"][0]["quote"] + " (edited)"
    if not detected(d, "quote differs from the lit finding"):
        missed.append("edited quote of a band source")
    d = copy.deepcopy(doc)
    d["sources"][0]["quote"] += " (edited)"
    w = []
    problems(d, lit, metric_ids, cpp_text, w)
    if not any("quote differs from the lit finding" in x for x in w):
        missed.append("drift of a literature-only source not warned")
    # the C++ count check sees a band the table lacks
    if not detected(with_band(good_band, True), "bands vs 1 in the file"):
        missed.append("band missing from the C++ table")
    return missed


def main():
    doc = json.loads(FROZEN.read_text(encoding="utf-8"))
    lit = load_lit()
    metric_ids = {m["id"] for m in json.loads(REGISTRY.read_text(encoding="utf-8"))["metrics"]}
    cpp_text = CPP.read_text(encoding="utf-8")
    missed = self_test(doc, lit, metric_ids, cpp_text)
    for m in missed:
        print("SELF-TEST FAIL: mutation not detected:", m)
    warnings = []
    probs = problems(doc, lit, metric_ids, cpp_text, warnings)
    for w in warnings:
        print("WARN", w)
    for p in probs:
        print("FAIL", p)
    if missed or probs:
        print(f"style band sources: {len(missed) + len(probs)} problems")
        return 1
    print(f"{len(doc['sources'])} sources, {len(doc['mapping'])} mapping rows, {len(doc['bands'])} bands")
    print("style band sources: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
