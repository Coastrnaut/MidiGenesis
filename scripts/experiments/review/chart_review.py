"""Offline comparison of caller-specified edits. Requires the matching MG-3605 tools."""
import argparse
import copy
from concurrent.futures import ThreadPoolExecutor
from collections import Counter
import json
import math
import re
from pathlib import Path
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import review_evidence as ev
import review_audio
import review_summary as summary
from review_summary import lead_counts, lead_line


def digest(data):
    return ev.bytes_hash(data)


require = ev.require  # MG-3618 (F11): one shared check, in review_evidence


def number(value):
    require(type(value) in (float, int) and math.isfinite(value), "missing or invalid measurement")
    return value


def unique(items):
    result = {}
    for key, value in items:
        require(key not in result, "duplicate JSON field")
        result[key] = value
    return result


def bounded_file(path, size):
    with path.open("rb") as f:
        data = f.read(size + 1)
    require(0 < len(data) <= size, "empty or oversized input")
    return data


class BudgetExpired(Exception):
    pass


class Review:
    def __init__(self, folder, deadline, work, dialect, weights, credit):
        self.times = {"analysis": 0.0, "verification": 0.0}
        self.credit = credit
        self.cli = folder / "midigenesis.exe"
        self.studio = folder / "midigenesis_studio_core.exe"
        self.deadline = deadline
        self.work = work
        self.dialect = dialect
        self.weights = weights

    def remaining(self):
        if self.deadline is None:
            return None
        left = self.deadline - time.monotonic()
        if left <= 0:
            raise BudgetExpired
        return left

    def call(self, *args, binary=False):
        category = "analysis" if args[1] == "analyze" or args[1:4] == ("studio", "chart", "analyze") else "verification"
        started = time.monotonic()
        try:
            return self._call(*args, binary=binary)
        finally:
            self.times[category] += time.monotonic() - started

    def _call(self, *args, binary=False):
        try:
            child = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                   stdin=subprocess.DEVNULL, timeout=self.remaining(), cwd=self.work)
        except subprocess.TimeoutExpired as error:
            raise BudgetExpired from error
        self.remaining()
        if child.returncode:
            error = ValueError if child.returncode in (2, 4, 5) else RuntimeError
            raise error(child.stderr.decode("utf-8", "replace").strip()[:360]
                             or f"{args[1]} failed ({child.returncode})")
        return None if binary else json.loads(child.stdout)

    def extract(self, source, lane, section):
        return self.call(self.cli, "chart-extract", source, "--dialect", self.dialect,
                         "--section", str(section), "--lane", lane, "--boundary-policy", "preserve")

    def scope(self, base, lane, section):
        key = (lane, section)
        if key not in self.scopes:
            self.scopes[key] = self.extract(base, lane, section)
        return self.scopes[key]

    def score(self, source, lead, track, fresh=False):
        def analyze(key, *cmd):
            return self.call(*cmd) if fresh else self.journal.cached(key, lambda: self.call(*cmd))
        common = (source, "--dialect", self.dialect, "--json")
        check = self.call(self.studio, "studio", "chart", "check", *common)["result"]
        require(check["accepted"], "chart failed validation")
        chart = analyze(["chart",ev.file_hash(source),lead], self.studio, "studio", "chart", "analyze", *common,
                          "--weights", self.weights, "--lead-lane", lead)["result"]
        require([x["lane"] for x in chart["leads"]] == [lead], "chart lead mismatch")
        require(chart["leads"][0]["onsets"] >= 5, "insufficient lead observations")
        mid = source.with_suffix(".mid")
        credit = ("--credit", self.credit) if self.credit is not None else ()
        # The native parser requires the literal order token. Let the same
        # executable interpret any possible declaration (including comments).
        reader={"minimum_reader":None,"ordered_lanes":[]}
        if b"order" in source.read_bytes():
            reader=analyze(["reader",ev.file_hash(source)],self.cli,"midi-export",source,
                           "--dialect",self.dialect,"--reader-check",*credit)
            require(reader["source_sha256"]==ev.file_hash(source) and
                    reader["executable_sha256"]==self.journal.inputs["build"][self.cli.name],
                    "reader preflight differs from the pinned source or binary")
        self.call(self.cli, "midi-export", source, "--dialect", self.dialect, "--out", mid, *credit, binary=True)
        if "midi_sha256" in reader:
            require(reader["midi_sha256"]==ev.file_hash(mid),"reader preflight and export differ")
        midi = analyze(["midi",ev.file_hash(mid),track],self.cli, "analyze", mid, "--weight-details", "--weights", self.weights, "--melody-track", track)
        require(midi["melodySource"]["tracks"] == [track], "MIDI lead mismatch")
        raw = mid.read_bytes()
        require(raw[:4] == b"MThd" and len(raw) >= 14, "missing MIDI header")
        tracks = int.from_bytes(raw[10:12], "big")
        require(tracks > 1 and int.from_bytes(raw[12:14], "big") == 480, "invalid MIDI layout")
        self.last_export = raw
        self.tracks = ev.midi_events(raw,capture_order=not hasattr(self,"original_tracks"))
        c, m = chart["composite"], midi["composite"]
        require(c["weights"] == m["profile"] == self.weights, "weight profile changed")
        metrics = {"chart": {k: number(v) for k, v in chart["metrics"].items() if v not in (None, 'unknown')},
                   "midi": {k: number(v["value"]) for k, v in midi["metrics"].items() if not v["unknown"]}}
        summary = dict(ranges=midi["rangeDetails"], chart=number(c["value"]), midi=number(m["score"]),
                       key_estimate=chart.get("key_estimate"),
                       chart_coverage=number(c["coverage"]), midi_coverage=number(m["coverage"]),
                       excluded=sorted(c["excluded"]), basis=[c["basis"], m["basis"]],
                       warnings=check["counts"]["warning"], hard_gate=midi["hardGatePassed"],
                       midi_tracks=tracks, midi_sha256=digest(raw),
                       gate_reasons=midi.get("hardGateReasons", []))
        self.top_line=lead_line(self.tracks[track]["notes"])
        summary["minimum_reader"]=reader["minimum_reader"]
        summary["ordered_lanes"]=reader["ordered_lanes"]
        summary["stepwise"]=lead_counts(self.top_line,chart["leads"][0],metrics)
        summary["velocity"] = ev.velocity_snapshot(self.tracks)
        summary["bounds"] = bounds(summary, metrics, midi["weightDetails"])
        return summary, metrics

    def replace(self, base, ref, out):
        """MG-3644: write a pinned mg.lane.replace/1 file (full notes of whole lanes) through chart-replace."""
        require(isinstance(ref, dict) and set(ref) == {"path", "sha256"}, "a lane replace needs path and sha256")
        data = bounded_file(ev.safe(ref["path"]), 8 << 20)
        require(digest(data) == ref["sha256"], "stale lane replace")
        doc = json.loads(data, object_pairs_hook=unique)
        require(isinstance(doc, dict) and set(doc) == {"schema", "lanes"} and doc["schema"] == "mg.lane.replace/1"
                and isinstance(doc["lanes"], list), "expected mg.lane.replace/1 with lanes")
        request = self.work / "replace.json"
        request.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect=self.dialect,
                                           source_sha256=ev.file_hash(base), lanes=doc["lanes"]), allow_nan=False),
                           encoding="utf-8")
        answer = self.call(self.cli, "chart-replace", request, "--base", base, "--out", out)
        data = out.read_bytes()
        require(answer["base_sha256"] == ev.file_hash(base) and answer["source_sha256"] == digest(data),
                "proposal hash mismatch")
        return data, answer, [lane["lane"] for lane in doc["lanes"]]

    def apply(self, base, part, edit, tracks, out):
        require(isinstance(edit, dict), "edit must be an object")
        fields = set(edit) - {"note_indices"}
        morph = set(edit) == {"morph"}
        require(morph or (len(fields) == 1 and fields <= {"transpose", "transpose_degrees", "pitch_range"}),
                "specify morph or one pitch operation with optional note_indices")
        request = self.work / "request.json"
        request.write_text(json.dumps({**part["request"], **edit}, allow_nan=False), encoding="utf-8")
        policy_name = "input_policy" if "input_policy" in edit.get("morph",{}) else "policy"
        policy = edit.get("morph",{}).get(policy_name)
        if policy is not None:
            proposal = self.call(self.cli, "chart-morph", request, "--base", base)
            require(proposal[policy_name]==policy, "policy readback mismatch")
            out.write_bytes(proposal["source"].encode("utf-8"))
        else:
            proposal = self.call(self.cli, "chart-morph" if morph else "chart-write", request, "--base", base, "--out", out)
        data = out.read_bytes()
        require(proposal["base_sha256"] == part["request"]["source_sha256"]
                and proposal["source_sha256"] == digest(data), "proposal hash mismatch")
        require(proposal["track"] == part["track"] and proposal["midi_tracks"] == tracks, "unexpected track routing")
        before = part["request"]
        after = self.extract(out, before["lane"], before["section"])
        require(after["request"]["locked_notes"] == before["locked_notes"], "crossing note changed")
        def performance(notes):
            return sorted((n["start"], n["duration"], n["velocity"]) for n in notes)
        generated = morph and "strategy" in edit["morph"] and (policy is None or proposal.get("strategy_added") or any(
            o.get("reason") == "strategy" for o in proposal.get("omissions", [])))
        if generated:
            # MG-3644 (decision 171): a generator step is read back against the writer's own answer: the written lane
            # must equal the parent's notes minus its removed list plus its added list; counts and pitches may change.
            require(Counter(map(ev.tuple4, before["notes"])) - Counter(map(ev.tuple4, proposal["removed"])) +
                    Counter(map(ev.tuple4, proposal["added"])) == Counter(map(ev.tuple4, after["request"]["notes"])),
                    "generator readback mismatch")
        elif policy is not None:
            # Check indexed readback against all four fields. Structural edits can reorder chords.
            expected = [dict(n) for n in before["notes"]]
            allowed = set(edit["morph"].get("indices",range(1,len(expected)+1)))
            changed=set()
            for event in proposal["event_changes"]:
                idx=event["index"]
                require(idx in allowed and idx not in changed,"unexpected changed event index")
                changed.add(idx)
                expected[idx-1].update(event)
            removed=set()
            for event in proposal["omissions"]:
                idx=event["index"]
                require(idx in allowed and idx not in changed|removed and event["before"]==expected[idx-1]
                        and event["reason"] in policy,"unexpected removal")
                removed.add(idx)
            require(Counter(ev.tuple4(n) for i,n in enumerate(expected,1) if i not in removed)==
                    Counter(map(ev.tuple4,after["request"]["notes"])),"policy readback mismatch")
        elif morph:
            expected = [n["pitch"] for n in before["notes"]]
            for change in edit["morph"].get("changes", []):
                if "pitch" in change:
                    expected[change["index"] - 1] = change["pitch"]
            require(sorted(expected) == sorted(n["pitch"] for n in after["request"]["notes"]),
                    "unexpected pitch or attack count change")
            if "strategy" not in edit["morph"]:
                # Match full tuples. Changing an onset can reorder the extracted array.
                def tuples(notes):
                    return Counter((n["start"], n["duration"], n["pitch"], n["velocity"]) for n in notes)
                expected_notes = [dict(n) for n in before["notes"]]
                for change in edit["morph"]["changes"]:
                    expected_notes[change["index"] - 1].update(change)
                require(tuples(expected_notes) == tuples(after["request"]["notes"]), "manual edit readback mismatch")
        else:
            require(performance(before["notes"]) == performance(after["request"]["notes"]),
                    "timing, attack count or dynamics changed")
        return data, proposal, after["request"]["notes"]


