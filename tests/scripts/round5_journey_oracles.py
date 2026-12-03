"""MG-641 build-independent checker of the committed Round 5 journey oracles (tests/fixtures/round5_journeys/oracles).

Usage: round5_journey_oracles.py [--self-test]

Every oracle is a scripted-mock record (schema mg.round5.journey/1). The checker refuses any record that could be read
as a real model result or that leaks local data: the 6 expected journeys present and no other; evidence_class
"scripted-mock", mock true, counts_as_real false; steps numbered 1..n with unique names, known stage, surface and
actor names; every step with a provider has provider.mock true; every refused step names a code; every record's
stage list matches its steps; the union of stages covers all 8 Round 5 stages; no user-profile path, drive path or
key-shaped text; the album export files equal across the album-service and executable journeys; canonical form (sorted keys, 2-space indent, LF, trailing newline). Prints
"round5 journey oracles: OK journeys=6 stages=8". --self-test mutates a valid record once per defect class and prints
"round5 journey oracles selftest: all N defects detected". Standard library only; offline.
"""
import copy
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ORACLES = ROOT / "tests" / "fixtures" / "round5_journeys" / "oracles"
SCHEMA = "mg.round5.journey/1"
JOURNEYS = ["song_claude_mock", "song_local_refused_repair", "provider_failure_offline", "mcp_agent_song",
            "album_sequence_export", "cli_album_process"]
STAGES = ["brief_to_plan", "lint", "compile", "metrics", "critique", "revision", "album_sequencing", "export"]
STEP_STAGES = set(STAGES) | {"approval", "guard"}
SURFACES = {"planner", "flow", "mcp", "critic", "workspace", "album", "cli"}
ACTORS = {"mock-model", "scripted-client", "person-simulated", "system"}
PRIVATE = [re.compile(r"[A-Za-z]:[\\/]"), re.compile(r"(?i)users[\\/]"), re.compile(r"(?i)/home/"),
           re.compile(r"sk-ant-"), re.compile(r"(?i)api[_-]?key"), re.compile(r"(?i)bearer ")]


def canonical(obj):
    return json.dumps(obj, indent=2, sort_keys=True, ensure_ascii=False) + "\n"


def strings(obj):
    if isinstance(obj, str):
        yield obj
    elif isinstance(obj, dict):
        for k, v in obj.items():
            yield k
            yield from strings(v)
    elif isinstance(obj, list):
        for v in obj:
            yield from strings(v)


def check_record(name, rec, text=None):
    """Defects of one record (list of strings)."""
    d = []
    if text is not None and text.replace("\r\n", "\n") != canonical(rec):
        d.append("%s: not in canonical form" % name)
    if rec.get("schema") != SCHEMA:
        d.append("%s: schema" % name)
    if rec.get("journey") != name:
        d.append("%s: journey id does not match the file name" % name)
    if rec.get("evidence_class") != "scripted-mock":
        d.append("%s: evidence_class must be scripted-mock" % name)
    if rec.get("mock") is not True:
        d.append("%s: mock must be true" % name)
    if rec.get("counts_as_real") is not False:
        d.append("%s: counts_as_real must be false" % name)
    if not isinstance(rec.get("regenerate"), str) or "--write-oracles" not in rec.get("regenerate", ""):
        d.append("%s: regenerate command" % name)
    steps = rec.get("steps")
    if not isinstance(steps, list) or not steps:
        return d + ["%s: no steps" % name]
    names = set()
    seen_stages = []
    for i, s in enumerate(steps, 1):
        where = "%s step %s" % (name, s.get("name"))
        if s.get("n") != i:
            d.append("%s: numbered %s, expected %d" % (where, s.get("n"), i))
        if s.get("name") in names:
            d.append("%s: duplicate name" % where)
        names.add(s.get("name"))
        if s.get("stage") not in STEP_STAGES:
            d.append("%s: unknown stage %s" % (where, s.get("stage")))
        elif s["stage"] in STAGES and s["stage"] not in seen_stages:
            seen_stages.append(s["stage"])
        if s.get("surface") not in SURFACES:
            d.append("%s: unknown surface %s" % (where, s.get("surface")))
        if s.get("actor") not in ACTORS:
            d.append("%s: unknown actor %s" % (where, s.get("actor")))
        if not isinstance(s.get("status"), str) or not s.get("status"):
            d.append("%s: status" % where)
        if not isinstance(s.get("obs"), dict):
            d.append("%s: obs" % where)
        if s.get("status") == "refused" and not (s.get("obs") or {}).get("code"):
            d.append("%s: refused without a code" % where)
        if "provider" in s and (not isinstance(s["provider"], dict) or s["provider"].get("mock") is not True):
            d.append("%s: provider not labelled mock" % where)
        if s.get("actor") == "mock-model" and "provider" not in s:
            d.append("%s: mock-model step without its provider label" % where)
    if rec.get("stages") != seen_stages:
        d.append("%s: stages %s do not match the steps %s" % (name, rec.get("stages"), seen_stages))
    for t in strings(rec):
        for rx in PRIVATE:
            if rx.search(t):
                d.append("%s: private or path-like text %r" % (name, t[:60]))
    return d


