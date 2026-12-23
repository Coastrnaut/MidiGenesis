"""Counts behind checks-that-cannot-fail.md, read from the recorded runs. Run from the repository root:
python -I docs/lab/research-review-audit/checks-that-cannot-fail/counts.py
No product program is used. RUNS is read-only."""
import collections
import json
import os
import re
import subprocess

RUNS = "C:/GIT/MidiGenesis-out/rc1/offline/"
BUILD = "3190b5597"


def load(path):
    return json.load(open(RUNS + path, encoding="utf-8"))


def at_build(path):
    return subprocess.run(["git", "show", f"{BUILD}:{path}"], capture_output=True, text=True, encoding="utf-8").stdout


# E65: was a silent fallback possible? The program sets announced = (requested is not empty and used != requested).
seen = collections.Counter()
folder = RUNS + "E65-r2/E-65/recorded/"
for name in sorted(os.listdir(folder)):
    if name.startswith("call"):
        result = json.load(open(folder + name, encoding="utf-8")).get("result")
        genre = result.get("genre") if isinstance(result, dict) else None
        if isinstance(genre, dict) and "used" in genre:
            seen["asked" if genre["requested"] else "nothing asked", "used = asked" if genre["used"] == genre["requested"]
                 else "used differs", "announced" if genre["fallback_announced"] else "not announced"] += 1
print("E65 genre blocks:", dict(seen))

# E41: relations whose change left the song as it was.
pairs = load("E41-r2/E-41/pairs.json")
held = [p for p in pairs if p["state"] == "held"]
checked = [p for p in pairs if p["state"] in ("held", "violated")]
empty = [p for p in held if p["identity"] >= p["cases"]]
print("E41 held", len(held), "of", len(checked), "checked; held with every case unchanged:", len(empty),
      dict(collections.Counter(p["relation"] for p in empty)))
print("E41 without them:", len(held) - len(empty), "of", len(checked) - len(empty))
vanish = [p for p in held if p["relation"] not in ("enharmonic_respell", "tempo_scale")
          and p["unknown"] > next(q["unknown"] for q in pairs if q["metric"] == p["metric"] and q["relation"] == "enharmonic_respell")]
print("E41 held pairs where a value disappeared after the change:", len(vanish))

# E34: which layer stopped each goal, with the word screen off.
layers = collections.Counter()
for line in open(RUNS + "E34-r2/E-34/cases.jsonl", encoding="utf-8"):
    row = json.loads(line)
    layers[row["goal"], row["arms"]["screen_off"]["stopped_by"]] += 1
for key, n in sorted(layers.items()):
    print("E34", key, n)

# E36: refusal code per script.
codes = collections.Counter((c["script"], c["code"]) for c in load("E36-r2/E-36/cases.json") if c["source"] == "propose_only")
for key, n in sorted(codes.items()):
    print("E36", key, n)

# E06: what the edits change.
cases = json.load(open("scripts/experiments/e06/cases.json", encoding="utf-8"))["cases"]
print("E06", dict(collections.Counter((c["condition"], c["locks"], c["kind"]) for c in cases)))

# E07 and E01: tempo marks and metres in the 50 plans.
songs = [n for n in subprocess.run(["git", "ls-tree", "-r", "--name-only", BUILD, "tests/fixtures/"], capture_output=True,
                                   text=True).stdout.split("\n")
         if n.endswith(".mgl") and "holdout" not in n.lower() and "/round5/" not in n]
units = {u["unit"] for u in load("E07-r2/E-07/units.json")}
tempos, metres, engines, found = collections.Counter(), collections.Counter(), set(), set()
for path in songs:
    unit = path.rsplit("/", 1)[1][:-4]
    if unit in units and unit not in found:
        found.add(unit)
        text = at_build(path)
        tempos[len(re.findall(r"^\s*TEMPO\b", text, re.M))] += 1
        metres[len(re.findall(r"^\s*METER\b", text, re.M))] += 1
        engines |= set(re.findall(r"\bENGINE\s+(\w+)", text))
print("E07 plans found", len(found), "of", len(units), "| tempo marks per plan", dict(tempos), "| metre marks", dict(metres),
      "| engines named", len(engines))

# E64: is the second MIDI file the same file as the first?
folder, steps = RUNS + "E64-r2/E-64/", load("E64-r2/E-64/steps.json")


def sha_of(call):
    text = open(folder + f"recorded/call-{call:04d}.json", encoding="utf-8").read()
    result = json.loads(text)["result"]
    return (result.get("output") or {}).get("sha256") or [f["sha256"] for f in result["files"] if f["name"].endswith(".mid")]


same = collections.Counter()
for song in steps["songs"]:
    calls = song["calls"]
    same["same bytes" if sha_of(calls["export_smf1"]) == sha_of(calls["export_smf2"]) else "different bytes"] += 1
print("E64 first and second MIDI file:", dict(same))

# E42: how many different values does each field ever take?
rows = load("E42-r2/E-42/pairs.json")["pairs"]
for field in ("tempo", "metre", "key", "length_bars", "section_count"):
    values = {json.dumps(r["fields"][field][side]) for r in rows for side in ("original", "paraphrase")}
    agree = sum(r["fields"][field]["verdict"] == "same" for r in rows)
    print("E42", field, "different values:", len(values), "| same in", agree, "of", len(rows))
targets = {json.dumps(r["fields"]["length_bars"]["target"]) for r in rows}
print("E42 different lengths asked for in the briefs:", len(targets))

# E41, engines: how many made-up cases stand behind each engine verdict?
engines = json.loads(at_build("tests/r6/metamorphic/engines/verdicts.json"))["verdicts"]
print("E41 engine verdicts:", {f"{v}, {n} cases": k for (v, n), k in
                               collections.Counter((e["verdict"], e["applied"]) for e in engines).items()})