def bounds(scores, metrics, terms):
    """Optimistic independent maxima, conditional on the observed known set."""
    result = {}
    for side in ("chart", "midi"):
        known = metrics[side]
        weights = {k: term["weight"] for k, term in terms.items() if k in known}
        denominator = sum(weights.values())
        require(denominator > 0 and math.isclose(denominator / sum(t["weight"] for t in terms.values()),
                scores[side + "_coverage"], abs_tol=1e-10), "profile coverage mismatch")
        rows = []
        for name, weight in weights.items():
            value = known[name]
            target = terms[name].get("target")
            fit = value if target is None else 1 - abs(value - target)
            require(-1e-9 <= fit <= 1 + 1e-9, "metric outside unit range")
            fixed = name.startswith("melody.") or name == "arrangement.role_separation"
            rows.append(dict(metric=name, fixed=fixed, value=value, target=target, weight=weight / denominator,
                             contribution=fit * weight / denominator, gap=(1 - fit) * weight / denominator))
        require(math.isclose(sum(r["contribution"] for r in rows), scores[side], abs_tol=1e-9),
                "cannot reproduce " + side + " composite")
        independent = 1 - sum(r["gap"] for r in rows if r["fixed"])
        # analysis.cpp:379-391 uses the same onsets for both means. Each onset
        # is either on a beat (weakness <= .25) or off one (weakness <= .9).
        free = {r["metric"]: r["weight"] for r in rows if not r["fixed"] and r["target"] is None}
        beat = free.get("rhythm.meter_coherence", 0)
        sync = free.get("rhythm.syncopation", 0)
        rhythm_gap = beat + sync - max(beat + .25 * sync, .9 * sync)
        velocity_gap = free.get("expression.velocity_range", 0) / 127
        joint = independent - rhythm_gap - velocity_gap
        require(joint >= scores[side] - 1e-9, "joint bound below measured score")
        result[side] = dict(upper_bound=joint, independent_upper_bound=independent, joint_upper_bound=joint,
                            constraint_gaps=dict(shared_onsets=rhythm_gap, velocity_span=velocity_gap),
                            excluded=sorted(set(terms) - set(weights)),
                            bottlenecks=sorted(rows, key=lambda r: -r["gap"]))
    return result


def groups(edit, section, lane):
    if not isinstance(edit, dict) or "bundle" not in edit:
        return [(lane, section, edit)]
    items = edit["bundle"]
    # MG-3644: up to 4096 entries. Parts of 512 entries are a recording label only; each scope is written once, so the
    # writer's checks run on the bundle's final notes of that scope, never on a state between two edits or parts. The
    # 4096 limit on expanded per-note mutations is checked separately (declared_cost before any write, expanded_cost
    # after).
    require(set(edit) == {"bundle"} and isinstance(items, list) and 1 <= len(items) <= MUTATION_CAP,
            "bundle needs 1..%d explicit changes (got %s)" % (MUTATION_CAP, len(items) if isinstance(items, list) else "none"))
    by_section = {}
    written = {}   # (lane, section, index, field) -> (value, bundle position): exact repeats merge, conflicts refuse
    merged = {}    # ((lane, section), index) -> the one change sent to the writer for that event
    for pos, item in enumerate(items, 1):
        require(isinstance(item, dict) and type(item.get("section")) is int and item["section"] > 0,
                "each change needs a positive section number")
        code = item.get("lane", lane)
        require(isinstance(code, str) and code.isalnum(), "invalid lane")
        if "group" in item:
            require(isinstance(item["group"], str) and 0 < len(item["group"]) <= 64, "invalid group ID")
        key=(code,item["section"])
        if "policy" in item:
            require(set(item)<={"lane","section","group","scope_sha256","indices","policy","select"} and
                    isinstance(item["policy"],dict) and item["policy"],"expected a scoped edit policy")
            require(key not in by_section,"use one policy or indexed changes per scope")
            by_section[key]={k:v for k,v in item.items() if k in ("policy","indices","scope_sha256","select")}
        else:
            op=by_section.setdefault(key,{"changes":[]})
            require("changes" in op,"use one policy or indexed changes per scope")
            change={k:v for k,v in item.items() if k not in ("lane","section","group")}
            fresh=False
            for field,value in change.items():
                if field=="index":
                    continue
                slot=(code,item["section"],change.get("index"),field)
                if slot in written:
                    require(written[slot][0]==value,"conflicting writes to %s section %d event %s field %s at bundle "
                            "positions %d and %d" % (code,item["section"],change.get("index"),field,written[slot][1],pos))
                else:
                    written[slot]=(value,pos)
                    fresh=True
            # One change per event: entries that touch other fields of the same event merge into it.
            same=merged.get((key,change.get("index")))
            if same is not None:
                same.update(change)
            elif fresh or len(change)==1:
                merged[(key,change.get("index"))]=change
                op["changes"].append(change)
    return [(code,s,{"morph":op}) for (code,s),op in sorted(by_section.items())]


MUTATION_CAP = 4096
PART = 512


def parts(entries):
    """MG-3644: the recording label of a bundle: entries in bundle order, in parts of 512 (never applied separately)."""
    return [min(PART, entries - k) for k in range(0, entries, PART)]


def declared_cost(steps, scope_notes):
    """Upper bound of the per-note mutations a bundle declares, checked before any write: distinct indexed events,
    or a policy's declared indices (the whole scope when it names none)."""
    total = 0
    for code, number, step in steps:
        op = step.get("morph", {}) if isinstance(step, dict) else {}
        if "changes" in op and "policy" not in op and "strategy" not in op:
            total += len({c.get("index") for c in op["changes"]})
        else:
            total += len(op.get("indices") or []) or scope_notes(code, number)
    return total


FIELDS = ("pitch", "start", "release", "velocity")
METHOD = "pairing against the immutable parent per written scope: indexed readback, else onset within 2 ticks (same pitch first)"