def export_files(rec):
    for s in rec.get("steps") or []:
        if s.get("name") == "album_export":
            return (s.get("obs") or {}).get("files")
    return None


def check_set(records):
    """records: {name: (rec, text)}. Returns defects."""
    d = []
    for j in JOURNEYS:
        if j not in records:
            d.append("missing oracle %s.json" % j)
    for name in records:
        if name not in JOURNEYS:
            d.append("unexpected oracle %s.json" % name)
    covered = set()
    for name, (rec, text) in records.items():
        d.extend(check_record(name, rec, text))
        covered.update(rec.get("stages") or [])
    # The album export is the same through the album service and through the midigenesis_ws executable.
    if "album_sequence_export" in records and "cli_album_process" in records:
        if export_files(records["album_sequence_export"][0]) != export_files(records["cli_album_process"][0]):
            d.append("album export files differ between the album service journey and the executable journey")
    missing = [s for s in STAGES if s not in covered]
    if missing:
        d.append("stages not covered by any journey: %s" % ", ".join(missing))
    return d


def load():
    records = {}
    for p in sorted(ORACLES.glob("*.json")):
        text = p.read_text(encoding="utf-8")
        try:
            records[p.stem] = (json.loads(text), text)
        except ValueError as e:
            records[p.stem] = ({}, None)
            print("FAIL %s: not JSON (%s)" % (p.name, e))
    return records


def self_test():
    records = load()
    base = check_set(records)
    if base:
        print("FAIL self-test needs valid oracles first:")
        for x in base:
            print("  " + x)
        return 1
    first = JOURNEYS[0]

    def mutate(fn):
        recs = {k: (copy.deepcopy(r), None) for k, (r, _) in records.items()}
        fn(recs)
        return recs

    def step_with_provider(recs):
        for s in recs[first][0]["steps"]:
            if "provider" in s:
                return s
        raise AssertionError("no provider step")

    def step_refused(recs):
        for k in JOURNEYS:
            for s in recs[k][0]["steps"]:
                if s["status"] == "refused":
                    return s
        raise AssertionError("no refused step")

    cases = {
        "counts_as_real": lambda r: r[first][0].__setitem__("counts_as_real", True),
        "mock_false": lambda r: r[first][0].__setitem__("mock", False),
        "evidence_class": lambda r: r[first][0].__setitem__("evidence_class", "real-model"),
        "provider_not_mock": lambda r: step_with_provider(r)["provider"].__setitem__("mock", False),
        "provider_label_missing": lambda r: step_with_provider(r).pop("provider"),
        "missing_journey": lambda r: r.pop("cli_album_process"),
        "extra_journey": lambda r: r.__setitem__("unknown_journey", copy.deepcopy(r[first])),
        "step_numbering": lambda r: r[first][0]["steps"][1].__setitem__("n", 7),
        "duplicate_step": lambda r: r[first][0]["steps"][1].__setitem__("name", r[first][0]["steps"][0]["name"]),
        "unknown_stage": lambda r: r[first][0]["steps"][0].__setitem__("stage", "listening"),
        "unknown_surface": lambda r: r[first][0]["steps"][0].__setitem__("surface", "network"),
        "refusal_without_code": lambda r: step_refused(r)["obs"].__setitem__("code", ""),
        "stage_list_mismatch": lambda r: r[first][0]["stages"].pop(),
        "stage_uncovered": lambda r: [rec[0].__setitem__("stages", [s for s in rec[0]["stages"] if s != "critique"]) or
                                      [st.__setitem__("stage", "guard") for st in rec[0]["steps"] if st["stage"] == "critique"]
                                      for rec in r.values()],
        "user_path": lambda r: r[first][0]["steps"][0]["obs"].__setitem__("where", "C:\\Users\\someone\\song.mgl"),
        "key_text": lambda r: r[first][0]["steps"][0]["obs"].__setitem__("note", "sk-ant-fake-not-a-key"),
        "regenerate": lambda r: r[first][0].__setitem__("regenerate", ""),
        "album_surfaces_differ": lambda r: export_files(r["cli_album_process"][0]).__setitem__("01-ignition.mid", "0" * 64),
    }
    missed = []
    for name, fn in cases.items():
        if not check_set(mutate(fn)):
            missed.append(name)
    # canonical form: same record, different layout
    rec0, _ = records[first]
    if not check_record(first, rec0, json.dumps(rec0)):
        missed.append("non_canonical")
    total = len(cases) + 1
    if missed:
        print("FAIL self-test: undetected defects: %s" % ", ".join(missed))
        return 1
    print("round5 journey oracles selftest: all %d defects detected" % total)
    return 0


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--self-test":
        return self_test()
    if len(sys.argv) > 1:
        print(__doc__)
        return 2
    records = load()
    defects = check_set(records)
    if defects:
        for x in defects:
            print("FAIL " + x)
        return 1
    print("round5 journey oracles: OK journeys=%d stages=%d" % (len(records), len(STAGES)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