def blank_cost():
    return dict(changed=0, added=0, removed=0, ambiguous_matches=0, fields={f: 0 for f in FIELDS})


def field_changes(old, new):
    return dict(pitch=old["pitch"] != new["pitch"], start=old["start"] != new["start"],
                release=old["start"] + old["duration"] != new["start"] + new["duration"],
                velocity=old["velocity"] != new["velocity"])


def match_cost(removed, added, tolerance=2):
    """Pair the notes that left a scope with the notes that arrived by onset (within `tolerance` ticks, same pitch
    first). A paired note is one changed mutation whatever fields changed (field totals beside it); the rest are gross
    additions and removals. A pairing decided among several candidates is counted in ambiguous_matches."""
    out = blank_cost()
    new = sorted(added, key=lambda n: (n["start"], n["pitch"]))
    used = [False] * len(new)
    for o in sorted(removed, key=lambda n: (n["start"], n["pitch"])):
        near = [j for j, n in enumerate(new) if not used[j] and abs(n["start"] - o["start"]) <= tolerance]
        if not near:
            out["removed"] += 1
            continue
        same = [j for j in near if new[j]["pitch"] == o["pitch"]]
        pick = (same or near)[0]
        if len(same or near) > 1:
            out["ambiguous_matches"] += 1
        used[pick] = True
        out["changed"] += 1
        for f, v in field_changes(o, new[pick]).items():
            out["fields"][f] += v
    out["added"] = used.count(False)
    return out


def review_label(changes):
    """The decision-181 record of a whole choice (R8-9): each scope's removed and added notes paired by
    review_evidence.pair_events, the rule accept.py uses, summed over scopes."""
    a, b = [], []
    for c in changes:
        lane = (c.get("lane"), c.get("section"))
        a += ev.change_events(c.get("removed", []), lane)
        b += ev.change_events(c.get("added", []), lane)
    return ev.category_181_events(a, b)


def scope_cost(change):
    """Gross mutations of one written scope: changed existing events (each once), added and removed notes. Indexed
    evidence is used when the readback mapped every changed event; otherwise notes are paired by onset."""
    events = change.get("events", [])
    if events and all(e.get("index") is not None and "before" in e and "after" in e for e in events):
        out = blank_cost()
        out["changed"] = len(events)
        for e in events:
            for f, v in field_changes(e["before"], e["after"]).items():
                out["fields"][f] += v
        out["removed"] = len(change.get("omissions", []))
        out["added"] = max(0, change["after_count"] - change["before_count"] + out["removed"])
        return out
    return match_cost(change.get("removed", []), change.get("added", []))


def expanded_cost(changes):
    """MG-3644 (round 6): the gross per-note mutation count of a whole choice against its parent."""
    out = blank_cost()
    for c in changes:
        for k in ("changed", "added", "removed", "ambiguous_matches"):
            out[k] += c["cost"][k]
        for f in FIELDS:
            out["fields"][f] += c["cost"]["fields"][f]
    out["total"] = out["changed"] + out["added"] + out["removed"]
    out["lanes_touched"] = sorted({c["lane"] for c in changes if c["cost"]["changed"] + c["cost"]["added"]
                                   + c["cost"]["removed"]})
    out.update(limit=MUTATION_CAP, within_limit=out["total"] <= MUTATION_CAP, method=METHOD)
    return out


def require_cap(cost, what):
    require(cost["total"] <= MUTATION_CAP, "expanded_mutations_exceed_4096: %s makes %d per-note mutations (%d changed, "
            "%d added, %d removed); the limit is %d" % (what, cost["total"], cost["changed"], cost["added"],
                                                        cost["removed"], MUTATION_CAP))


def entry_kind(item):
    op = item.get("morph", item) if isinstance(item, dict) else {}
    return "policy" if "policy" in op else "generator" if "strategy" in op else "indexed"


def mutation_cost(edit, changes, cost, parent, final_sha, legacy, replaced):
    """The mg.mutation_cost/1 run-record block (19 fields, report-only; the cap itself is enforced by require_cap)."""
    by_scope = {(c["lane"], c["section"]): c["cost"] for c in changes}
    if replaced is not None:
        kind, entries = "lane_replace", 1
        per_entry = [dict(position=1, part=1, lane=c["lane"], section=c["section"], kind=kind,
                          **{k: c["cost"][k] for k in ("changed", "added", "removed")}, fields=c["cost"]["fields"])
                     for c in changes]
    elif "bundle" in edit:
        items = edit["bundle"]
        kinds = {entry_kind(i) for i in items}
        kind, entries, per_entry = (kinds.pop() if len(kinds) == 1 else "mixed"), len(items), []
        for pos, item in enumerate(items, 1):
            k = entry_kind(item)
            row = dict(position=pos, part=(pos - 1)//PART + 1, lane=item.get("lane"), section=item.get("section"), kind=k)
            if k == "indexed":
                row.update(index=item.get("index"), fields=sorted(f for f in item if f in ("start", "duration", "pitch",
                                                                                       "velocity")))
            else:
                row.update({x: by_scope.get((item.get("lane"), item.get("section")), blank_cost())[x]
                            for x in ("changed", "added", "removed")})
            per_entry.append(row)
    else:
        kind, entries = entry_kind(edit), 1
        per_entry = [dict(position=1, part=1, lane=c["lane"], section=c["section"], kind=kind,
                          **{k: c["cost"][k] for k in ("changed", "added", "removed")}) for c in changes]
    return dict(schema="mg.mutation_cost/1", kind=kind, parent_sha256=parent,
                wire=dict(entries=entries, parts=parts(entries), limit=MUTATION_CAP), per_entry=per_entry,
                expanded=cost, expansion_ratio=round(cost["total"] / max(1, entries), 6),
                legacy=dict(legacy, note="multiset difference of the writer: a modified note counts in both lists"),
                commit=dict(assembled_final_sha256=final_sha, commits=1, intermediate_credit=0))


def name_overlap(message, edit, lane, section, scope):
    """MG-3644 (FR-004): add the bundle positions (1-based, with parts) of the edits behind a writer overlap refusal."""
    found = re.search(r"chart\.write\.overlap.*?pitch (\d+) at absolute tick (\d+)", message)
    if not found or not isinstance(edit, dict) or "bundle" not in edit:
        return message
    pitch, tick = int(found.group(1)), int(found.group(2))
    notes, begin = scope["request"]["notes"], scope["begin_tick"]
    final, positions = {}, {}
    for i, item in enumerate(edit["bundle"], 1):
        if item.get("lane", lane) != lane or item.get("section") != section or type(item.get("index")) is not int:
            continue
        if not 1 <= item["index"] <= len(notes):
            continue
        note = final.setdefault(item["index"], dict(notes[item["index"]-1]))
        note.update({k: v for k, v in item.items() if k in ("start", "duration", "pitch")})
        positions.setdefault(item["index"], []).append(i)
    near = sorted((abs(begin + n["start"] - tick), x) for x, n in final.items() if n["pitch"] == pitch)[:2]
    named = sorted(i for _, x in near for i in positions[x])[:8]
    if not named:
        return message
    return message + "; bundle positions " + ", ".join("%d (part %d)" % (i, (i - 1)//512 + 1) for i in sorted(named))


def lead_selection(op, scope, line, lead):
    """Resolve a supplied pitch policy only on editable top-line arrivals."""
    req=scope["request"]
    require(op["select"]=="lead_moves_over_two" and req["lane"]==lead,
            "lead_moves_over_two requires the pinned lead lane")
    require(set(op)<={"select","scope_sha256","indices","policy"} and
            isinstance(op.get("policy"),dict) and set(op["policy"]) in ({"transpose"},{"map_keys"}),
            "choose one explicit transpose or map_keys for lead_moves_over_two")
    require(op.get("scope_sha256",req["scope_sha256"])==req["scope_sha256"],"stale policy scope")
    notes=req["notes"]
    allowed=op.get("indices",list(range(1,len(notes)+1)))
    require(isinstance(allowed,list) and allowed and all(type(i) is int and 1<=i<=len(notes) for i in allowed)
            and len(set(allowed))==len(allowed),"invalid original lead indices")
    arrivals={(t,p) for (_,prev),(t,p) in zip(line,line[1:]) if abs(p-prev)>2}
    targets=[i for i in allowed if (scope["begin_tick"]+notes[i-1]["start"],notes[i-1]["pitch"]) in arrivals]
    require(targets,"no editable top-line arrivals over two semitones in selection")
    return {"morph":{"indices":sorted(targets),"policy":op["policy"]}}


def tick_at_offset(seconds, origin, millis, begin, end):
    require(type(millis) in (int,float) and math.isfinite(millis),"expected finite milliseconds")
    target=seconds(origin)+millis/1000
    require(seconds(begin)<=target<=seconds(end),"requested time outside section")
    lo,hi=begin,end
    while lo<hi:
        mid=(lo+hi)//2
        if seconds(mid)<target:
            lo=mid+1
        else:
            hi=mid
    if lo>begin and target-seconds(lo-1)<=seconds(lo)-target:
        return lo-1
    return lo


def directed_step(runner, base, scope, step):
    """Resolve all relative controls against the original, even across linked lanes."""
    request=scope["request"]
    op=step.get("morph",{})
    if "changes" not in op:
        if "scope_sha256" in op and "policy" in op:
            require(op["scope_sha256"]==request["scope_sha256"],"stale policy scope")
            return {"morph":{k:v for k,v in op.items() if k!="scope_sha256"}}
        return step
    require(set(op)<={"changes","policy","indices"} and isinstance(op["changes"],list) and op["changes"],
            "explicit changes must be separate from performance profiles")
    resolved=[]
    used=set()
    for supplied in op["changes"]:
        require(isinstance(supplied,dict),"expected a directed edit")
        item=dict(supplied)
        idx=ev.resolve(scope,item)
        require(idx not in used,"duplicate original event")
        used.add(idx)
        item.pop("id",None)
        item["index"]=idx
        if "scope_sha256" in item:
            require(item.pop("scope_sha256")==request["scope_sha256"],"stale directed edit scope")
        before=request["notes"][idx-1]
        def assign(field,value):
            require(field not in item,"conflicting controls for "+field)
            item[field]=value
        for key,field,factor in (("octaves","pitch",12),("semitones","pitch",1),
                                 ("start_delta","start",1),("velocity_delta","velocity",1),
                                 ("duration_delta","duration",1)):
            if key in item:
                value=item.pop(key)
                require(type(value) is int,"integer required for "+key)
                assign(field,before[field]+factor*value)
        if "start_delta_ms" in item or "release_delta_ms" in item:
            begin,end=scope["begin_tick"],scope["end_tick"]
            at=begin+before["start"]
            if "start_delta_ms" in item:
                new=tick_at_offset(runner.seconds_at,at,item.pop("start_delta_ms"),begin,end)
                assign("start",new-begin)
            if "release_delta_ms" in item:
                off=tick_at_offset(runner.seconds_at,at+before["duration"],item.pop("release_delta_ms"),begin,end)
                assign("duration",off-begin-item.get("start",before["start"]))
        if "release_delta" in item:
            value=item.pop("release_delta")
            require(type(value) is int,"expected signed release ticks")
            assign("duration",before["start"]+before["duration"]+value-item.get("start",before["start"]))
        for key,field in (("gap_to","duration"),("accent_from","velocity")):
            if key not in item:
                continue
            ref=item.pop(key)
            delta="ticks" if key=="gap_to" else "delta"
            require(isinstance(ref,dict) and set(ref)<={"lane","section","index","id","scope_sha256",delta}
                    and type(ref.get(delta)) is int and isinstance(ref.get("lane"),str) and ref["lane"].isalnum()
                    and type(ref.get("section")) is int and ref["section"]>0,"invalid original reference")
            peer=runner.scope(base,ref["lane"],ref["section"])
            if "scope_sha256" in ref:
                require(ref["scope_sha256"]==peer["request"]["scope_sha256"],"stale reference scope")
            note=peer["request"]["notes"][ev.resolve(peer,ref)-1]
            if key=="gap_to":
                assign(field,peer["begin_tick"]+note["start"]-ref["ticks"]-scope["begin_tick"]-item.get("start",before["start"]))
            else:
                assign(field,note["velocity"]+ref["delta"])
        for field,lo,hi in (("pitch",0,127),("velocity",1,127),("start",0,scope["end_tick"]-scope["begin_tick"]-1),
                            ("duration",1,scope["end_tick"]-scope["begin_tick"])):
            if field in item:
                require(type(item[field]) is int and lo<=item[field]<=hi,
                        f"{request['lane']} section {request['section']} index {idx}: invalid {field}")
        resolved.append(item)
    return {"morph":{**op,"changes":resolved}}


def with_trace(block, trace):
    """MG-3649: embed the result's mg.edit.trace/1 in a review block and give each indexed event and omission its
    occurrence id (joined by scope index). Blocks of results without a trace are returned unchanged."""
    if not isinstance(trace, dict):
        return block
    by_index = {o["ids"]["scope_index"]: o["occurrence_id"] for o in trace["occurrences"]
                if o["ids"].get("scope_index") is not None and o.get("occurrence_id")}
    for item in block.get("events", []) + block.get("omissions", []):
        if item.get("index") in by_index:
            item["occurrence_id"] = by_index[item["index"]]
    block["edit_trace"] = trace
    return block


class LockChain:
    """MG-3687: the occurrence lock of a review plan, checked for one candidate before it is scored. After every step
    the new chart is exported with its MG-3677 lineage (the previous step's sidecar and the step's edit trace) and joined;
    `occurrences lock-check` then reads the whole join chain. A refusal raises ValueError with the code. A step without a
    trace passes only when the chart bytes are unchanged (chart.lock.untraced otherwise). Hashing goes through the CLI
    and review-serve, never Python."""
    def __init__(self, runner):
        self.runner, self.sidecar, self.chart, self.joins = runner, runner.lock["sidecar"], runner.lock["chart"], []

    def step(self, after, traced):
        r, n = self.runner, len(self.joins)
        after_hash = ev.file_hash(after)
        if traced is None:
            require(after_hash == self.chart, "chart.lock.untraced: a step changed the chart without an edit trace")
            return
        trace, side, join = (r.work / ("lock%d.%s.json" % (n, k)) for k in ("trace", "occ", "join"))
        mid = r.work / ("lock%d.mid" % n)
        for f in (side, join, mid):
            f.unlink(missing_ok=True)
        trace.write_text(json.dumps(traced, allow_nan=False), encoding="utf-8")
        credit = ("--credit", r.credit) if r.credit is not None else ()
        r.call(r.cli, "midi-export", after, "--dialect", r.dialect, "--out", mid, *credit, "--occurrences", side,
               "--lineage-sidecar", self.sidecar, "--lineage-trace", trace, binary=True)
        r.call(r.cli, "occurrences", "join", "--trace", trace, "--before", self.sidecar, "--after", side,
               "--out", join, binary=True)
        self.joins.append(json.loads(join.read_text(encoding="utf-8")))
        self.sidecar, self.chart = side, after_hash

    def check(self):
        if not self.joins:
            return
        r = self.runner
        chain = r.work / "lock.chain.json"
        chain.write_text(json.dumps(self.joins, allow_nan=False), encoding="utf-8")
        r.call(r.cli, "occurrences", "lock-check", "--lock", r.lock["path"], "--join", chain, binary=True)


def lock_setup(runner, ref, base):
    """MG-3687: pin the plan's occurrence lock and export the base chart's sidecar once (with the run's credit)."""
    path = ev.safe(Path(ref["path"]))
    require(path.is_file() and ev.file_hash(path) == ref["sha256"], "stale occurrence lock")
    sidecar, mid = runner.work / "lock-base.occ.json", runner.work / "lock-base.mid"
    credit = ("--credit", runner.credit) if runner.credit is not None else ()
    runner.call(runner.cli, "midi-export", base, "--dialect", runner.dialect, "--out", mid, *credit,
                "--occurrences", sidecar, binary=True)
    return dict(path=path.resolve(), sidecar=sidecar.resolve(), chart=ev.file_hash(base))


def traced(result):
    """The object to hand MG-3677 as a lineage trace, or None when the result carries no edit trace."""
    if isinstance(result, dict) and (isinstance(result.get("edit_trace"), dict) or
                                     any(isinstance(s, dict) and isinstance(s.get("edit_trace"), dict)
                                         for s in result.get("scopes", []) or [])):
        return result
    return None


def evaluate(runner, base, part, edit, lead, track, baseline, reference, profile):
    current = base
    lane = part["request"]["lane"]
    section = part["request"]["section"]
    changes = []
    guard = LockChain(runner) if getattr(runner, "lock", None) else None   # MG-3687, opt-in
    alt = None
    replaced = None
    if isinstance(edit,dict) and "replace" in edit:
        require(set(edit)=={"replace"}, "a lane replace stands alone")
        out = runner.work / "replace.mgchart"
        data, answer, replaced = runner.replace(base, edit["replace"], out)
        current = out
        if guard:
            guard.step(out, traced(answer))
        for scope in answer["scopes"]:
            code, number_ = scope["lane"], scope["section"]
            after = runner.extract(current, code, number_)["request"]["notes"]
            try:
                original = runner.scope(base, code, number_)
                record = ev.detail(original, after, scope, runner.plan, {})
                locked = len(original["request"]["locked_notes"])
                before = len(original["request"]["notes"])
            except ValueError:  # the parent had no notes of this lane in the section: every note is added
                record = dict(track=scope["track"], begin=scope["begin_tick"], end=scope["end_tick"], events=[
                    dict(index=None, after=n) for n in scope["added"]], omissions=[], policy_targets=0,
                    before=ev.describe([]), after=ev.describe(after))
                locked = before = 0
            changes.append(with_trace(dict(section=number_, lane=code, added=scope["added"], removed=scope["removed"],
                                locked_count=locked, cost=match_cost(scope["removed"], scope["added"]),
                                before_count=before, after_count=len(after), **record), scope.get("edit_trace")))
        # The replace was computed without scoring; refuse an over-cap diff before any scoring or credit.
        require_cap(expanded_cost(changes), "the lane replace")
    if isinstance(edit,dict) and "alternative" in edit:
        require(set(edit)=={"alternative"} and isinstance(edit["alternative"],dict), "expected one alternative")
        ref = edit["alternative"]
        require(set(ref)=={"path","sha256","changes"}, "bind supplied chart to declared changes")
        alt = bounded_file(ev.safe(ref["path"]),262144)
        require(digest(alt)==ref["sha256"], "stale supplied alternative")
        edit = {"bundle":ref["changes"]}
    steps = groups(edit, section, lane) if replaced is None else []
    if "bundle" in edit:   # before any write: the declared per-note mutations of the whole bundle
        declared = declared_cost(steps, lambda c, n: len(runner.scope(base, c, n)["request"]["notes"]))
        require(declared <= MUTATION_CAP, "expanded_mutations_exceed_4096: the bundle declares %d per-note mutations "
                "before any write; the limit is %d" % (declared, MUTATION_CAP))
    for i, (code, number_, step) in enumerate(steps):
        original = runner.scope(base, code, number_)
        if "select" in step.get("morph",{}):
            require("bundle" in edit and baseline["stepwise"]["matches_chart_observation"],
                    "lead selector needs a verified linked comparison")
            step=lead_selection(step["morph"],original,runner.original_line,lead)
        else:
            step=directed_step(runner,base,original,step)
        out = runner.work / f"step{i}.mgchart"
        # Only reuse steps already verified on these exact incoming bytes.
        # A difference in any preceding scope changes the key for the next step.
        prefix=getattr(runner,"prefix",None)
        cacheable=prefix is not None and "bundle" in edit
        if cacheable:
            key=(ev.file_hash(current),code,number_,ev.fingerprint(step))
            if key in prefix:
                data,change=prefix[key]
                out.write_bytes(data)
                changes.append(copy.deepcopy(change))
                current=out
                if guard:
                    guard.step(out, traced(change))
                runner.reused+=1
                continue
        scope = original if not i else runner.extract(current, code, number_)
        for field in ("notes", "locked_notes"):
            require(scope["request"][field] == original["request"][field], "prior edit changed another section")
        try:
            data, proposal, after = runner.apply(current, scope, step, baseline["midi_tracks"], out)
        except ValueError as error:
            raise ValueError(name_overlap(str(error), edit, code, number_, original)) from error
        current = out
        if guard:
            guard.step(out, traced(proposal))
        changes.append(dict(section=number_, lane=code, added=proposal["added"], removed=proposal["removed"],
                            locked_count=len(scope["request"]["locked_notes"]),
                            **ev.detail(original, after, proposal, runner.plan, step)))
        changes[-1].update(before_count=len(original["request"]["notes"]), after_count=len(after))
        changes[-1]["cost"] = scope_cost(changes[-1])
        with_trace(changes[-1], proposal.get("edit_trace"))
        op=step.get("morph",{})
        if op.get("strategy")=="ax_rhythmic_mask":
            notes=original["request"]["notes"]
            indices=sorted(op.get("indices",range(1,len(notes)+1)))
            changes[-1]["release_anchors"]=[dict(index=a,anchor_index=b,anchor_tick=notes[b-1]["start"],
                intervening_indices=b-a-1) for a,b in zip(indices,indices[1:])]
        if cacheable and runner.record_prefix and len(prefix)<128:
            prefix[key]=(data,copy.deepcopy(changes[-1]))
    # Every kind, before scoring: the gross per-note mutations of the assembled final state (changed + added + removed).
    cost = expanded_cost(changes)
    require_cap(cost, "the assembled choice")
    if alt is not None:
        require(alt==data, "supplied TAKE differs from verified edits or original source")
    ev.timing_guards(runner.plan,runner.scopes,changes,runner.original_tracks)
    if guard:
        guard.check()   # MG-3687: before any scoring
    scores, metrics = runner.score(current, lead, track)
    require(scores["midi_tracks"] == baseline["midi_tracks"], "exported track count changed")
    ev.protected(runner.original_tracks, runner.tracks, changes)
    row = compare(baseline, reference, scores, metrics)
    if any(change["lane"]==lead for change in changes):
        row["lead_diff"]=summary.lead_diff(runner.original_line,runner.top_line,changes,lead)
    row["known_metrics"]={side:sorted(metrics[side]) for side in ("chart","midi")}
    row["dual_gain"]=all(row["delta"][side]>1e-9 for side in ("chart","midi"))
    row["motion"]=ev.motion_check(changes,runner.original_tracks,runner.plan.get("motion",{}))
    row["range_policy"] = ev.lane_remarks(runner.plan.get("lane_ranges"), runner.original_tracks,runner.tracks)
    if row["range_policy"]["introduced"] and row["status"]=="eligible":
        row["status"]="new lane range remark"
    row["windows"] = ev.contexts(runner.plan,runner.scopes,runner.tracks)
    ev.explain(row,baseline,changes,runner.plan.get("goal",.9))
    combined = []
    for change in changes:
        patch = runner.profiles.get(change["lane"])
        evidence = ev.patch_evidence(change, patch, runner.tracks[change["track"]],runner.plan.get("kit",{}),
                                     ev.event_times(runner.tracks["conductor"]),runner.original_tracks[change["track"]])
        change["patch_evidence"] = evidence
        if patch and patch.get("calibration"):
            check_patch(row,change["added"],None)
            denied = [x for x in evidence if x["status"] in ("blocked key","below floor","controller muted")]
            if denied:
                row["patch_check"]["status"]="blocked"
                if row["status"]=="eligible":
                    row["status"]="calibrated patch refusal"
        else:
            check_patch(row,change["added"],patch)
        if runner.plan.get("require_measured") and row["status"]=="eligible" and any(
                x["status"]!="within measured band" for x in evidence):
            row["status"]="unverified patch"
        combined.append(row["patch_check"])
    if len(combined)>1:
        row["patch_check"]=dict(scopes=combined, status="blocked" if any(
            x["status"]=="blocked" for x in combined) else "unverified")
    for key, minimum in runner.plan.get("floors",{}).items():
        if row["status"]=="eligible" and scores[key]<minimum:
            row["status"]="below plan floor"
    if row["status"]=="eligible" and scores["warnings"]>runner.plan.get("max_warnings",baseline["warnings"]):
        row["status"]="plan warning limit"
    if row["motion"]["violations"] and row["status"]=="eligible":
        row["status"]="motion limit exceeded"
    legacy = dict(notes_added=sum(len(c["added"]) for c in changes), notes_removed=sum(len(c["removed"]) for c in changes),
                  changes=sum(max(len(c["added"]), len(c["removed"])) for c in changes))
    row.update(source_sha256=digest(data), changes=cost["total"], cost=cost, sections=[c["section"] for c in changes],
               mutation_cost=mutation_cost(edit, changes, cost, dict(source=digest(base.read_bytes()),
                                           midi=baseline["midi_sha256"]), digest(data), legacy, replaced))
    # MG-3644: note counts are reported, never refused here; experiment.py runs the acceptance guards on these rows.
    if "bundle" in edit:
        row["parts"] = parts(len(edit["bundle"]))
    row.update(gross_added=cost["added"], gross_removed=cost["removed"],
               notes_added=sum(len(c["added"]) for c in changes), notes_removed=sum(len(c["removed"]) for c in changes),
               note_count_changed=any(c["before_count"] != c["after_count"] for c in changes))
    # Decision 181, gross (never netted), by pair_events as accept.py labels it (R8-9): match_cost settles ties for
    # the mutation cost, but a tie it settled is "171-ambiguous" here, never "171-none".
    label = review_label(changes)
    row.update(category=label["category"], category_added=label["added"], category_removed=label["removed"],
               category_ambiguous=label["ambiguous"], category_matcher=ev.MATCH_EDIT)   # MG-3676
    if replaced is not None:
        row["replaced_lanes"]=replaced
    runner.remaining()
    return row, data, changes


def omissions(items):
    trials = [dict(omitted=i+1, indices=[i+1]) for i in range(len(items))]
    for field in ("section","group","lane"):
        subsets = {}
        for i, item in enumerate(items, 1):
            if field in item:
                subsets.setdefault(item[field], []).append(i)
        for name, indices in subsets.items():
            if 1 < len(indices) < len(items):
                trials.append(dict(by=field, label=name, indices=indices))
    return trials


def run_rows(runner, report, edits, args, base, part, track, baseline, reference, profile):
    seen = {(report["source_sha256"], baseline["midi_sha256"])}
    best = None
    def measure(edit):
        return evaluate(runner, base, part, edit, args.lead, track, baseline, reference, profile)

    prior = runner.journal.resume(args,report,edits)
    runner.phases.elapsed.update(report.pop("prior_phase_seconds",{}))
    for completed in report["results"]:
        if "scores" in completed:
            seen.add((completed["source_sha256"],completed["scores"]["midi_sha256"]))
    if prior:
        old = report["results"][prior-1]
        result, data, changes = measure(old["edit"])
        require(result["status"]=="eligible" and result["scores"]==old["scores"] and
                result["source_sha256"]==old["source_sha256"],"checkpoint winner failed revalidation")
        # Revalidated sections are fresh objects, separate from the resumed rows.
        summary.meter_evidence(runner.plan,dict(scores=result["scores"],evidence=changes))
        best = rank(old)
        report["recommendation"] = dict(index=prior, source=data.decode("utf-8"),
            source_sha256=result["source_sha256"], patch_check=result["patch_check"], sections=changes,
            added=[n for c in changes for n in c["added"]], removed=[n for c in changes for n in c["removed"]])
    for index, edit in enumerate(edits, 1):
        if index <= report.get("resumed",0):
            continue
        runner.phases.index=index
        runner.remaining()
        row = dict(index=index, edit=edit)
        try:
            result, data, changes = measure(edit)
            row.update(result)
            row["semitones"]=summary.contact_diff(runner.original_contacts,summary.contacts(runner.tracks),runner.seconds_at)
            identity = (row["source_sha256"], row["scores"]["midi_sha256"])
            row["outcome"] = "duplicate" if identity in seen else "scored"
            seen.add(identity)
            if row["status"] == "eligible" and (best is None or rank(row) > best):
                best = rank(row)
                report["recommendation"] = dict(index=index, source=data.decode("utf-8"),
                    source_sha256=row["source_sha256"], patch_check=row["patch_check"], sections=changes,
                    added=[n for c in changes for n in c["added"]], removed=[n for c in changes for n in c["removed"]])
        except (OSError, KeyError, IndexError, TypeError, json.JSONDecodeError, RuntimeError) as error:
            row.update(status="failed", outcome="failed", reason=str(error))
        except ValueError as error:
            row.update(status="refused", outcome="refused", reason=str(error))
        if getattr(args,"capture",None) and "scores" in row:
            args.capture(row,data,runner.last_export)
        row["finished_seconds"] = round(time.monotonic()-runner.started,6)
        report["results"].append(row)

    # Give requested comparisons first use of the budget. Omission trials never enter the ranking.
    if report["diagnostics"]=="primary":
        return
    runner.phases.switch("groups")
    bundles = [r for r in report["results"] if "scores" in r and "bundle" in r["edit"]]
    ordered = sorted(bundles, key=lambda r: (r["status"]=="eligible", rank(r)), reverse=True)
    # Check both leading bundles at phrase level before spending time on individual notes.
    full=getattr(args,"until_complete",False)
    if full:
        # The parent owns all writes to the progress file. Resume records
        # contain only an ordered prefix of each kind of omission.
        ranking=[r["index"] for r in sorted((r for r in report["results"] if r["status"]=="eligible"),
                                             key=rank,reverse=True)]
        checkpoint=Path(tempfile.mkdtemp(prefix="progress-",dir=runner.journal.folder))/"checkpoint.json"
        report["checkpoint"]=str(checkpoint)
        def save():
            state=dict(progress=summary.progress(report,runner.phases,omissions),dependencies=runner.journal.inputs,proof=dict(edits=runner.edit_hash),
                       results=report["results"],ranking=ranking,baseline=baseline,tie_tolerance=args.tie_tolerance)
            state["record_sha256"]=ev.fingerprint(state)
            tmp=checkpoint.with_suffix(".tmp")
            tmp.write_text(json.dumps(state,allow_nan=False),encoding="utf8")
            tmp.replace(checkpoint)
        save()
        print("Resume checkpoint:",checkpoint,file=sys.stderr,flush=True)
        runner.record_prefix=False
    for row, grouped in ([(r, True) for r in ordered] + [(r, False) for r in ordered]):
        if not grouped and report["diagnostics"]=="groups":
            break
        if report["diagnostic_rows"] and row["index"] not in report["diagnostic_rows"]:
            continue
        runner.phases.switch("groups" if grouped else "events",row["index"])
        items = row["edit"]["bundle"]
        key = "remove_group" if grouped else "remove_one"
        done = len(row.setdefault(key,[]))
        trials = [o for o in omissions(items) if ("by" in o)==grouped]
        if done>len(trials) or any(any(old.get(k)!=v for k,v in expected.items())
                                   for old,expected in zip(row[key],trials)):
            raise ValueError("checkpoint omission order changed")
        def check(local,omitted):
            local.remaining()
            remaining = [x for i, x in enumerate(items, 1) if i not in omitted["indices"]]
            try:
                trial = evaluate(local,base,part,{"bundle": remaining},args.lead,track,
                                 baseline,reference,profile)[0] if remaining else {"scores": baseline, "status": "baseline"}
                other = trial["scores"]
                omitted.update(status=trial["status"], scores={k: other[k] for k in ("chart", "midi")})
                omitted["metric_delta_from_baseline"] = trial.get("metric_delta", {})
                if trial.get("comparable", True) and row["comparable"]:
                    omitted["gain_with_change"] = {k: row["scores"][k] - other[k] for k in ("chart", "midi")}
            except (OSError, KeyError, IndexError, TypeError, ValueError, RuntimeError) as error:
                if full and not isinstance(error,ValueError):
                    raise
                omitted.update(status="unavailable", reason=str(error))
            return omitted
        if full and done<len(trials):
            def isolated(trial):
                local=copy.copy(runner)
                local.scopes=runner.scopes.copy()
                local.reused=0
                local.times=dict(analysis=0.0,verification=0.0)
                local.journal=copy.copy(runner.journal)
                local.journal.hits=local.journal.saved=local.journal.stored_hits=local.journal.computed=0
                local.journal.memory={}
                with tempfile.TemporaryDirectory(dir=runner.work) as task:
                    local.work=Path(task)
                    result=check(local,trial)
                return result,local.reused,local.times,local.journal.hits,local.journal.saved,(local.journal.stored_hits,local.journal.computed)
            with ThreadPoolExecutor(max_workers=args.workers) as pool:
                # Bound outstanding work even when an early trial is slow.
                width=2*args.workers
                for offset in range(done,len(trials),width):
                    for result,reused,times,hits,saved,(stored,computed) in pool.map(isolated,trials[offset:offset+width]):
                        row[key].append(result)
                        runner.reused+=reused
                        runner.journal.hits+=hits
                        runner.journal.saved+=saved
                        runner.journal.stored_hits+=stored   # MG-3650
                        runner.journal.computed+=computed
                        for name,value in times.items():
                            runner.times[name]+=value
                    save()
                    print(key,len(row[key]),"/",len(trials),"row",row["index"],file=sys.stderr,flush=True)
        elif not full:
            for omitted in trials[done:]:
                row[key].append(check(runner,omitted))
        # Two-edit interaction: score(AB) - score(A) - score(B) + score(original).
        if not grouped and len(items) == 2 and all("gain_with_change" in o for o in row["remove_one"]):
            row["interaction"] = {key: row["scores"][key] + baseline[key] -
                                  sum(o["scores"][key] for o in row["remove_one"]) for key in ("chart", "midi")}


def compare(baseline, reference, scores, metrics):
    delta = {k: scores[k] - baseline[k] for k in ("chart", "midi")}
    changes = {k: {name: val - reference[k][name] for name, val in metrics[k].items()
                   if name in reference[k] and val != reference[k][name]} for k in metrics}
    comparable = (all(scores[k] == baseline[k] for k in ("chart_coverage", "midi_coverage", "excluded", "basis"))
                  and all(metrics[k].keys() == reference[k].keys() for k in metrics))
    if not scores["hard_gate"]:
        reason = "MIDI hard gate failed"
    elif scores["midi_sha256"] == baseline["midi_sha256"]:
        reason = "identical MIDI"
    elif scores["warnings"] > baseline["warnings"]:
        reason = "additional chart warnings"
    elif not comparable:
        reason = "measurement coverage changed"
    elif min(delta.values()) <= 1e-9:
        reason = "both scores must improve"
    else:
        reason = "eligible"
    coverage_changes = {side:dict(lost=sorted(reference[side].keys()-metrics[side].keys()),
                                  gained=sorted(metrics[side].keys()-reference[side].keys()),
                                  before=baseline[side+"_coverage"],after=scores[side+"_coverage"])
                        for side in ("chart","midi")}
    return dict(scores=scores, delta=delta, metric_delta=changes, status=reason, comparable=comparable,
                coverage_changes=coverage_changes)


def rank(row):
    gains = row["delta"].values()
    return min(gains), sum(gains), -row["index"]


def patch_profile(path, dialect, lane, cli):
    """MG-3618 (F11): the native check (`midigenesis chart-patch-profile`) owns the rules and the refusal reasons;
    this keeps only the profile echo for the report."""
    if path is None:
        return None
    child = subprocess.run([str(cli), "chart-patch-profile", str(path), "--dialect", dialect, "--lane", lane],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL, timeout=30)
    reason = child.stderr.decode("utf-8", "replace").strip().removeprefix("error: ")[:360]
    if child.returncode == 5:
        raise ValueError(reason)
    if child.returncode:
        raise RuntimeError(reason or f"chart-patch-profile failed ({child.returncode})")
    sha = json.loads(child.stdout)["sha256"]
    raw = bounded_file(path, 16384)
    require(digest(raw) == sha, "patch profile changed during validation")
    return {**json.loads(raw, object_pairs_hook=unique), "sha256": sha}


def check_patch(row, added, profile):
    # The caller knows the loaded patch. MIDI alone cannot prove a sample sounded.
    keys = {n["pitch"] for n in added}
    blocked = set()
    if profile:
        blocked = keys.intersection(profile.get("blocked_keys", []))
        if "allowed_keys" in profile:
            blocked.update(keys.difference(profile["allowed_keys"]))
    quiet, unknown = [], set()
    bands = (profile or {}).get("velocity_bands", [])
    for pitch, velocity in sorted({(n["pitch"], n["velocity"]) for n in added if "velocity" in n}):
        probe = next((b for b in bands if b["key"] == pitch and b["low"] <= velocity <= b["high"]), None)
        if not probe:
            if bands:
                unknown.add((pitch, velocity))
        elif probe["db"] < profile["floor_db"]:
            quiet.append(dict(key=pitch, velocity=velocity, db=probe["db"]))
    row["patch_check"] = dict(status="blocked" if blocked or quiet else "unverified",
                              blocked_keys=sorted(blocked), changed_keys=sorted(keys),
                              below_floor=quiet, unmeasured=sorted(unknown))
    if row["status"] == "eligible":
        if blocked:
            row["status"] = "patch key blocked"
        elif quiet:
            row["status"] = "patch velocity below floor"


def near_ties(rows, ranking, tolerance):
    if not ranking:
        return []
    top = rows[ranking[0]-1]["scores"]
    ties = []
    for index in ranking[1:]:
        other = rows[index-1]["scores"]
        gaps = {key: other[key] - top[key] for key in ("chart", "midi")}
        close = [key for key, gap in gaps.items() if abs(gap) <= tolerance]
        if close:
            ties.append(dict(index=index, close_on=close, gaps=gaps, both=len(close) == 2))
    return ties


def diagnostic_options(parser):
    parser.add_argument("--diagnostics",choices=("primary","groups","full"),default="full")
    parser.add_argument("--diagnostic-row",dest="diagnostic_rows",type=int,action="append",
                        help="one-based alternative for follow-up only, repeat to select several")


def review(args):
    start = time.monotonic()
    cap = getattr(args, "max_seconds", 90)  # MG-3641: 900 only for local morph.py CLI runs
    require(cap in (90, 900) and math.isfinite(args.seconds) and 0 < args.seconds <= cap,
            "budget must be in (0,%d] seconds" % cap)
    phases=summary.Phases(start)
    full=getattr(args,"until_complete",False)
    if full:
        require(args.history and not args.scope_only and not args.replay,"--until-complete needs --history and a comparison")
        require(1<=args.workers<=6,"choose 1 to 6 local workers")
    require(args.section >= 1 and (args.lead_section is None or args.lead_section >= 1), "invalid section")
    require(0 <= args.tie_tolerance <= 1, "invalid tie tolerance")
    for path in (args.source, args.edits, args.bin_dir, args.patch_check):
        if path is None:
            continue
        require("holdout" not in str(path.absolute()).lower() and "holdout" not in str(path.resolve()).lower(),
                "restricted input")
    plan = json.loads(bounded_file(ev.safe(args.plan),262144),object_pairs_hook=unique,
                      parse_constant=lambda _:require(False,"nonfinite plan")) if args.plan else {}
    requested = ev.plan_scopes(plan, [], args.lane, args.section)
    require(isinstance(plan.get("kit",{}),dict) and isinstance(plan.get("profiles",{}),dict), "invalid kit")
    require(all(k in ("chart","midi") and 0<=number(v)<=1 for k,v in plan.get("floors",{}).items()),"invalid floors")
    cli = args.bin_dir.resolve() / "midigenesis.exe"
    profiles = {k:patch_profile(ev.safe(v),args.dialect,k,cli) for k,v in plan.get("profiles",{}).items()}
    if args.patch_check:
        require(args.lane not in profiles, "duplicate patch profile")
        profiles[args.lane] = patch_profile(args.patch_check,args.dialect,args.lane,cli)
    profile = profiles.get(args.lane)
    args.source = args.source.resolve()
    original = bounded_file(args.source, 262144)
    require(digest(original) == args.sha256.lower(), "stale source SHA-256")
    edit_bytes = bounded_file(args.edits, getattr(args, "edit_limit", 4 << 20))
    edits = json.loads(edit_bytes, object_pairs_hook=unique,
                       parse_constant=lambda _: require(False, "nonfinite input"))
    require(isinstance(edits, list) and 1 <= len(edits) <= 256, "expected 1..256 explicit edits")
    mode=getattr(args,"diagnostics","full")
    selected=getattr(args,"diagnostic_rows",None)
    require(mode in ("primary","groups","full"),"invalid diagnostics mode")
    if selected is not None:
        require(mode!="primary" and isinstance(selected,list) and selected and
                all(type(i) is int and 1<=i<=len(edits) for i in selected)
                and len(set(selected))==len(selected),"choose unique diagnostic rows within the supplied list")
    report = dict(diagnostics=mode,diagnostic_rows=selected,schema="mg.chart.review/1", source_sha256=digest(original), dialect=args.dialect,
                  weights=args.weights, lead=args.lead, lane=args.lane, section=args.section,
                  budget_seconds=args.seconds, requested=len(edits), results=[], ranking=[],
                  timed_out=False, recommendation=None, decision="retain original")
    report["bound_assumptions"] = ("Hold measured melody terms, arrangement.role_separation and coverage fixed. "
                                   "Independent maximizes remaining terms separately. Joint also limits shared onset metrics and velocity span. "
                                   "This upper bound need not be attainable.")
    report.update(patch_profile=profile, tie_tolerance=args.tie_tolerance,
                  warning="Patch audibility unverified. Key filters cannot verify the loaded instrument or mix.")
    try:
        with tempfile.TemporaryDirectory(prefix="mg-review-") as folder:
            work = Path(folder)
            require(args.credit is None or 0 < len(args.credit) <= 4096, "invalid credit length")
            runner = Review(args.bin_dir.resolve(), start + args.seconds, work, args.dialect, args.weights, args.credit)
            if full:
                runner.deadline=None
                runner.prefix={}
                runner.record_prefix=True
                runner.reused=0
                runner.edit_hash=digest(edit_bytes)
                report.update(budget_seconds=None,workers=args.workers)
            runner.phases=phases
            runner.started = start
            runner.journal = ev.MeasurementCache(args, runner, plan, profiles)
            runner.plan, runner.scopes, runner.profiles = plan, {}, profiles
            report["plan"] = plan
            report["credit_override"] = args.credit is not None
            base = work / "original.mgchart"
            base.write_bytes(original)
            if "occurrence_lock" in plan:
                runner.lock = lock_setup(runner, plan["occurrence_lock"], base)
            part = runner.scope(base, args.lane, args.section)
            if args.scope_only:
                for e in edits:
                    if isinstance(e,dict) and "alternative" in e:
                        e = {"bundle":e["alternative"]["changes"]}
                    requested.update((l,s) for l,s,_ in groups(e,args.section,args.lane))
            for code, section in sorted(requested):
                scope = runner.scope(base,code,section)
                ev.scope_checks(plan, code,section,scope)
            ev.timing_guards(plan,runner.scopes,[],{})
            if args.scope_only:
                return dict(baseline="scope only", source_sha256=digest(original),
                            scopes=[ev.scope_plan(p) for p in runner.scopes.values()])
            lead_section = args.lead_section or args.section
            try:
                pin = part if args.lead == args.lane and lead_section == args.section else runner.extract(
                    base, args.lead, lead_section)
            except ValueError as error:
                if "chart.extract.notes" not in str(error):
                    raise
                raise ValueError(f"Edited lane {args.lane} is readable. Pinned lead {args.lead} in section "
                                 f"{lead_section} has no usable extraction (silent, crossing-only or over limit). "
                                 "Use --lead-section N with sounding interior lead notes.") from error
            report["lead_section"] = lead_section
            track = pin["track"]
            report.update(lead_track=track, locked_count=len(part["request"]["locked_notes"]),
                          scope_sha256=part["request"]["scope_sha256"])
            baseline, reference = runner.score(base, args.lead, track)
            if getattr(args,"reference_midi",None):
                require(baseline["midi_sha256"]==args.midi_sha256.lower(),"original export mismatch")
            report["baseline"] = baseline
            runner.original_tracks = runner.tracks
            runner.original_line = runner.top_line
            runner.original_contacts=summary.contacts(runner.original_tracks)
            runner.seconds_at=ev.event_times(runner.original_tracks["conductor"])
            report["range_policy"] = ev.lane_remarks(plan.get("lane_ranges"), runner.tracks,runner.tracks)
            report["windows"] = ev.contexts(plan, runner.scopes, runner.tracks)
            report["velocity_ceiling"] = ev.velocity_bounds(runner.tracks, part,
                getattr(args, "velocity_selection",range(1,len(part["request"]["notes"])+1)),baseline,plan.get("goal",.9),plan)
            report["goal_check"] = ev.goal_check(baseline,plan.get("goal",.9))
            report["dependence"] = ev.dependence(baseline)
            if plan.get("repeat"):
                repeat, _ = runner.score(base, args.lead, track, fresh=True)
                noop, _, _ = evaluate(runner,base,part,{"morph":{"changes":[{"index":1,
                    "velocity":part["request"]["notes"][0]["velocity"]}]}},args.lead,track,baseline,reference,profile)
                report["control"] = dict(repeated=repeat==baseline, noop_midi=noop["scores"]["midi_sha256"]==baseline["midi_sha256"],
                                         noise={k:repeat[k]-baseline[k] for k in ("chart","midi")})
                require(report["control"]["repeated"] and report["control"]["noop_midi"], "control drift")
            run_rows(runner, report, edits, args, base, part, track, baseline, reference, profile)
            phases.switch("finalize")
            review_audio.assess(plan.get("audio",[]),report,runner)
    except BudgetExpired:
        report["timed_out"] = True
        phases.switch("finalize",phases.index)
    require(original == bounded_file(args.source, 262144), "source changed during review")
    report["ranking"] = [r["index"] for r in sorted(
        (r for r in report["results"] if r["status"] == "eligible"), key=rank, reverse=True)]
    report["distinct_eligible_midi"]=len({r["scores"]["midi_sha256"] for r in report["results"] if r["status"]=="eligible"})
    report["motion_rejections"]=sum(bool(r.get("motion",{}).get("violations")) for r in report["results"])
    gains=[r for r in report["results"] if r.get("dual_gain")]
    report["raw_dual_gains"]=len(gains)
    report["dual_gains_with_motion_flags"]=sum(bool(r["motion"]["violations"]) for r in gains)
    grouped={}
    for index in report["ranking"]:
        row=report["results"][index-1]
        digest_id=row["scores"]["midi_sha256"]
        if digest_id in grouped:
            grouped[digest_id]["aliases"].append(index)
        else:
            grouped[digest_id]=dict(index=index,midi_sha256=digest_id,aliases=[])
    report["distinct_shortlist"]=list(grouped.values())
    report["excluded_only_by_motion"]=sum(r["status"]=="motion limit exceeded" for r in gains)
    report["near_ties"] = near_ties(report["results"], report["ranking"], args.tie_tolerance)
    if report["recommendation"]:
        report["decision"] = "review best completed candidate"
    report["completed"] = len(report["results"])
    ev.finish_report(report)
    if hasattr(runner,"original_tracks") and any(r.get("reason") or r.get("remove_one") or r.get("remove_group")
                                                 for r in report["results"]):
        summary.bind_indices(runner.original_tracks,runner.scopes)
    summary.finish(report,plan.get("goal",.9),getattr(runner,"original_tracks",None))
    require(args.edits.read_bytes()==edit_bytes,"edit input changed during review")
    report["elapsed_seconds"] = round(time.monotonic() - start, 4)
    report["pending"] = len(edits) - report["completed"]
    report["supply"] = "caller-specified edits and supplied takes only"
    rows = report["results"]
    report["outcomes"] = {key: sum(r["outcome"] == key for r in rows)
                          for key in ("scored", "refused", "duplicate", "failed")}
    report["outcomes"]["pending"] = report["pending"]
    planned = sum(len(omissions(r["edit"].get("bundle", []))) for r in rows if "scores" in r)
    done = sum(len(r.get("remove_one", [])) + len(r.get("remove_group", [])) for r in rows)
    report["primary_complete"] = report["pending"] == 0
    report["attribution_complete"] = report["primary_complete"] and done == planned
    def progress(requested, completed):
        return dict(requested=requested, completed=completed, pending=requested-completed)
    individual=sum(len(r["edit"].get("bundle",[])) for r in rows if "scores" in r)
    checked=sum(len(r.get("remove_one",[])) for r in rows)
    report["attribution"] = progress(planned,done)
    report["attribution"]["groups"] = progress(planned-individual,done-checked)
    report["attribution"]["events"] = progress(individual,checked)
    report["seconds"] = {key: round(v, 6) for key, v in runner.times.items()}
    if full:
        report["verified_steps_reused"]=runner.reused
        report["worker_seconds"]=report.pop("seconds")
        report["seconds"]={"wall":report["elapsed_seconds"]}

    else:
        report["seconds"]["other"] = max(0, report["elapsed_seconds"] - sum(runner.times.values()))
    report["progress"]=summary.progress(report,phases,omissions)
    report["requested_work_complete"]=report["progress"]["requested_work_complete"]
    if full:
        require(not report["timed_out"] and report["requested_work_complete"],"incomplete requested review")
    runner.journal.finish(report,args)
    return report


def main():
    if len(sys.argv)==3 and sys.argv[1]=="--progress":
        try:
            record=json.loads(ev.safe(Path(sys.argv[2])).read_bytes(),object_pairs_hook=unique)
            checksum=record.pop("record_sha256")
            require(ev.fingerprint(record)==checksum,"checkpoint damaged")
            print(json.dumps(record["progress"],allow_nan=False))
            return 0
        except (ValueError,KeyError,TypeError,OSError) as error:
            print(json.dumps({"error":str(error)}),file=sys.stderr)
            return 2
    parser = argparse.ArgumentParser(description=__doc__)
    diagnostic_options(parser)
    parser.add_argument("--compact",action="store_true",help="return progress, scope, conflict and score summaries")
    parser.add_argument("source", type=Path)
    parser.add_argument("--sha256", required=True, help="expected SHA-256 of the original file")
    parser.add_argument("--dialect", required=True, choices=("funk", "industrial"))
    parser.add_argument("--weights", required=True)
    parser.add_argument("--lane", required=True)
    parser.add_argument("--section", required=True, type=int)
    parser.add_argument("--lead", required=True, help="fixed pitched lane for both analyses")
    parser.add_argument("--lead-section", type=int, help="section with sounding lead for track lookup")
    parser.add_argument("--edits", required=True, type=Path, help="JSON array of independent explicit edits")
    parser.add_argument("--plan", type=Path)
    parser.add_argument("--scope-only", action="store_true")
    parser.add_argument("--history", type=Path)
    parser.add_argument("--replay", type=Path)
    parser.add_argument("--resume", type=Path)
    parser.add_argument("--credit", help="exact existing export credit for every compared MIDI")
    parser.add_argument("--patch-check", type=Path, help="local JSON patch profile for the edited lane")
    parser.add_argument("--tie-tolerance", type=float, default=0.0001, help="absolute score gap on the 0 to 1 scale")
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--seconds", type=float, default=30)
    mode.add_argument("--until-complete", action="store_true", help="finish all supplied comparisons and omissions with --history")
    parser.add_argument("--workers", type=int,default=4,help="parallel omission checks for --until-complete (1..6)")
    parser.add_argument("--bin-dir", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    try:
        report = review(args)
        if args.compact and "progress" in report:
            report=summary.compact(report)
        print(json.dumps(report, allow_nan=False, separators=(",", ":")))
        return 0 if "baseline" in report else 3
    except (AttributeError, ValueError, RuntimeError, OSError, KeyError, IndexError, TypeError, RecursionError, OverflowError) as error:
        print(json.dumps({"error": str(error), "recommendation": None}), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
