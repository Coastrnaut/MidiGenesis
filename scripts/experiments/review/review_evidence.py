"""Local evidence for supplied MG Chart comparisons. No model or audio engine."""
from collections import Counter, defaultdict
from pathlib import Path
import bisect
import errno
import json
import math
import os
import statistics
import subprocess
import sys
import threading
import time


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


# MG-3618 (F11): hashing and canonical JSON run in `mg_evidence review-serve` (tools/evidence/review_serve.cpp), one
# process per Python process, found in MG_BIN_DIR, the --bin-dir argument or beside this file (mg_offline_experiment).
_SERVER = None
_LOCK = threading.Lock()


def _server():
    global _SERVER
    if _SERVER is None or _SERVER.poll() is not None:
        name = "mg_evidence.exe" if os.name == "nt" else "mg_evidence"
        folders = [os.environ.get("MG_BIN_DIR")]
        folders += [sys.argv[i + 1] for i, a in enumerate(sys.argv[:-1]) if a == "--bin-dir"]
        folders.append(Path(__file__).resolve().parent)
        exe = next((Path(f) / name for f in folders if f and (Path(f) / name).is_file()), None)
        if exe is None:
            raise RuntimeError("mg_evidence not found: set MG_BIN_DIR or pass --bin-dir")
        _SERVER = subprocess.Popen([str(exe), "review-serve"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                   stderr=subprocess.DEVNULL)
    return _SERVER


def _ask(request, path=None):
    line = json.dumps(request, allow_nan=False).encode() + b"\n"
    with _LOCK:
        server = _server()
        server.stdin.write(line)
        server.stdin.flush()
        reply = server.stdout.readline()
    if not reply:
        raise RuntimeError("mg_evidence review-serve stopped")
    reply = json.loads(reply)
    if "error" in reply and reply["kind"] == "missing":
        raise FileNotFoundError(errno.ENOENT, os.strerror(errno.ENOENT), str(path))
    if "error" in reply:
        raise (OSError if reply["kind"] == "io" else ValueError)(reply["error"])
    return reply


def canonical(obj, form="compact-ascii"):
    """obj as json.dumps writes it with sorted keys; form: compact-ascii, compact, indent1, indent2, pretty-unicode, spaced."""
    return _ask(dict(op="canon", form=form, value=obj))["text"]


def fingerprint(obj):
    return _ask(dict(op="canon", form="compact-ascii", value=obj))["sha256"]


def file_hash(path):
    return _ask(dict(op="sha256", path=str(Path(path).absolute())), path)["sha256"]


def bytes_hash(data):
    return _ask(dict(op="sha256", hex=bytes(data).hex()))["sha256"]


def safe(path):
    p = Path(path)
    for item in (p.absolute(), p.resolve()):
        require("holdout" not in str(item).lower(), "restricted input")
    return p


class MeasurementCache:
    """Only trust locally produced JSON measurements (one file per key) for matching binaries and inputs."""
    def __init__(self, args, runner, plan, profile):
        self.folder = safe(args.history) if args.history else None
        if self.folder:
            self.folder.mkdir(parents=True, exist_ok=True)
        self.inputs = dict(source=args.sha256.lower(), weights=args.weights, dialect=args.dialect,
                           lead=args.lead, lead_section=args.lead_section, lane=args.lane, section=args.section,
                           credit=args.credit, profile=fingerprint(profile), plan=fingerprint(plan),
                           build={p.name: file_hash(p) for p in (runner.cli, runner.studio, Path(__file__),
                           Path(__file__).with_name("chart_review.py"), Path(__file__).with_name("review_summary.py"), Path(__file__).with_name("review_audio.py"))})
        self.key = fingerprint(self.inputs)
        self.hits = 0
        self.saved = 0
        self.repaired = 0
        self.memory = {}
        self.replay = bool(args.replay)

    def cached(self, key, compute):
        token = fingerprint([self.key, key])
        path = self.folder / (token + ".json") if self.folder else None
        if token in self.memory:
            self.hits += 1
            return self.memory[token]
        damaged = False
        if path and not self.replay and not path.is_symlink() and path.exists():
            try:
                obj = json.loads(safe(path).read_bytes())
                if fingerprint([token, obj["value"]]) == obj["digest"]:
                    self.hits += 1
                    self.memory[token] = obj["value"]
                    return obj["value"]
            except (OSError, ValueError, TypeError, KeyError):
                pass
            # MG-3621: a damaged entry under a valid-looking name is never trusted; it is replaced below.
            damaged = True
        value = compute()
        self.memory[token] = value
        if path and not self.replay:
            item = dict(value=value, digest=fingerprint([token, value]))
            try:
                if damaged:
                    tmp = path.with_name(path.name + ".repair-" + str(time.time_ns()))
                    with tmp.open("x", encoding="utf-8") as f:
                        json.dump(item, f, allow_nan=False)
                    os.replace(tmp, path)
                    self.repaired += 1
                else:
                    with path.open("x", encoding="utf-8") as f:
                        json.dump(item, f, allow_nan=False)
                self.saved += 1
            except (FileExistsError, PermissionError):
                pass
        return value

    def resume(self, args, report, edits):
        if not args.resume:
            return None
        require(not self.replay, "choose replay or resume")
        record = json.loads(safe(args.resume).read_bytes())
        integrity = record.pop("record_sha256")
        require(fingerprint(record)==integrity, "checkpoint damaged")
        require(record["dependencies"]==self.inputs and record["proof"]["edits"]==file_hash(args.edits)
                and record["tie_tolerance"]==args.tie_tolerance and record["baseline"]==report["baseline"],
                "checkpoint inputs changed")
        rows = record["results"]
        require(len(rows)<=len(edits), "invalid checkpoint count")
        for idx,r in enumerate(rows):
            require(r["edit"] == edits[idx] and r["index"] == idx+1, "checkpoint order changed")
            if isinstance(r["edit"],dict) and "alternative" in r["edit"]:
                ref = r["edit"]["alternative"]
                require(file_hash(safe(ref["path"]))==ref["sha256"], "supplied take changed")
        report["results"].extend(rows)
        report["resumed"] = len(rows)
        # Continue wall-time counters without adding completed rows twice.
        if "progress" in record:
            report["prior_phase_seconds"]=record["progress"]["wall_seconds"]
        return record["ranking"][0] if record["ranking"] else None

    def finish(self, report, args):
        report["cache"] = dict(hits=self.hits, saved=self.saved, dependency_sha256=self.key)
        report["dependencies"] = self.inputs
        report["stop_reason"] = "budget" if report["timed_out"] else "list exhausted"
        proof = dict(inputs=self.inputs, edits=file_hash(args.edits), tolerance=args.tie_tolerance,
                     baseline_measurements=fingerprint(report.get("baseline")), audio=fingerprint(report.get("audio")),
                     controls=report.get("control"),
                     baseline=report.get("baseline", {}).get("midi_sha256"),
                     results=[fingerprint({k: r.get(k) for k in ("index", "edit", "status", "source_sha256",
                              "scores", "delta", "patch_check", "remove_one", "remove_group")}) for r in report["results"]],
                     ranking=report["ranking"])
        report["proof"] = proof
        if args.replay:
            old = json.loads(safe(args.replay).read_bytes())["proof"]
            drift = [k for k in proof if k != "inputs" and old.get(k) != proof[k]]
            drift += ["inputs."+k for k in self.inputs if self.inputs[k] != old["inputs"].get(k)]
            report["replay"] = dict(match=not drift, drift=drift)
            if drift:
                report.update(recommendation=None, decision="retain original: replay drift")
        report["brief"] = (
            f"{report['completed']}/{report['requested']} comparisons completed. "
            f"{len(report['ranking'])} passed both score checks and the configured guards. "
            f"Decision: {report['decision']}. "
            "Keep the same lead, weights, coverage and protected events. "
            "A score increase does not establish an audible improvement. " + report["next_measurement"])
        if self.folder:
            path = self.folder / ("review-" + str(time.time_ns()) + ".json")
            record = dict(report)
            if report.get("recommendation"):
                record["recommendation"] = {k: v for k, v in report["recommendation"].items() if k != "source"}
            record["record_sha256"] = fingerprint(record)
            with path.open("x", encoding="utf-8") as f:
                json.dump(record, f, allow_nan=False)
            report["history_record"] = str(path)


def midi_events(raw, *, capture_order=False):
    """Read only the explicit-status, 480 PPQ SMF subset emitted by chart_smf.cpp."""
    tracks = {}
    offset = 14
    for i in range(int.from_bytes(raw[10:12], "big")):
        require(raw[offset:offset+4] == b"MTrk", "missing MIDI chunk")
        size = int.from_bytes(raw[offset+4:offset+8], "big")
        data = raw[offset+8:offset+8+size]
        require(len(data) == size, "short MIDI chunk")
        offset += size + 8
        j = tick = 0
        name = None
        notes, controls, other = [], [], []
        ordered = {} if capture_order else None
        active = {}

        def integer():
            nonlocal j
            n = 0
            for _ in range(4):
                v = data[j]
                j += 1
                n = (n << 7) + (v & 127)
                if v < 128:
                    return n
            raise ValueError("invalid MIDI length")

        while j < len(data):
            tick += integer()
            status = data[j]
            j += 1
            if status == 255:
                kind = data[j]
                j += 1
                length = integer()
                payload = data[j:j+length]
                j += length
                if kind == 3:
                    name = payload.decode("utf8")
                other.append((tick, status, kind, payload))
                continue
            require(128 <= status < 240, "unexpected MIDI status")
            kind, channel = status >> 4, status & 15
            a = data[j]
            j += 1
            b = 0
            if kind not in (12, 13):
                b = data[j]
                j += 1
            if capture_order and kind in (8,9):
                ordered.setdefault(tick,[]).append((channel+1,"note-on" if kind==9 and b else "note-off",a,b))
            if kind == 9 and b:
                require((channel, a) not in active, "ambiguous MIDI attack")
                active[channel, a] = (tick, b)
            elif kind in (8, 9):
                start, vel = active.pop((channel, a))
                notes.append((start, tick-start, a, vel, channel))
            else:
                other.append((tick, status, a, b))
                if kind in (11, 14):
                    controls.append((tick, a if kind == 11 else -1, b if kind == 11 else a+128*b))
        require(not active and j == size, "invalid MIDI track ending")
        key = name if i else "conductor"
        require(key and key not in tracks, "missing or duplicate track name")
        tracks[key] = dict(notes=sorted(notes), controls=controls, other=other,
                           digest=bytes_hash(data))
        if capture_order:
            tracks[key]["note_order"]=ordered
    require(offset == len(raw), "extra MIDI data")
    return tracks


def state(track, tick):
    previous, following = {}, {}
    for at, number, value in track["controls"]:
        if number not in (7, 11, -1):
            continue
        if at <= tick:
            previous[str(number)] = value
        else:
            following.setdefault(str(number), dict(in_ticks=at-tick, value=value))
    pos = bisect.bisect_right(track["notes"], (tick, math.inf))
    return dict(values=previous, next_control=following,
                next_attack_ticks=track["notes"][pos][0]-tick if pos < len(track["notes"]) else None)


def tuple4(n):
    return (n["start"], n["duration"], n["pitch"], n["velocity"])


def event_id(part, i):
    return fingerprint([part["request"]["scope_sha256"], i, part["request"]["notes"][i-1]])


def location(part, n):
    metres = part["context"]["metres"]
    bar = bisect.bisect_right([m["start"] for m in metres], n["start"])-1
    m = metres[bar]
    return dict(bar=bar+1, beat=1+(n["start"]-m["start"])*m["denominator"]/1920,
                tick=part["begin_tick"]+n["start"])


def resolve(part, lock):
    notes = part["request"]["notes"]
    index = lock.get("index")
    if index is None and "id" in lock:
        index = next((i for i in range(1, len(notes)+1) if event_id(part, i) == lock["id"]), None)
    require(type(index) is int and 1 <= index <= len(notes), "unknown protected event")
    require(lock.get("id", event_id(part, index)) == event_id(part, index), "stale event ID")
    return index


def scope_plan(part):
    req = part["request"]
    return dict(lane=req["lane"], section=req["section"], name=part["section_name"], track=part["track"],
                scope_sha256=req["scope_sha256"], locked=req["locked_notes"],
                events=[dict(index=i, id=event_id(part, i), **location(part, n), **n)
                        for i, n in enumerate(req["notes"], 1)])


def check_fields(notes, after, indices, fields):
    def projected(n):
        return tuple(n["start"]+n["duration"] if f == "release" else n[f] for f in fields)
    # Whole-lane invariants include multiplicity even when attacks are simultaneous.
    require(not (Counter(projected(notes[i-1]) for i in indices) - Counter(map(projected, after))),
            "protected fields changed: " + ",".join(fields))


def verify(part, after, plan, step, mapping=None, removed=()):
    lane, sect = part["request"]["lane"], part["request"]["section"]
    before = part["request"]["notes"]
    allowed = {"start", "duration", "pitch", "velocity", "release"}
    global_fields = plan.get("all_lanes", [])
    require(set(global_fields) <= allowed, "unknown lock field")
    manual = step.get("morph", {}).get("changes", [])
    explicit = mapping is not None or ("morph" in step and "strategy" not in step["morph"])
    expected = [dict(n) for n in before]
    if "velocity_limits" in plan:
        lo,hi = plan["velocity_limits"]
        require(all(lo<=v<=hi for v in (Counter(n["velocity"] for n in after) -
                Counter(n["velocity"] for n in before))), "new velocity outside plan limits")
    if explicit:
        for change in mapping if mapping is not None else manual:
            if "velocity_limits" in plan and "velocity" in change and change["velocity"]!=before[change["index"]-1]["velocity"]:
                require(lo<=change["velocity"]<=hi,"edited velocity outside plan limits")
            expected[change["index"]-1].update(change)
        require(Counter(tuple4(n) for i,n in enumerate(expected,1) if i not in removed) == Counter(map(tuple4,after)), "event mapping changed on readback")
        for change in manual:
            if change["index"] in removed:
                continue
            require(all(expected[change["index"]-1][k] == v for k,v in change.items() if k!="index"),
                    "manual override lost")
    else:
        def stable(n):
            return (n["start"],n["duration"],n["velocity"])
        identities = {stable(n):n for n in after}
        # MG-3644: a replace or generator step may add and remove notes; map only when every note is still there.
        if len(identities) == len(before) and all(stable(n) in identities for n in before):
            expected = [identities[stable(n)] for n in before]
            explicit = True
    if global_fields:
        require(not removed, "global field locks forbid removals")
        if explicit:
            for i,n in enumerate(expected):
                check_fields(before,[n],[i+1],global_fields)
        else:
            require("pitch" not in global_fields, "cannot prove pitch lock on ambiguous simultaneous notes")
            check_fields(before, after, range(1, len(before)+1), global_fields)
    for lock in plan.get("locks", []):
        if (lane, sect) != (lock["lane"], lock["section"]):
            continue
        i = resolve(part, lock)
        require(i not in removed,"cannot remove locked event")
        fields = lock.get("fields", sorted(allowed))
        require(fields and set(fields) <= allowed, "unknown protected field")
        if explicit:
            check_fields(before, [expected[i-1]], [i], fields)
        else:
            require(tuple4(before[i-1]) in map(tuple4, after), "ambiguous protected transformation")
    for rest in plan.get("stops", []):
        if (lane, sect) == (rest["lane"], rest["section"]):
            require(not any(n["start"] < rest["end"] and n["start"]+n["duration"] > rest["start"]
                            for n in after + [dict(n, start=n["start"]-part["begin_tick"])
                                              for n in part["request"]["locked_notes"]]), "protected stop breached")
    return expected if explicit else None


def protected(before, after, changes):
    require(list(before) == list(after), "ordered MIDI routing changed")
    scopes = defaultdict(list)
    for c in changes:
        scopes[c["track"]].append((c["begin"], c["end"]))
    for key, original in before.items():
        new = after[key]
        if key not in scopes:
            require(original["digest"] == new["digest"], "protected chunk changed: " + key)
        else:
            require(original["other"] == new["other"], "controller or metadata changed: " + key)
            def outside(t):
                return [n for n in t["notes"] if not any(a <= n[0] and n[0]+n[1] <= b for a,b in scopes[key])]
            require(outside(original) == outside(new), "protected notes changed: " + key)


def describe(notes):
    if not notes:
        return dict(count=0)
    starts = sorted(n["start"] for n in notes)
    return dict(count=len(notes), low=min(n["pitch"] for n in notes), high=max(n["pitch"] for n in notes),
                mean_velocity=statistics.mean(n["velocity"] for n in notes),
                median_duration=statistics.median(n["duration"] for n in notes),
                median_gap=statistics.median(b-a for a,b in zip(starts, starts[1:])) if len(notes)>1 else None,
                span=max(n["start"]+n["duration"] for n in notes)-starts[0])


def detail(part, after, proposal, plan, step):
    before = part["request"]["notes"]
    omissions=[dict(row,id=event_id(part,row["index"]),original=location(part,row["before"]))
               for row in proposal.get("omissions",[])]
    removed={r["index"] for r in omissions}
    expected = verify(part, after, plan, step, proposal.get("event_changes"),removed)
    events = []
    if expected:
        for i, (a, b) in enumerate(zip(before, expected), 1):
            if tuple4(a) != tuple4(b):
                events.append(dict(index=i, id=event_id(part,i), before=a,
                                   changed_fields=[k for k in ("start","duration","pitch","velocity") if a[k]!=b[k]],
                                   release_delta=b["start"]+b["duration"]-a["start"]-a["duration"],
                                   after=dict(zip(("start","duration","pitch","velocity"), tuple4(b))),
                                   original=location(part,a), location=location(part,b)))
    else:
        for n in proposal["added"]:
            events.append(dict(index=None, after=n, location=location(part,n)))
    differences = _bar_detail(part,after)
    return dict(track=part["track"], begin=part["begin_tick"], end=part["end_tick"],
                scope_sha256=part["request"]["scope_sha256"], events=events, omissions=omissions, policy_targets=proposal.get("policy_target_count",0), bars=differences,
                before=describe(before), after=describe(after))


def event_times(conductor):
    changes = [(0,500000)] + [(tick,int.from_bytes(payload,"big")) for tick,status,kind,payload in conductor["other"]
                             if status==255 and kind==81 and len(payload)==3]
    def seconds(tick):
        return sum((min(tick,end)-start)*tempo for (start,tempo),(end,_) in
                   zip(changes,changes[1:]+[(tick,0)]) if start < tick) / 480000000
    return seconds


def probe_match(profile, entry):
    # A calibrated envelope may describe more than velocity alone. Do not impute absent controls.
    trigger = entry["trigger"]
    if trigger in profile.get("blocked_keys",[]) or not 0<=trigger<=127 or (
            "allowed_keys" in profile and trigger not in profile["allowed_keys"]):
        return "blocked key"
    state_now = entry["attack"]["values"]
    if profile.get("zero_gain_mutes") and any(state_now.get(c)==0 for c in ("7","11")):
        return "controller muted"
    values = dict(duration=entry["duration"], cc7=state_now.get("7"), cc11=state_now.get("11"),
                  bend=state_now.get("-1"), velocity=entry["velocity"], release_ms=entry["release_gap_ms"])
    matches = []
    for band in profile.get("responses",[]):
        if band["key"] != trigger:
            continue
        if all(values[k] is not None and lo<=values[k]<=hi for k,(lo,hi) in band["when"].items()):
            matches.append(band)
    if profile.get("responses"):
        if len(matches)!=1:
            return "unmeasured: ambiguous probes" if matches else "unmeasured performance state"
        entry["response_id"]=matches[0]["id"]
        db = matches[0]["db"]
    else:
        band = next((b for b in profile.get("velocity_bands",[]) if b["key"]==trigger and
                     b["low"]<=entry["velocity"]<=b["high"]),None)
        if not band:
            return "unmeasured velocity"
        db = band["db"]
    entry["probe_db"] = db
    entry["gain_db"] = profile["calibration"]["gain_db"]
    return "below floor" if db < profile["floor_db"] else "within measured band"


def patch_evidence(change, profile, track, kit, seconds, prior):
    result = []
    identity = (profile or {}).get("calibration")
    current = kit.get(change["lane"])
    calibrated = bool(identity and current and all(identity[k] == current.get(k)
                      for k in ("kit","plugin_state","articulation","offset","gain_db","id","date")))
    def diagnostic(note,at,source,index):
        attack = state(source,at)
        release = at+note["duration"]
        nxt = attack["next_attack_ticks"]
        following = None if nxt is None else seconds(at+nxt)
        finish = seconds(release)
        entry = dict(lane=change["lane"], section=change["section"], index=index,
                     written=note["pitch"], velocity=note["velocity"],
                     trigger=note["pitch"]+identity["offset"] if calibrated else None,
                     calibration_id=identity["id"] if calibrated else None,
                     attack=attack, release=state(source,release), duration=note["duration"],
                     attack_seconds=seconds(at),release_seconds=finish,next_attack_seconds=following,
                     release_gap_ms=None if nxt is None else round((following-finish)*1000,6),
                     isolated_until_seconds=finish if following is None else min(finish,following))
        entry["status"] = probe_match(profile,entry) if calibrated else "unmeasured: missing or mismatched calibration"
        return entry
    for event in change["events"]:
        entry = diagnostic(event["after"],event["location"]["tick"],track,event["index"])
        if "before" in event:
            before = diagnostic(event["before"],event["original"]["tick"],prior,event["index"])
            entry["prior_status"] = before["status"]
            entry["prior_probe_db"] = before.get("probe_db")
            entry["response_changed"] = before.get("response_id") != entry.get("response_id")
        result.append(entry)
    return result


def dependence(scores):
    chart, midi = (scores["bounds"][k]["bottlenecks"] for k in ("chart","midi"))
    c, m = ({t["metric"]:t for t in terms} for terms in (chart,midi))
    if not c or not c.keys() <= m.keys():
        return {"status":"unresolved"}
    scale = scores["chart_coverage"]/scores["midi_coverage"]
    if any(abs(m[k]["weight"] - scale*c[k]["weight"]) > 1e-9 or
           abs(m[k]["contribution"] - scale*c[k]["contribution"]) > 1e-9 for k in c):
        return {"status":"shared terms differ"}
    return dict(status="shared weighted terms match on this observation", slope=scale,
                intercept=sum(t["contribution"] for k,t in m.items() if k not in c),
                midi_only=sorted(m.keys()-c.keys()), independent_votes=False)


def explain(row, baseline, changes, goal):
    summary = row["scores"]
    row["thresholds"] = {k:dict(before=baseline[k], after=summary[k], above=summary[k]>goal,
                                 crossed=(baseline[k]>goal)!=(summary[k]>goal)) for k in ("chart","midi")}
    row["dependence"] = dependence(summary)
    old, new = baseline["ranges"], summary["ranges"]
    if old != new:
        prior_ranges = {r["track"]:r for r in old["tracks"]}
        changed = [dict(before=prior_ranges.get(r["track"]),after=r) for r in new["tracks"]
                   if prior_ranges.get(r["track"]) != r]
        row["range_change"] = dict(before=old["applied"], after=new["applied"],
            inferred_before=old["inferred"], inferred_after=new["inferred"], tracks=changed,
            rule="Low tuning uses the fourth qualifying low note on the program, not a single stray.",
            first_violations=[r for r in new["tracks"] if r["first_outside"] and r not in old["tracks"]])
    if baseline.get("key_estimate")!=summary.get("key_estimate"):
        row["key_change"] = {"before":baseline.get("key_estimate"),"after":summary.get("key_estimate")}
    row["evidence"] = changes
    row["weighted_changes"] = marginal_terms(baseline,summary)
    row["velocity_change"] = {k:summary["velocity"][k]-baseline["velocity"][k]
                              for k in ("p5","p95","span") if k in summary["velocity"] and k in baseline["velocity"]}
    row["cliffs"] = [dict(side=k,metric=name,delta=v) for k in ("chart","midi")
                     for name,v in row["metric_delta"][k].items() if abs(v)>=.05]
    row["single_event"] = sum(len(c["events"])+len(c.get("omissions",[])) for c in changes)==1
    row["performance_signature"] = fingerprint([(c["lane"], c["section"], c["after"]) for c in changes])


def finish_report(report):
    scored = [r for r in report["results"] if "scores" in r]
    report["metric_vectors"] = {side:len({fingerprint(r["metric_delta"][side]) for r in scored})
                                for side in ("chart","midi")}
    report["unique_score_pairs"] = len({(r["scores"]["chart"],r["scores"]["midi"]) for r in scored})
    summaries = defaultdict(list)
    for row in scored:
        row["default_lane"] = report["lane"]
        row["localized_effects"] = local_effects(row)
        local_warnings(row)
        row["context_changes"] = [
            dict(label=cur["label"], attack_delta=cur["count"]-old["count"],
                 overlap_delta=cur["overlap"]-old["overlap"],
                 mean_velocity_delta=(cur["mean_velocity"]-old["mean_velocity"]
                                      if cur["count"] and old["count"] else None))
            for old,cur in zip(report["windows"],row["windows"])]
        summaries[row["performance_signature"]].append(row["index"])
        if row.get("single_event") and row.get("cliffs"):
            row["cliff_warning"] = "One changed event coincides with a metric jump. Inspect the named metric before extrapolating."
    report["same_performance_summary"] = [v for v in summaries.values() if len(v)>1]
    by_midi = defaultdict(list)
    for r in scored:
        by_midi[r["scores"]["midi_sha256"]].append(r["index"])
    report["counts"] = dict(evaluated=len(scored), distinct_midi=len(by_midi),
        distinct_changed_midi=len(set(by_midi)-{report.get("baseline",{}).get("midi_sha256")}),
        distinct_sources=len({r["source_sha256"] for r in scored}), eligible=len(report["ranking"]),
        distinct_eligible_midi=len({r["scores"]["midi_sha256"] for r in scored if r["status"]=="eligible"}),
        linked=sum(isinstance(r["edit"],dict) and "bundle" in r["edit"] for r in scored),
        supplied=sum("alternative" in r["edit"] for r in scored))
    report["leader_changes"] = []
    leader = None
    for row in scored:
        if row["status"]!="eligible":
            continue
        pair = row["delta"].values()
        order = (min(pair),sum(pair))
        if leader is None or order>leader:
            leader=order
            report["leader_changes"].append(dict(index=row["index"],delta=row["delta"],
                previous_run=row["index"]<=report.get("resumed",0), seconds=row["finished_seconds"]))
    report["identical_exports"] = [ids for ids in by_midi.values() if len(ids)>1]
    for tie in report["near_ties"]:
        a,b = (report["results"][i-1] for i in (report["ranking"][0],tie["index"]))
        tie["different_performance_summary"] = a["performance_signature"]!=b["performance_signature"]
        tie["different_midi"] = a["scores"]["midi_sha256"]!=b["scores"]["midi_sha256"]
    performance_groups(report, scored)
    report["next_measurement"] = ("Compare the changed phrase against the return with matched audio."
                                  if report["ranking"] else "Inspect fixed metric gaps, refusals and coverage before repeating.")

def validate_motion(plan):
    rules=plan.get("motion",{})
    require(isinstance(rules,dict),"motion must map lane names or * to limits")
    for lane,limits in rules.items():
        require((lane=="*" or lane.isalnum()) and isinstance(limits,dict) and limits,
                "expected a lane and motion limits")
        for key,v in limits.items():
            require(key in ("max_start_ms","max_release_ms","min_duration_ratio","max_duration_ratio","max_velocity_delta") and
                    type(v) in (float,int) and math.isfinite(v) and v>=0,"invalid motion limit")
        require(limits.get("min_duration_ratio",0)<=1<=limits.get("max_duration_ratio",1),
                "duration limits must allow the unchanged performance")


def motion_check(changes, tracks, rules):
    seconds=event_times(tracks["conductor"])
    result=dict(max_start_ms=0.,max_release_ms=0.,max_velocity_delta=0,min_duration_ratio=None,max_duration_ratio=None,
                violations=0,first=None)
    for scope in changes:
        limits={**rules.get("*",{}),**rules.get(scope["lane"],{})}
        require(not limits or not scope.get("omissions"),"motion limits cannot verify removed events")
        for event in scope["events"]:
            before=event.get("before")
            if before is None:
                require(not limits,"motion limits require original event identity")
                continue
            after=event["after"]
            a,b=(scope["begin"]+n["start"] for n in (before,after))
            off1,off2=a+before["duration"],b+after["duration"]
            shift=(seconds(b)-seconds(a))*1000
            release=(seconds(off2)-seconds(off1))*1000
            ratio=after["duration"]/before["duration"]
            velocity_delta=after["velocity"]-before["velocity"]
            event["motion"]=dict(start_ms=shift,release_ms=release,duration_ratio=ratio,velocity_delta=velocity_delta)
            for key,value in (("max_velocity_delta",abs(velocity_delta)),("max_start_ms",abs(shift)),("max_release_ms",abs(release)),
                              ("min_duration_ratio",ratio),("max_duration_ratio",ratio)):
                choose=min if key.startswith("min") else max
                result[key]=value if result[key] is None else choose(result[key],value)
                if key in limits and abs(choose(value,limits[key])-limits[key])>1e-8:
                    result["violations"]+=1
                    if not result["first"]:
                        result["first"]=dict(lane=scope["lane"],section=scope["section"],index=event["index"],
                                             tick=a,field=key,limit=limits[key],actual=value)
    return result


def plan_scopes(plan, edits, lane, section):
    require(isinstance(plan, dict) and set(plan) <= {"hypothesis","goal","locks","stops","all_lanes","track_activity",
            "windows","repeat","kit","audio","profiles","require_measured","max_warnings","floors","lane_ranges","velocity_limits","motion","timing_links","keep_beat_slots","keep_control_order"},
            "unrecognized plan field")
    require(isinstance(plan.get("hypothesis",""),str), "invalid hypothesis")
    readings=plan.get("track_activity",[])
    require(isinstance(readings,list) and len(readings)<=2048,"expected a bounded list of track readings")
    for r in readings:
        require(isinstance(r,dict) and set(r)=={"track","kit","mix","midi_sha256","start_seconds","end_seconds","peak_dbfs"}
                and all(isinstance(r[k],str) and r[k] for k in ("track","kit","mix","midi_sha256"))
                and len(r["midi_sha256"])==64 and all(c in "0123456789abcdef" for c in r["midi_sha256"])
                and all(type(r[k]) in (int,float) and math.isfinite(r[k]) for k in ("start_seconds","end_seconds","peak_dbfs"))
                and 0<=r["start_seconds"]<r["end_seconds"],"invalid track reading")
    goal = plan.get("goal",.9)
    require(type(goal) in (int,float) and 0<=goal<=1, "use a goal from zero to one")
    for key in ("repeat","require_measured"):
        require(type(plan.get(key, False)) is bool, "invalid flag")
    require(set(plan.get("all_lanes", [])) <= {"start","release","duration","velocity","pitch"}, "invalid global lock")
    validate_motion(plan)
    limits = plan.get("velocity_limits", [1,127])
    require(isinstance(limits,list) and len(limits)==2 and all(type(v) is int for v in limits)
            and 1<=limits[0]<=limits[1]<=127, "invalid velocity limits")
    scopes = {(lane,section)}
    for key in ("locks","stops","windows"):
        require(isinstance(plan.get(key,[]),list), "expected a list for "+key)
        for item in plan.get(key,[]):
            require(isinstance(item,dict) and isinstance(item["lane"],str) and
                    type(item["section"]) is int and item["section"]>0, "invalid review location")
            scopes.add((item["lane"], item["section"]))
    require(isinstance(plan.get("audio",[]),list), "audio must be an array")
    require(type(plan.get("max_warnings",0)) is int and plan.get("max_warnings",0)>=0, "invalid warning limit")
    ranges=plan.get("lane_ranges",{})
    require(isinstance(ranges,dict), "lane_ranges must map exact track names to written pitch intervals")
    for name,pair in ranges.items():
        require(name and name!="conductor" and isinstance(pair,list) and len(pair)==2 and
                all(type(v) is int for v in pair) and 0<=pair[0]<=pair[1]<=127, "invalid lane range")
    links=plan.get("timing_links",[])
    require(isinstance(links,list) and len(links)<=512,"invalid timing links")
    for link in links:
        require(isinstance(link,dict) and set(link)=={"kind","from","to"} and
                link["kind"] in ("unison","gap"),"expected unison or gap link")
        for ref in (link["from"],link["to"]):
            require(isinstance(ref,dict) and set(ref)<={"lane","section","index","id"} and
                    isinstance(ref.get("lane"),str) and ref["lane"].isalnum() and
                    type(ref.get("section")) is int and ref["section"]>0,"invalid timing reference")
            scopes.add((ref["lane"],ref["section"]))
    for key in ("keep_beat_slots","keep_control_order"):
        require(type(plan.get(key,False)) is bool,"expected timing protection flag")
    return scopes


def timing_guards(plan,scopes,changes,tracks):
    if not (plan.get("timing_links") or plan.get("keep_beat_slots") or plan.get("keep_control_order")):
        return
    events={}
    for c in changes:
        part=scopes[c["lane"],c["section"]]
        for row in c.get("omissions",[]):
            events[c["lane"],c["section"],row["index"]]=None
        for e in c["events"]:
            require(e.get("index") and "before" in e,"timing protection needs original event identity")
            old,new=e["before"],e["after"]
            events[c["lane"],c["section"],e["index"]]=new
            if plan.get("keep_beat_slots"):
                def slot(n):
                    loc=location(part,n)
                    return loc["bar"],math.floor(loc["beat"])
                require(slot(old)==slot(new),"attack crossed a written beat")
            if plan.get("keep_control_order"):
                for tick,_,_ in tracks[c["track"]]["controls"]:
                    for a,b in ((old["start"],new["start"]),
                                (old["start"]+old["duration"],new["start"]+new["duration"])):
                        if a!=b:
                            require(not min(a,b)<=tick-c["begin"]<=max(a,b),"control or bend order would change")
    def times(ref):
        key=ref["lane"],ref["section"]
        part=scopes[key]
        i=resolve(part,ref)
        note=part["request"]["notes"][i-1]
        after=events.get((*key,i),note)
        require(after is not None,"removed timing anchor")
        return [(part["begin_tick"]+n["start"],n["duration"]) for n in (note,after)]
    for link in plan.get("timing_links",[]):
        require(link["from"]!=link["to"],"duplicate timing anchor")
        first,second=times(link["from"]),times(link["to"])
        gap=link["kind"]=="gap"
        spans=[b[0]-a[0]-(a[1] if gap else 0) for a,b in zip(first,second)]
        require(spans[0]>=0 if gap else spans[0]==0,"invalid original timing link")
        require(spans[0]==spans[1],"protected timing link changed")


def scope_checks(plan, lane, section, part):
    notes = part["request"]["notes"]
    for lock in plan.get("locks",[]):
        if (lane,section)==(lock["lane"],lock["section"]):
            resolve(part,lock)
            require(set(lock)<= {"lane","section","index","id","fields"} and
                    set(lock.get("fields",["start"])) <= {"start","release","duration","velocity","pitch"},
                    "unsupported lock")
    for stop in plan.get("stops",[]):
        if (lane,section)==(stop["lane"],stop["section"]):
            require(0<=stop["start"]<stop["end"]<=part["end_tick"]-part["begin_tick"],"invalid stop")
    verify(part,notes,plan,{"morph":{"changes":[]}})


def contexts(plan, scopes, data):
    windows = []
    for item in plan.get("windows",[]):
        part = scopes[item["lane"],item["section"]]
        start,end = part["begin_tick"], part["end_tick"]
        selected = data[part["track"]]["notes"]
        active = [n for n in selected if start<=n[0]<end]
        surrounding = sum(start<=n[0]<end for name,v in data.items() if name!=part["track"] for n in v["notes"])
        windows.append(dict(label=item.get("label",part["section_name"]),lane=item["lane"],section=item["section"],
                            other_attacks_per_bar=surrounding/len(part["context"]["metres"]),
                            count=len(active), mean_velocity=statistics.mean(n[3] for n in active) if active else None,
                            overlap=sum(any(a < t+d and a+length > t for name,v in data.items()
                                if name!=part["track"] for a,length,*_ in v["notes"]
                                if start<=a<end) for t,d,*_ in active[:256]), overlap_observed=min(len(active),256)))
    return windows


def lane_remarks(policy, original, current):
    if not policy:
        return {"status":"not configured","introduced":0,"tracks":[]}
    seconds=event_times(current["conductor"])
    tracks=[]
    for name,(lo,hi) in policy.items():
        require(name in original and name in current, "unknown policy track: "+name)
        def violations(data):
            return Counter((t,p) for t,d,p,v,ch in data[name]["notes"] if not lo<=p<=hi)
        before,after=violations(original),violations(current)
        new=sorted((after-before).elements())
        tracks.append(dict(track=name,low=lo,high=hi,baseline=sum(before.values()),candidate=sum(after.values()),
                           introduced=len(new),resolved=sum((before-after).values()),
                           first_seconds=seconds(min(after)[0]) if after else None,
                           highest=max((p for t,p in after),default=None),lowest=min((p for t,p in after),default=None),
                           new_events=[dict(tick=t,seconds=seconds(t),pitch=p) for t,p in new[:64]]))
    return dict(status="checked",introduced=sum(t["introduced"] for t in tracks),tracks=tracks)


def goal_check(summary, goal):
    out = {}
    for side, bound in summary["bounds"].items():
        losses = dict(bound["constraint_gaps"])
        losses.update({v["metric"]:v["gap"] for v in bound["bottlenecks"] if v["fixed"]})
        out[side] = dict(goal=goal, strict_goal_blocked=bound["joint_upper_bound"]<=goal,
                         margin=bound["joint_upper_bound"]-goal,
                         constraints=sorted(losses.items(),key=lambda x:-x[1]))
    return out


def _union(pairs):
    intervals = []
    for start,end in sorted(pairs):
        if start >= end:
            continue
        if intervals and start <= intervals[-1][1]:
            intervals[-1][1] = max(intervals[-1][1],end)
        else:
            intervals.append([start,end])
    return intervals


def _silence(start,end,playing):
    cursor = start
    for lo,hi in playing:
        if cursor < lo:
            yield cursor,lo
        cursor = max(cursor,hi)
    if cursor < end:
        yield cursor,end


def _bar_detail(part, after):
    # Use the sounding union. Two simultaneous notes must not double the occupied time.
    start = part["begin_tick"]
    length = part["end_tick"]-start
    locks = [dict(n,start=n["start"]-start) for n in part["request"]["locked_notes"]]
    bounds = [m["start"] for m in part["context"]["metres"]] + [length]
    def measure(notes):
        output = []
        for a,b in zip(bounds,bounds[1:]):
            spans = [(max(a,n["start"]),min(b,n["start"]+n["duration"])) for n in notes+locks
                     if n["start"] < b and n["start"]+n["duration"] > a]
            active = _union(spans)
            occupied = sum(y-x for x,y in active)
            attacks = [n for n in notes+locks if a <= n["start"] < b]
            values = [n["velocity"] for n in attacks]
            output.append((dict(describe(attacks), velocity_span=max(values)-min(values) if values else 0,
                                occupied_ticks=occupied, overlap_ticks=sum(y-x for x,y in spans)-occupied,
                                rest_ticks=b-a-occupied), active))
        return output
    differences = []
    for i,((a,x),(b,y)) in enumerate(zip(measure(part["request"]["notes"]),measure(after))):
        intrusions = []
        j = 0
        for lo,hi in _silence(bounds[i],bounds[i+1],x):
            while j<len(y) and y[j][1]<=lo:
                j+=1
            k=j
            while k<len(y) and y[k][0]<hi:
                intrusions.append([max(lo,y[k][0]),min(hi,y[k][1])])
                k+=1
        if a != b or x != y:
            differences.append(dict(bar=i+1, before=a,after=b,
                velocity_drop=a.get("mean_velocity",0)-b.get("mean_velocity",0),
                span_loss=a["velocity_span"]-b["velocity_span"], lost_attacks=max(0,a["count"]-b["count"]),
                overlap_gain=b["overlap_ticks"]-a["overlap_ticks"], occupied_rests=intrusions,
                lost_rest_ticks=sum(v-u for u,v in intrusions)))
    return differences


def _shape(row):
    # Sparse, source-indexed deltas distinguish performances with equal summary statistics.
    vector = {}
    for c in row["evidence"]:
        if c.get("omissions"):
            return None
        for event in c["events"]:
            if not event.get("id"):
                return None
            a,b = event["before"],event["after"]
            vector[event["id"]] = tuple(b[k]-a[k] for k in ("pitch","start","duration","velocity"))
    return vector


def _difference(left,right,limit=False):
    if left is None or right is None:
        return None
    peaks = [0,0,0,0]
    for origin, other in ((left,right),(right,left)):
        for key,value in origin.items():
            if origin is right and key in left:
                continue
            comp = other.get(key,(0,0,0,0))
            for j in range(4):
                peaks[j] = max(peaks[j],abs(value[j]-comp[j]))
                if limit and peaks[j]>(0,3,5,2)[j]:
                    return None
    return dict(zip(("pitch","start_ticks","duration_ticks","velocity"),peaks))


def performance_groups(report, scored):
    vectors = {r["index"]:_shape(r) for r in scored}
    clusters = []
    for row in scored:
        n = row["index"]
        for group in clusters:
            if _difference(vectors[group[0]],vectors[n],True) is not None:
                group.append(n)
                break
        else:
            clusters.append([n])
    report["near_duplicate_groups"] = [group for group in clusters if len(group)>1]
    report["contrasting_ties"] = []
    for tie in report["near_ties"]:
        a,b = vectors[report["ranking"][0]], vectors[tie["index"]]
        tie["maximum_difference"] = _difference(a,b)
        if tie["both"] and tie["different_midi"] and _difference(a,b,True) is None:
            report["contrasting_ties"].append(tie["index"])


def local_effects(row):
    effects = []
    events = [(c,e) for c in row["evidence"] for e in c["events"]]
    events.extend((c,dict(index=o["index"],location=o["original"])) for c in row["evidence"]
                  for o in c.get("omissions",[]))
    def locations(chosen):
        return [dict(lane=c["lane"],section=c["section"],index=e.get("index"),**e["location"])
                for c,e in chosen]
    if len(events)==1 and "bundle" not in row["edit"]:
        effects.append(dict(scope="single edit",events=locations(events),gain=row["delta"],
                            metric_delta=row["metric_delta"]))
    if "bundle" in row["edit"]:
        bundle = row["edit"]["bundle"]
        for check in row.get("remove_group",[])+row.get("remove_one",[]):
            if "gain_with_change" not in check:
                continue
            edits = [bundle[i-1] for i in check["indices"]]
            targets = [(c,e) for c,e in events if any(
                (item.get("lane",row.get("default_lane")),item["section"])==(c["lane"],c["section"])
                and ("policy" in item or item.get("index")==e["index"] or item.get("id")==e.get("id",""))
                for item in edits)]
            contributions = {}
            for side, full in row["metric_delta"].items():
                without = check["metric_delta_from_baseline"].get(side,{})
                contributions[side] = {m:full.get(m,0)-without.get(m,0) for m in sorted(set(full)|set(without))
                                       if full.get(m,0)!=without.get(m,0)}
            label="policy" if any("policy" in item for item in edits) else "attack"
            effects.append(dict(scope=check.get("by",label),indices=check["indices"],
                                events=locations(targets), unchanged=not targets, gain=check["gain_with_change"],metric_delta=contributions))
    return effects


def local_warnings(row):
    bars = []
    for c in row["evidence"]:
        for item in c["bars"]:
            bars.append(dict(lane=c["lane"],section=c["section"],**item))
        for probe in c["patch_evidence"]:
            if probe["status"] in ("blocked key","below floor","controller muted"):
                event = next((e for e in c["events"] if e["index"]==probe["index"]),None)
                if not event:
                    continue
                bar = event["location"]["bar"]
                entry = next((v for v in bars if (v["lane"],v["section"],v["bar"])==(c["lane"],c["section"],bar)),None)
                if entry is None:
                    entry = dict(lane=c["lane"],section=c["section"],bar=bar)
                    bars.append(entry)
                entry.setdefault("at_risk",[]).append(probe["index"])
    def risks(b):
        return (len(b.get("at_risk",[])),b.get("lost_attacks",0),b.get("lost_rest_ticks",0),
                max(0,b.get("velocity_drop",0)),max(0,b.get("span_loss",0)),max(0,b.get("overlap_gain",0)))
    row["worst_bar"] = max((b for b in bars if any(risks(b))),key=risks,default=None)
    row["bar_summary"] = dict(changed=len(bars),bars_with_flags=sum(any(risks(b)) for b in bars),
        mean_velocity_drop=statistics.mean(b.get("velocity_drop",0) for b in bars) if bars else 0,
        bars_losing_attacks=sum(b.get("lost_attacks",0)>0 for b in bars),
        occupied_rest_ticks=sum(b.get("lost_rest_ticks",0) for b in bars))


def velocity_snapshot(tracks):
    by_track = {k:[v for _,_,_,v,ch in t["notes"] if ch != 9] for k,t in tracks.items()}
    values = sorted(v for notes in by_track.values() for v in notes)
    if len(values)<4:
        return {"count":len(values)}
    lo,hi = (values[len(values)*p//100] for p in (5,95))
    return dict(count=len(values),p5=lo,p95=hi,span=hi-lo,
                edges={key:{name:values.count(val) for name,values in by_track.items() if val in values}
                       for key,val in (("p5",lo),("p95",hi))})


def velocity_bounds(tracks, part, selected, baseline, goal, plan=None):
    plan=plan or {}
    lo,hi=plan.get("velocity_limits",[1,127])
    selected=set(selected)
    requested=len(selected)
    if "velocity" in plan.get("all_lanes",[]):
        selected.clear()
    for lock in plan.get("locks",[]):
        if (lock["lane"]==part["request"]["lane"] and lock["section"]==part["request"]["section"]
                and "velocity" in lock.get("fields",["velocity"])):
            selected.discard(resolve(part,lock))
    # Every attainable pair of order statistics can be bounded by putting
    # some editable attacks at minimum velocity and all remaining ones at maximum.
    fixed = sorted(v for track in tracks.values() for _,_,_,v,ch in track["notes"] if ch!=9)
    total = len(fixed)
    if total<4:
        return {"status":"insufficient pitched observations"}
    varied = 0
    # Keep the unchanged input reachable even when a selected attack is outside
    # the requested limits. This relaxation can overstate remaining headroom.
    lower,upper=lo,hi
    if part["context"]["channel"] != 9:
        for i in selected:
            velocity = part["request"]["notes"][i-1]["velocity"]
            lower,upper=min(lower,velocity),max(upper,velocity)
            j = bisect.bisect_left(fixed,velocity)
            if j == len(fixed) or fixed[j]!=velocity:
                return {"status":"unresolved pitched population"}
            fixed.pop(j)
            varied += 1
    low_rank, high_rank = total*5//100, total*95//100

    a,b=bisect.bisect_left(fixed,lower),bisect.bisect_left(fixed,upper)
    def value(rank, low_count):
        if rank<a:
            return fixed[rank]
        if rank<a+low_count:
            return lower
        if rank<b+low_count:
            return fixed[rank-low_count]
        if rank<b+varied:
            return upper
        return fixed[rank-varied]

    best_span = max(value(high_rank,i)-value(low_rank,i) for i in range(varied+1))
    stats = baseline["velocity"]
    result = dict(eligible_attacks=varied, requested=requested, excluded=requested-varied,
                  velocity_limits=[lo,hi], relaxed_limits=[lower,upper], minimum_p5=value(low_rank,varied), maximum_p95=value(high_rank,0),
                  maximum_joint_span=best_span, observed_span=stats["span"])
    for side in ("chart","midi"):
        terms = baseline["bounds"][side]["bottlenecks"]
        term = next((t for t in terms if t["metric"]=="expression.velocity_range"), None)
        if not term or term["target"] is not None or abs(term["value"] - stats["span"]/127)>1e-9:
            result[side] = {"status":"unverified pitched population or weighting"}
            continue
        cap = baseline[side]+(best_span-stats["span"])*term["weight"]/127
        locked={t["metric"]:t["gap"] for t in terms if t["metric"] in
                ("rhythm.syncopation","rhythm.meter_coherence","expression.microtiming")}
        optimistic=1-sum(locked.values())-(1-best_span/127)*term["weight"]
        result[side] = dict(upper_bound=cap, strict_goal_blocked=cap<=goal,
                            fixed_onsets=dict(upper_bound=optimistic, fixed_losses=locked,
                                strict_goal_blocked=optimistic<=goal,
                                condition="Same pitched population, velocity scope, timing metrics and coverage. Other terms ideal."), no_span_headroom=best_span==stats["span"],
                            condition="Only velocity range varies. Other contributions and coverage stay fixed.")
    return result


def marginal_terms(before,after):
    result = {}
    for side in ("chart","midi"):
        prior = {t["metric"]:t["contribution"] for t in before["bounds"][side]["bottlenecks"]}
        new = {t["metric"]:t["contribution"] for t in after["bounds"][side]["bottlenecks"]}
        result[side] = sorted((dict(metric=k, before=prior.get(k), after=new.get(k),
                                   delta=new.get(k,0)-prior.get(k,0)) for k in sorted(prior.keys()|new.keys())
                               if new.get(k)!=prior.get(k)), key=lambda x:-abs(x["delta"]))
    return result


def history_summary(path):
    record = json.loads(safe(path).read_bytes())
    require(record.pop("record_sha256")==fingerprint(record), "record integrity check failed")
    return {k:record.get(k) for k in ("plan","source_sha256","lead_track","dependencies","stop_reason",
            "requested","completed","outcomes","ranking","decision","next_measurement","brief")}



# ---- F16 (MG-3623): per-metric explanations of one comparison (two `suggest --json` reports) ----

TIMING_TERMS = ("rhythm.meter_coherence", "rhythm.syncopation", "expression.microtiming")


def _side_terms(report, side):
    s = report[side]
    return {k: v for k, v in s["terms"].items()}, set(s.get("known", {})), s.get("unknown", {})


def onset_shifts(before_raw, after_raw):
    """Pair notes per track in order (same counts only) and list every onset that moved, in ticks."""
    import score_audit
    ppq, old, meters = score_audit.read_smf(before_raw)
    _, new, _ = score_audit.read_smf(after_raw)
    if len(old) != len(new) or any(len(a["notes"]) != len(b["notes"]) for a, b in zip(old, new)):
        return None
    num, den = (meters[0][1], meters[0][2]) if meters else (4, 4)
    beat = ppq * 4 // den
    bar = beat * num

    def grid(t):  # syncopation weakness (1 - w) and on-beat flag, as the scorer defines them
        pos = t % bar
        w = 1.0 if pos == 0 else .75 if pos % beat == 0 else .5 if pos % (beat // 2) == 0 \
            else .25 if pos % (beat // 4) == 0 else .1
        return 1 - w, pos % beat == 0, t % max(1, beat // 4) != 0
    moved = []
    for a, b in zip(old, new):
        for x, y in zip(sorted(a["notes"], key=lambda n: (n[0], n[2])), sorted(b["notes"], key=lambda n: (n[0], n[2]))):
            if x[0] != y[0]:
                gb, ga = grid(x[0]), grid(y[0])
                moved.append(dict(track=a["name"], before=x[0], after=y[0], ticks=y[0] - x[0], pitch=y[2],
                                  weakness=[gb[0], ga[0]], on_beat=[gb[1], ga[1]], off_grid=[gb[2], ga[2]]))
    return dict(ppq=ppq, moved=moved)


KEYMAP_SCHEMA = "mg.kit.keymap/1"


def read_keymap(data):
    """A versioned kit key map (schema mg.kit.keymap/1): {"schema": ..., "lanes": {"<lane code or track name>":
    {"shift": 0, "ranges": [[40, 72]], "keys": [60], "probed": [[12, 100]]}}}. trigger = written key + shift. A note
    sounds when its trigger lies in a range (inclusive) or in keys. A trigger outside 0..127 is silent. When "probed"
    is given, a trigger outside every probed range is unknown rather than silent. The review never reads DAW files."""
    require(isinstance(data, dict) and data.get("schema") == KEYMAP_SCHEMA and set(data) <= {"schema", "lanes", "note", "sources"}
            and isinstance(data.get("lanes"), dict), "keymap: expected schema %s with lanes" % KEYMAP_SCHEMA)
    key = lambda k: type(k) is int and 0 <= k <= 127
    span = lambda r: isinstance(r, list) and len(r) == 2 and all(map(key, r)) and r[0] <= r[1]
    lanes = {}
    for lane, spec in data["lanes"].items():
        require(isinstance(lane, str) and lane and isinstance(spec, dict)
                and set(spec) <= {"shift", "ranges", "keys", "probed"}, "keymap: lane %r: unknown fields" % lane)
        shift, keys = spec.get("shift", 0), spec.get("keys", [])
        ranges, probed = spec.get("ranges", []), spec.get("probed")
        require(type(shift) is int and -127 <= shift <= 127 and isinstance(keys, list) and all(map(key, keys))
                and isinstance(ranges, list) and all(map(span, ranges))
                and (probed is None or isinstance(probed, list) and all(map(span, probed))),
                "keymap: lane %r: shift -127..127, ranges [[low, high]], keys and probed 0..127" % lane)
        lanes[lane] = dict(shift=shift, ranges=[tuple(r) for r in ranges], keys=set(keys),
                           probed=None if probed is None else [tuple(r) for r in probed])
    return lanes


def key_state(spec, written):
    """'ok', 'silent' or 'unknown' for one written key on one lane."""
    t = written + spec["shift"]
    if not 0 <= t <= 127:
        return "silent"
    if t in spec["keys"] or any(lo <= t <= hi for lo, hi in spec["ranges"]):
        return "ok"
    if spec["probed"] is not None and not any(lo <= t <= hi for lo, hi in spec["probed"]):
        return "unknown"
    return "silent"


SILENT_RULE = ("owner decision 140 (A, must sound): a note moved onto a key or range the kit does not sound needs an "
               "MG-3608 audibility receipt for its cell, or the title is not strict")


_EVENTS = {}   # MG-3641: note_events by file bytes (a batch reads O once per rule and candidate); at most 64 files


def note_events(raw):
    """Every note per track (see _note_events); memoised by the file bytes, each caller gets its own copy (the events
    are flat dicts of ints, strings and None)."""
    key = bytes(raw)
    if key not in _EVENTS:
        if len(_EVENTS) >= 64:
            _EVENTS.pop(next(iter(_EVENTS)))
        _EVENTS[key] = _note_events(key)
    return [dict(e) for e in _EVENTS[key]]


def _note_events(raw):
    """Python mirror of `midigenesis events` (src/midi/note_events.cpp): every note per track in note-on order, an
    unterminated note ending at the track's last tick, and id = first 16 hex of the SHA-256 of (name \x1f onset \x1f pitch
    \x1f occurrence), occurrence counting the track's notes with the same onset and pitch. cc7 and cc11 are the
    track's controller values on the note's channel in effect at its attack (None when never set)."""
    import score_audit
    import struct
    if raw[:4] != b"MThd":
        raise ValueError("not a Standard MIDI File")
    length, _, count, _ = struct.unpack(">IHHH", raw[4:14])
    pos, out = 8 + length, []
    for ti in range(count):
        require(raw[pos:pos + 4] == b"MTrk", "missing MTrk chunk")
        size = struct.unpack(">I", raw[pos + 4:pos + 8])[0]
        data, i, tick, status = raw[pos + 8:pos + 8 + size], 0, 0, 0
        pos += 8 + size
        name, notes, held, cc = None, [], {}, {}
        while i < len(data):
            delta, i = score_audit._vlq(data, i)
            tick += delta
            if data[i] & 0x80:
                status = data[i]
                i += 1
            if status == 0xFF:
                kind = data[i]
                n, i = score_audit._vlq(data, i + 1)
                if kind == 3 and name is None:
                    name = bytes(data[i:i + n])
                i += n
                continue
            if status in (0xF0, 0xF7):
                n, i = score_audit._vlq(data, i)
                i += n
                continue
            hi, ch = status & 0xF0, status & 0x0F
            width = 1 if hi in (0xC0, 0xD0) else 2
            key, vel = data[i], (data[i + 1] if width == 2 else 0)
            i += width
            if width == 2 and hi == 0xB0 and key in (7, 11):
                cc[(ch, key)] = vel
            if width == 2 and hi == 0x90 and vel > 0:
                held.setdefault((ch, key), []).append(len(notes))
                notes.append(dict(track=ti, onset=tick, end=None, pitch=key, velocity=vel, channel=ch + 1,
                                  cc7=cc.get((ch, 7)), cc11=cc.get((ch, 11))))
            elif width == 2 and (hi == 0x80 or hi == 0x90 and vel == 0) and held.get((ch, key)):
                notes[held[(ch, key)].pop(0)]["end"] = tick
        name, seen = name or b"", {}
        for n in notes:
            n["end"] = tick if n["end"] is None else n["end"]
            n["occurrence"] = seen[(n["onset"], n["pitch"])] = seen.get((n["onset"], n["pitch"]), -1) + 1
            n["track_name"] = name.decode("latin-1")
            n["id"] = bytes_hash(b"\x1f".join([name] + [str(n[k]).encode() for k in ("onset", "pitch", "occurrence")]))[:16]
        out += notes
    return out


# MG-3676: the versioned matcher names (mg.match/1). Version 1 of each mode is the behaviour that existed before it was
# named: MATCH_EDIT is pair_events with tolerance 2 (`midigenesis events pair --match edit-2tick`), MATCH_HOOK is
# hook_survival (`midigenesis events hook`). cli.events pins these against the product's descriptors.
MATCH_EDIT = dict(schema="mg.match/1", mode="edit-2tick", version=1, tolerance_ticks=2)
MATCH_HOOK = dict(schema="mg.match/1", mode="hook-legacy-ppq8", version=1, window="ppq/8")
MATCH_INDEX = dict(schema="mg.edit.pair/1", mode="index")   # a morph trace pairs by request index (MG-3649 amendment)


def matchers_of(objs):
    """The distinct matcher descriptors in `objs`, sorted by their JSON form (None entries dropped)."""
    seen = {json.dumps(o, sort_keys=True): o for o in objs if isinstance(o, dict)}
    return [seen[k] for k in sorted(seen)]


def pair_events(a, b, tolerance=2):
    """Python mirror of `midigenesis events pair`: exact ids; then the one note left on each side with the same onset
    and pitch class (a register move), then the one note left at an onset (a pitch change); then the same pitch with the onset moved 1..tolerance ticks, unique both ways. Returns
    (pairs {b index: (a index, kind)}, unresolved a indices, unresolved b indices)."""
    used_a, pairs = set(), {}
    ids = {}
    for i, n in enumerate(a):
        ids.setdefault((n["track_name"], n["id"]), i)
    for j, n in enumerate(b):
        i = ids.get((n["track_name"], n["id"]))
        if i is not None and i not in used_a:
            pairs[j] = (i, "exact")
            used_a.add(i)
    for kind, key in (("register", lambda n: (n["track_name"], n["onset"], n["pitch"] % 12)),
                      ("pitch", lambda n: (n["track_name"], n["onset"]))):
        at_a, at_b = {}, {}
        for i, n in enumerate(a):
            if i not in used_a:
                at_a.setdefault(key(n), []).append(i)
        for j, n in enumerate(b):
            if j not in pairs:
                at_b.setdefault(key(n), []).append(j)
        for k, js in at_b.items():
            if len(js) == 1 and len(at_a.get(k, [])) == 1:
                pairs[js[0]] = (at_a[k][0], kind)
                used_a.add(at_a[k][0])
    near = lambda x, y: (x["track_name"] == y["track_name"] and x["pitch"] == y["pitch"]
                         and 0 < abs(x["onset"] - y["onset"]) <= tolerance)
    for j, n in enumerate(b):
        if j in pairs:
            continue
        cand = [i for i, m in enumerate(a) if i not in used_a and near(m, n)]
        if len(cand) == 1 and sum(1 for k, m in enumerate(b) if k not in pairs and near(a[cand[0]], m)) == 1:
            pairs[j] = (cand[0], "onset")
            used_a.add(cand[0])
    return pairs, [i for i in range(len(a)) if i not in used_a], [j for j in range(len(b)) if j not in pairs]


def silent_new(keymap, child_raw, parent_raw, original_raw=None, report_only=False, proven=(), chain=None,
               tolerance=2):
    """Newly silent notes: a candidate note whose trigger the kit does not sound while its counterpart in the real
    parent (or in O, when given) did sound or was unknown. Counterparts come from stable event ids (pair_events,
    the mirror of `midigenesis events pair`, tolerance ticks for an onset move),
    each step against its real parent; with `chain` (the raw files from O to the parent, in parent-chain order) the
    O counterpart is the identity carried step by step, otherwise the final file is paired with O directly. A
    candidate note that is not sounding and has no clear counterpart is unresolved_new (needs review), never 0.
    A key the map has not probed is unknown, not silent: outside a lane's probed ranges, or on a lane the map does not
    list when the key is not one O's lane already plays (the parent's when O is not given). unknown_new counts
    candidate notes that became unknown from a sounding note. Blocking by default (decision 140) with codes
    "silent_new", "needs_probe" and "needs_review", except notes whose cell an MG-3608 receipt proves audible
    (`proven`: cell_key tuples). report_only (--silent-report-only) is for diagnostics only."""
    lanes = read_keymap(keymap)
    sha = fingerprint(keymap)
    proven = {tuple(x) for x in proven}

    def link(ref_events, cand_events):
        pairs = pair_events(ref_events, cand_events, tolerance)[0]
        return {j: i for j, (i, _) in pairs.items()}

    ev_final, ev_parent = note_events(child_raw), note_events(parent_raw)
    links, refs = {"parent": link(ev_parent, ev_final)}, {"parent": ev_parent}
    if original_raw is not None:
        ev_o = note_events(original_raw)
        refs["original"] = ev_o
        if chain:
            steps = [note_events(raw) for raw in chain] + [ev_parent, ev_final]
            m = {i: i for i in range(len(steps[0]))}
            for prev, cur in zip(steps, steps[1:]):
                m = {c: m[r] for c, r in link(prev, cur).items() if r in m}
            links["original"] = m
        else:
            links["original"] = link(ev_o, ev_final)
    final = {}
    for j, n in enumerate(ev_final):
        final.setdefault(n["track_name"], []).append(j)
    per_lane, unknown_lanes, review_lanes, by_ref, first, cells = {}, {}, {}, {r: 0 for r in refs}, [], set()
    resolved_by_group = 0
    for name, idx in final.items():
        lane = name if name in lanes else next((k for k in lanes if k.lower() in name.lower().split()), None)
        spec = lanes.get(lane)
        if spec is None:   # unmapped lane: a key O's lane already plays sounds; any other key is unknown
            base = refs.get("original", refs["parent"])
            lane, played = name, {e["pitch"] for e in base if e["track_name"] == name}
            state = lambda k, played=played: "ok" if k in played else "unknown"
        else:
            state = lambda k, spec=spec: key_state(spec, k)
        hit, unk, review, group_bound = set(), set(), set(), set()
        for j in idx:
            n = ev_final[j]
            mine = state(n["pitch"])
            if mine == "ok" or cell_key(n) in proven:
                continue
            for ref, data in refs.items():
                i = links[ref].get(j)
                if i is None:
                    # Group bound: the reference has as many notes at this onset as the candidate and none of them is
                    # silent (or, for an unknown note, all sound), so whichever is the counterpart did not share the
                    # candidate's state: the note is newly silent (unknown) without naming its counterpart. A group
                    # moved as a whole is found at the one reference onset within tolerance ticks.
                    lane_ref = [e for e in data if e["track_name"] == name]
                    group = [e for e in lane_ref if e["onset"] == n["onset"]]
                    if not group:   # the whole group moved: the one reference onset within tolerance ticks, if unique
                        near = {e["onset"] for e in lane_ref if abs(e["onset"] - n["onset"]) <= tolerance}
                        group = [e for e in lane_ref if len(near) == 1 and e["onset"] in near]
                    size = sum(1 for k in idx if ev_final[k]["onset"] == n["onset"])
                    states = {state(e["pitch"]) for e in group}
                    if len(group) != size or not group or "silent" in states or (mine == "unknown" and states != {"ok"}):
                        review.add(j)
                        continue
                    group_bound.add(j)
                    was = "ok"
                else:
                    was = state(data[i]["pitch"])
                if mine == "silent" and was != "silent":
                    if j not in hit:
                        by_ref[ref] += 1
                    hit.add(j)
                    if len(first) < 10:
                        first.append(dict(lane=lane, track=name, reference=ref, tick=n["onset"], key=n["pitch"],
                                          id=n["id"], trigger=n["pitch"] + (spec["shift"] if spec else 0),
                                          was=None if i is None else data[i]["pitch"]))
                elif mine == "unknown" and was == "ok":
                    unk.add(j)
        review -= hit | unk
        resolved_by_group += len(group_bound & (hit | unk))
        for j in hit | unk | review:
            e = ev_final[j]
            cells.add((name, e["pitch"], e["velocity"], e["cc7"], e["cc11"], spec["shift"] if spec else None))
        for bucket, found in ((per_lane, hit), (unknown_lanes, unk), (review_lanes, review)):
            if found:
                bucket[name] = len(found)
    total, unknown, unresolved = (sum(d.values()) for d in (per_lane, unknown_lanes, review_lanes))
    codes = [c for c, n in (("silent_new", total), ("needs_probe", unknown), ("needs_review", unresolved)) if n]
    return dict(schema=KEYMAP_SCHEMA, keymap_sha256=sha, keymap_sources=keymap.get("sources", {}), rule=SILENT_RULE,
                silent_new=total, blocking_total=total + unresolved, resolved_by_group_bound=resolved_by_group,
                split={lane: dict(silent=per_lane.get(lane, 0), unresolved=review_lanes.get(lane, 0),
                                  unknown=unknown_lanes.get(lane, 0))
                       for lane in sorted(set(per_lane) | set(review_lanes) | set(unknown_lanes))},
                lanes=per_lane, by_reference=by_ref, unknown_new=unknown,
                unknown_lanes=unknown_lanes, unresolved_new=unresolved, unresolved_lanes=review_lanes,
                pairing="event ids (midigenesis events pair, tolerance %d)" % tolerance
                + (", O carried along the parent chain" if chain else ""), first=first,
                cells=[dict(track=t, key=k, velocity=v, cc7=c7, cc11=c11, shift=sh)
                       for t, k, v, c7, c11, sh in sorted(cells, key=str)],
                receipts_cleared=len(proven), blocking=not report_only,
                codes=codes, refused=not report_only and bool(codes))


def controller_unclearable(section):
    """MG-3678 amendment 001 (research ruling, 17 Dec): a known limit. Receipts do not record controller state, so a
    receipt never clears a cell whose cc7 or cc11 is set. The uncleared cells of a silent_new section that carry either
    controller are listed as "unclearable: controller state", beside (not instead of) the silent, unknown and
    unresolved counts, which still block as before."""
    cells = [c for c in section.get("cells", []) if c.get("cc7") is not None or c.get("cc11") is not None]
    return dict(reason="controller state", count=len(cells), cells=cells)


def cell_key(n):
    """The identity of an audibility cell: track, written key, velocity, cc7 and cc11 at the attack, and the gate."""
    return (n.get("track_name", n.get("track")), n.get("pitch", n.get("key")), n["velocity"], n.get("cc7"),
            n.get("cc11"), n.get("gate_ticks"))


def setup_mix(setup):
    """mix_sha256 named by an MG-3608 setup file, or None (the check then refuses the cell)."""
    if not setup:
        return None
    try:
        return json.loads(Path(setup).read_text(encoding="utf-8")).get("mix_sha256")
    except (OSError, ValueError, AttributeError):
        return None


def audibility_cells(cells, title, receipts, studio, setup=None, runner=None):
    """Ask MG-3608 `studio audibility check --keys` about key or gate cells (mg.audibility.keys/1). Every cell
    carries title, track, key, velocity, mix_sha256, shift, cc7, cc11 and keyswitch (the last three may be null) and,
    for the length rule, gate_ticks. Only status "proven" clears. Returns (proven cell_keys, the tool's rows)."""
    import subprocess
    import tempfile
    if not cells:
        return set(), []
    runner = runner or subprocess.run
    mix = setup_mix(setup)
    sent = []
    for c in cells:
        cell = dict(title=title, track=c["track"], key=c["key"], velocity=c["velocity"], mix_sha256=mix,
                    shift=c.get("shift"), cc7=c.get("cc7"), cc11=c.get("cc11"), keyswitch=c.get("keyswitch"))
        if c.get("gate_ticks") is not None:
            cell["gate_ticks"] = c["gate_ticks"]
        sent.append(cell)
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "keys.json"
        path.write_text(json.dumps(dict(schema="mg.audibility.keys/1", cells=sent)), encoding="utf-8")
        args = [str(studio), "studio", "audibility", "check", "--keys", str(path), "--receipts", str(receipts)]
        args += ["--setup", str(setup)] if setup else []
        p = runner(args + ["--json"], capture_output=True, timeout=120, stdin=subprocess.DEVNULL)
    require(p.returncode in (0, 3), "audibility key check failed: " + (p.stderr or b"").decode(errors="replace")[:300])
    doc = json.loads(p.stdout)
    rows = doc.get("result", doc).get("keys", [])
    return {cell_key(r) for r in rows if r.get("status") == "proven"}, rows


def silent_with_receipts(keymap, child_raw, parent_raw, original_raw=None, report_only=False, title="",
                         receipts=None, studio=None, setup=None, runner=None, chain=None):
    """silent_new, then clear every counted cell an MG-3608 key receipt proves audible (none without receipts).
    chain: raw files from O up to (not including) the parent, in real parent-chain order."""
    first = silent_new(keymap, child_raw, parent_raw, original_raw, report_only, chain=chain)
    if receipts is None or not first["cells"]:
        return dict(first, receipts="none supplied" if receipts is None else "none needed")
    proven, rows = audibility_cells(first["cells"], title, receipts, studio, setup, runner)
    out = silent_new(keymap, child_raw, parent_raw, original_raw, report_only, proven=proven, chain=chain)
    return dict(out, receipts=dict(asked=len(first["cells"]), proven=len(proven), mix_sha256=setup_mix(setup),
                                   refused=[r for r in rows if r.get("status") != "proven"][:10]))


VELOCITY_RULE = dict(version="MG-3628", match="exact: title, track, written key, velocity, trigger shift (keymap), mix, "
                     "kit and the receipt's probe build; cc7/cc11 at the attack never clear (MG-3678 amendment 001)")


def receipt_matches(r, title, cell, shift, mix, kit, build):
    """MG-3628 T014: does one MG-3608 receipt body prove one below-floor velocity cell exactly? Same title, track,
    written key and velocity, a passing verdict measured from a WAV, trigger - key equal to the keymap's shift, no
    controller or keyswitch at the attack, the asked mix and kit (template FX state) and the asked probe build, with
    the probe script pinned. Returns "" when it matches, else the first field that differs."""
    c, pins = r.get("cell") or {}, r.get("pins") or {}
    cc = c.get("cc") or {}
    checks = (("cell", (c.get("title"), c.get("track"), c.get("key"), c.get("velocity")) ==
               (title, cell["track"], cell["key"], cell["velocity"])),
              ("verdict", r.get("verdict") == "pass" and r.get("measured_from") == "wav"),
              ("trigger shift", isinstance(c.get("trigger"), int) and isinstance(c.get("key"), int)
               and c["trigger"] - c["key"] == shift),
              ("controller state", cc.get("cc7") is None and cc.get("cc11") is None and c.get("keyswitch") is None),
              ("mix", mix is not None and c.get("mix_sha256") == mix == pins.get("mix_sha256")),
              ("kit", kit is not None and pins.get("kit_sha256") == kit == (c.get("template") or {}).get("fx_state_sha256")),
              ("build", build is not None and pins.get("probe_binary_sha256") == build),
              ("probe script", isinstance(pins.get("probe_script_sha256"), str) and len(pins["probe_script_sha256"]) == 64))
    return next((name for name, ok in checks if not ok), "")


def velocity_receipts(cells, title, receipts, studio, setup=None, keymap=None, build=None, runner=None):
    """MG-3628 T014 (FR-5, FR-12): clear below-floor velocity cells with MG-3608 receipts, only on an exact match.
    cells: {track, key, velocity, cc7, cc11} per note below the parent's or O's lane minimum. A cell with cc7 or cc11
    at the attack is never cleared ("unclearable: controller state", MG-3678 amendment 001). The others need the
    keymap's lane shift, the setup's mix and kit, the product's proof (`studio audibility check --keys`) and a receipt
    file that receipt_matches; a receipt from another build, kit, mix or keymap shift does not count. Returns
    {cleared (cell keys), unclearable, refused, receipt_sha256, asked, build, kit, mix, keymap_sha256, rule}."""
    lanes = read_keymap(keymap) if keymap else {}
    mix = setup_mix(setup)
    kit = None
    if setup:
        try:
            kit = (json.loads(Path(setup).read_text(encoding="utf-8")).get("template") or {}).get("fx_state_sha256")
        except (OSError, ValueError, AttributeError):
            kit = None
    out = dict(rule=VELOCITY_RULE, build=build, kit=kit, mix=mix, asked=0, cleared=[], unclearable=[], refused=[],
               receipt_sha256=[], keymap_sha256=None if keymap is None else fingerprint(keymap))
    ask = []
    for c in cells:
        if c.get("cc7") is not None or c.get("cc11") is not None:
            out["unclearable"].append(dict(c, reason="controller state"))
            continue
        name = c["track"]
        lane = name if name in lanes else next((k for k in lanes if k.lower() in name.lower().split()), None)
        if lane is None:
            out["refused"].append(dict(c, reason="no keymap lane: trigger shift unknown"))
            continue
        ask.append(dict(c, shift=lanes[lane]["shift"], keyswitch=None))
    if receipts is None or not ask:
        out["refused"] += [dict(c, reason="no receipts supplied") for c in ask] if receipts is None else []
        return out
    out["asked"] = len(ask)
    proven, _ = audibility_cells(ask, title, receipts, studio, setup, runner)
    bodies = []
    for f in sorted(Path(receipts).rglob("*.json")):
        try:
            body = json.loads(f.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            continue
        if isinstance(body, dict) and isinstance(body.get("cell"), dict) and isinstance(body.get("pins"), dict):
            bodies.append((f, body))
    for c in ask:
        if cell_key(c) not in proven:
            out["refused"].append(dict(c, reason="the product found no proving receipt"))
            continue
        why, hit = [], []
        for f, body in bodies:
            d = receipt_matches(body, title, c, c["shift"], mix, kit, build)
            if not d:
                hit.append(file_hash(f))
            elif d != "cell":
                why.append(d)
        if hit:
            out["cleared"].append(cell_key(c))
            out["receipt_sha256"] += hit
        else:
            out["refused"].append(dict(c, reason="no receipt matches exactly: " + (why[0] if why else "none for this cell")))
    out["receipt_sha256"] = sorted(set(out["receipt_sha256"]))
    return out


CATEGORY_ADD_REMOVE, CATEGORY_NONE, CATEGORY_AMBIGUOUS = "171-add-remove", "171-none", "171-ambiguous"


def category_181(added, removed):
    """Owner decision 181, the single definition (MG-3644): a choice is "171-add-remove" when it adds or removes any
    note, counted gross, otherwise "171-none". `added` and `removed` are the gross counts against the parent (a paired
    note whose pitch, onset, length or velocity changed is neither); each may be a whole number or a mapping of scope
    (or lane) to a count, which is summed, so an addition on one lane and a removal on another both count and never
    cancel. Such a choice counts when every rule passes; the label is never dropped."""
    return category_181_record(added, removed)["category"]


def category_181_record(added, removed, ambiguous=0):
    """The decision-181 label with the gross counts beside it: {category, added, removed, ambiguous}. `ambiguous` is
    the number of notes per side that pair_events left unpaired only because of a tie (R8-9): with no definite
    addition or removal, such a choice is "171-ambiguous", never "171-none"."""
    total = lambda x: sum(x.values()) if isinstance(x, dict) else int(x)
    a, r, t = total(added), total(removed), total(ambiguous)
    label = CATEGORY_ADD_REMOVE if a > 0 or r > 0 else CATEGORY_AMBIGUOUS if t > 0 else CATEGORY_NONE
    return dict(category=label, added=a, removed=r, ambiguous=t)


def category_181_events(a, b, tolerance=2):
    """Decision 181 from two note-event lists (parent a, child b) through pair_events, the single pairing rule of
    accept.py and the review runner (R8-9). Unpaired notes are grouped by track and onset; a group with the same
    number of notes on both sides (a tie pair_events would not decide, such as two chord notes re-pitched at one
    onset) counts as ambiguous, every other unpaired note as a gross addition or removal."""
    _, left_a, left_b = pair_events(a, b, tolerance)
    groups = {}
    for side, notes, left in ((0, a, left_a), (1, b, left_b)):
        for i in left:
            groups.setdefault((notes[i]["track_name"], notes[i]["onset"]), [0, 0])[side] += 1
    tied = sum(n for n, m in groups.values() if n == m)
    return category_181_record(len(left_b) - tied, len(left_a) - tied, tied)


def change_events(notes, lane):
    """A review scope's added or removed notes (start, pitch) as pair_events input: track_name is the lane, and the
    id is (lane, onset, pitch, occurrence), so an unchanged onset and pitch pairs exactly, as note_events ids do."""
    seen, out = {}, []
    for n in sorted(notes, key=lambda n: (n["start"], n["pitch"])):
        k = (n["start"], n["pitch"])
        seen[k] = seen.get(k, -1) + 1
        out.append(dict(track_name=str(lane), onset=n["start"], pitch=n["pitch"], id=(str(lane),) + k + (seen[k],)))
    return out


def edit_size(before_raw, after_raw, tolerance=2):
    """Owner decision 144 (reporting only): the size of one edit by event-id pairing. Paired notes count once per
    changed field (pitch, onset, length, velocity) and once as a changed note; unpaired notes count as the larger of
    added and removed. Never used by a verdict."""
    a, b = note_events(before_raw), note_events(after_raw)
    pairs, left_a, left_b = pair_events(a, b, tolerance)
    fields = dict(pitch=0, onset=0, length=0, velocity=0)
    changed, lanes = 0, set()
    for j, (i, _) in pairs.items():
        x, y = a[i], b[j]
        diff = dict(pitch=x["pitch"] != y["pitch"], onset=x["onset"] != y["onset"],
                    length=x["end"] - x["onset"] != y["end"] - y["onset"], velocity=x["velocity"] != y["velocity"])
        if any(diff.values()):
            changed += 1
            lanes.add(y["track_name"])
            for k, v in diff.items():
                fields[k] += v
    lanes |= {a[i]["track_name"] for i in left_a} | {b[j]["track_name"] for j in left_b}
    unpaired = max(len(left_a), len(left_b))
    return dict(notes_changed=changed + unpaired, paired_changed=changed, added=len(left_b), removed=len(left_a),
                **fields, lanes_touched=sorted(lanes))


LENGTH_RULE = ("owner decision 141: a candidate note may be at most 1 tick shorter than the shortest note on its lane "
               "in O; a shorter note needs an MG-3608 gate receipt, or the title is pending")


def length_check(child_raw, original_raw, report_only=False, proven=(), keymap=None):
    """Decision 141 per lane (track name): O's shortest note, the candidate's shortest, the notes shorter than O's
    minimum by more than 1 tick (blocking, code needs_length_probe) and the notes exactly 1 tick short (exempt: the
    +1-tick timing nudge). proven: cell_key tuples an MG-3608 gate receipt proves. Cells carry gate_ticks, cc7 and
    cc11 at the attack, and the lane's shift from the keymap when one is given (else null)."""
    proven = {tuple(x) for x in proven}
    lanes_map = read_keymap(keymap) if keymap else {}
    o_min = {}
    for e in note_events(original_raw):
        o_min[e["track_name"]] = min(o_min.get(e["track_name"], e["end"] - e["onset"]), e["end"] - e["onset"])
    lanes, cells = {}, {}
    for e in note_events(child_raw):
        name, gate = e["track_name"], e["end"] - e["onset"]
        if name not in o_min:
            continue
        row = lanes.setdefault(name, dict(o_min=o_min[name], cand_min=gate, below=0, exempt_one_tick=0, cleared=0))
        row["cand_min"] = min(row["cand_min"], gate)
        if gate == o_min[name] - 1:
            row["exempt_one_tick"] += 1
        elif gate < o_min[name] - 1:
            cell = dict(e, gate_ticks=gate)
            if cell_key(cell) in proven:
                row["cleared"] += 1
            else:
                row["below"] += 1
                lane = name if name in lanes_map else next((k for k in lanes_map if k.lower() in name.lower().split()), None)
                cells[cell_key(cell)] = dict(track=name, key=e["pitch"], velocity=e["velocity"], gate_ticks=gate,
                                             cc7=e["cc7"], cc11=e["cc11"],
                                             shift=lanes_map[lane]["shift"] if lane else None)
    lanes = {k: v for k, v in lanes.items() if v["below"] or v["exempt_one_tick"] or v["cleared"]}
    below = sum(v["below"] for v in lanes.values())
    return dict(rule=LENGTH_RULE, below=below, exempt_one_tick=sum(v["exempt_one_tick"] for v in lanes.values()),
                lanes=lanes, cells=[cells[k] for k in sorted(cells, key=str)], blocking=not report_only,
                codes=["needs_length_probe"] if below else [], refused=not report_only and below > 0)


def step_chain(records, final):
    """The real parent chain from `final` back to O, from step records {step: {"parent": id-or-None, ...}}; never
    by step-number order. Returns [O-side first ... final]; refuses a missing parent or a cycle."""
    chain, seen, cur = [], set(), final
    while cur is not None and cur in records:
        require(cur not in seen, "step chain has a cycle at " + cur)
        seen.add(cur)
        chain.append(cur)
        cur = records[cur].get("parent")
    require(cur is None or cur == "O", "step %s names a parent that has no record: %s" % (chain[-1], cur))
    return chain[::-1]


def silent_by_step(keymap, records, final, read):
    """Attribute newly silent and unknown notes to the step that made them, each step against its real parent."""
    rows = []
    for sid in step_chain(records, final):
        parent = records[sid].get("parent")
        u = silent_new(keymap, read(sid), read(parent or "O"), report_only=True)
        rows.append(dict(step=sid, parent=parent or "O", silent_new=u["silent_new"], unknown_new=u["unknown_new"],
                         lanes=u["lanes"], unknown_lanes=u["unknown_lanes"]))
    return rows


def term_explanations(before, after, before_raw=None, after_raw=None, floor=1e-9, keymap=None, original_raw=None,
                      silent_report_only=False, proven=()):
    """Explain every weighted term of both scores: value, share, contribution and points moved, the known and unknown
    sets with reasons, the weakest local change, the velocity percentile units and the size of any timing nudges.
    A lost known term refuses the comparison even when the coverage figure is unchanged."""
    out = dict(schema="mg.term.explanation/1", sides={}, refusals=[], audio="not measured (reported separately)")
    for side in ("chart", "midi"):
        tb, kb, _ = _side_terms(before, side)
        ta, ka, ua = _side_terms(after, side)
        rows = []
        for metric in sorted(set(tb) | set(ta)):
            b, a = tb.get(metric), ta.get(metric)
            row = dict(metric=metric, before=b and b["value"], after=a and a["value"],
                       share=[b and b["weight"], a and a["weight"]],
                       points=100 * ((a["contribution"] if a else 0) - (b["contribution"] if b else 0)))
            if a and b:
                row["delta"] = a["value"] - b["value"]
            if not a:
                row["unknown_reason"] = ua.get(metric, "unknown")
            explanation = after[side].get("explanations", {}).get(metric)
            if explanation:
                row["measured"] = explanation
            rows.append(row)
        lost, gained = sorted(kb - ka), sorted(ka - kb)
        info = dict(score=[before[side]["score"], after[side]["score"]],
                    delta=after[side]["score"] - before[side]["score"],
                    coverage=[before[side]["coverage"], after[side]["coverage"]],
                    terms=sorted(rows, key=lambda r: r["points"]), lost=lost, gained=gained,
                    lost_reasons={k: ua.get(k, "unknown") for k in lost}, comparable=not lost and not gained)
        moved = [r for r in rows if abs(r["points"]) > 100 * floor]
        worst = min(moved, key=lambda r: r["points"], default=None)
        info["weakest"] = worst["metric"] if worst and worst["points"] < 0 else None
        info["tie"] = abs(info["delta"]) <= floor
        out["sides"][side] = info
        for k in lost:
            out["refusals"].append("%s lost known term %s (%s)" % (side, k, ua.get(k, "unknown")))
        if gained:
            out["refusals"].append("%s gained terms %s: not comparable" % (side, ", ".join(gained)))
    chart, midi = out["sides"]["chart"], out["sides"]["midi"]
    shared = sorted({r["metric"] for r in chart["terms"]} & {r["metric"] for r in midi["terms"]})
    out["shared_sources"] = dict(terms=shared, independent_votes=False,
                                 note="a term in both scores is one measurement, counted once")
    out["melody"] = after["midi"].get("melody")
    vr = "expression.velocity_range"
    rows = {r["metric"]: r for r in chart["terms"]}
    if vr in rows and rows[vr].get("delta") is not None:
        units = round(127 * rows[vr]["delta"])
        known = sum(t["weight"] for t in after["chart"]["terms"].values())
        per_unit = 100 * after["chart"]["terms"][vr]["weight"] / known / 127
        out["velocity"] = dict(span=[round(127 * rows[vr]["before"]), round(127 * rows[vr]["after"])], units=units,
                               chart_points_per_unit=per_unit, chart_points=rows[vr]["points"],
                               reconciled=abs(rows[vr]["points"] - units * per_unit) <= 1e-9)
    if before_raw is not None and after_raw is not None:
        shifts = onset_shifts(before_raw, after_raw)
        if shifts is None:
            out["timing"] = dict(status="note counts differ: shifts not paired")
        else:
            m = shifts["moved"]
            tiny = [x for x in m if abs(x["ticks"]) <= 1]
            points = sum(r["points"] for r in chart["terms"] if r["metric"] in TIMING_TERMS)
            out["timing"] = dict(moved=len(m), one_tick=len(tiny), max_ticks=max((abs(x["ticks"]) for x in m), default=0),
                                 one_tick_off_grid=sum(1 for x in tiny if x["off_grid"] == [False, True]),
                                 weakness_gain=sum(x["weakness"][1] - x["weakness"][0] for x in m),
                                 timing_chart_points=points,
                                 one_tick_only=bool(m) and len(tiny) == len(m),
                                 first=m[:5])
    if keymap is not None and after_raw is not None:
        out["silent"] = silent_new(keymap, after_raw, before_raw, original_raw, silent_report_only, proven=proven)
        out["silent_new"] = out["silent"]["silent_new"]
        u = out["silent"]
        if u["refused"] and u["silent_new"]:
            out["refusals"].append("silent_new: broken output, %d newly silent notes %s" % (u["silent_new"], u["lanes"]))
        if u["refused"] and u["unknown_new"]:
            out["refusals"].append("needs_probe: %d notes on keys the kit map has not probed %s"
                                   % (u["unknown_new"], u["unknown_lanes"]))
    return out

if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description="Retrieve summaries of named local review records")
    parser.add_argument("records",nargs="+",type=Path)
    for filename in parser.parse_args().records:
        print(json.dumps(history_summary(filename)))


# RG7 register guard (owner ruling 2026-12-16 "Guard, accept <90"; blocking in the strict check). For every non-drum
# lane (lane codes 01-07 and 27, and channel-10 notes exempt), each candidate note lies within O's lane [min - margin,
# max + margin] and the lane's median pitch moves by at most max_median_shift semitones from O's. Set report_only to
# make it a report again; margin and max_median_shift are the owner's settings. Lane 27 (MG-3640, research's
# classification finding): funk's "27 Percussion pickup" is an FX lane on channel 13 whose keys Music's kit keymap marks
# as sample keys, like 06 and 07, so a register limit means nothing there; industrial has 26 lanes, so only funk has it.
# (CHART v1 scoring is unchanged: chart analysis still treats FX as pitched; changing that needs an owner decision.)
REGISTER_RULE = dict(id="RG7", margin=7, max_median_shift=7,
                     exempt_lane_codes=("01", "02", "03", "04", "05", "06", "07", "27"),
                     report_only=False)
# Report-only playable ranges (sounding MIDI keys). "catalog": the product's MG-030 instrument catalog; "practice":
# general-practice defaults for instruments the catalog does not hold: the sounding ranges of the range charts in
# S. Adler, The Study of Orchestration, 3rd ed. (Norton, 2002) for alto, tenor and baritone sax, trombone and the
# 61-key organ manual (C2-C7); the 60-key compass of the Hohner Clavinet D6 (F1-E6) for clavinet. A lane matching none
# is "unknown".
PLAYABLE = (("electric pia", 28, 103, "catalog electric_piano"), ("choir", 48, 81, "catalog choir"),
            ("vocal", 48, 81, "catalog choir"), ("trumpet", 54, 82, "catalog trumpet"),
            ("alto sax", 49, 80, "practice Adler"), ("tenor sax", 44, 76, "practice Adler"),
            ("bari sax", 37, 69, "practice Adler"), ("trombone", 40, 77, "practice Adler"),
            ("organ", 36, 96, "practice Adler"), ("clavinet", 29, 88, "practice Clavinet D6"))


def pitched_lanes(raw):
    """Track name -> pitches of the notes off channel 10, in file order."""
    import score_audit
    out = {}
    for t in score_audit.read_smf(raw)[1]:
        p = [n[2] for n in t["notes"] if n[4] != 9]
        if p:
            out[t["name"]] = p
    return out


def lane_presence(o_lanes, cand_lanes, skip=lambda name: False):
    """Lanes (by track name) with notes in O but none in the candidate, and the reverse; named, never skipped
    silently. Report only: the checks above judge only lanes both sides play."""
    o, c = {k for k in o_lanes if not skip(k)}, {k for k in cand_lanes if not skip(k)}
    return dict(o_only=sorted(o - c), cand_only=sorted(c - o))


def register_check(child_raw, original_raw, rule=None):
    """RG7 per lane against O: o_min/o_max/o_median, cand_min/cand_max/cand_median (MG-3641 witness, report only), shift (semitones), out (notes outside O's range
    +/- margin), share, codes. A lane O does not play is reported with codes [] and o_min null."""
    rule = dict(REGISTER_RULE, **(rule or {}))
    o, cand = pitched_lanes(original_raw), pitched_lanes(child_raw)
    lanes, codes = {}, set()
    for name, ps in sorted(cand.items()):
        if name.split(" ")[0] in rule["exempt_lane_codes"]:
            continue
        row = dict(total=len(ps), cand_min=min(ps), cand_max=max(ps), cand_median=statistics.median(ps), o_min=None, o_max=None, o_median=None,
                   shift=None, out=0, share=0.0, codes=[])
        if name in o:
            lo, hi = min(o[name]), max(o[name])
            row.update(o_min=lo, o_max=hi, o_median=statistics.median(o[name]))
            row["shift"] = row["cand_median"] - row["o_median"]
            row["out"] = sum(not lo - rule["margin"] <= p <= hi + rule["margin"] for p in ps)
            row["share"] = row["out"] / len(ps)
            if row["out"]:
                row["codes"].append("register_out_of_range")
            if abs(row["shift"]) > rule["max_median_shift"]:
                row["codes"].append("register_median_shift")
        codes.update(row["codes"])
        lanes[name] = row
    return dict(rule=rule, lanes=lanes, codes=sorted(codes), flagged=sorted(k for k, v in lanes.items() if v["codes"]),
                missing_lanes=lane_presence(o, cand, lambda k: k.split(" ")[0] in rule["exempt_lane_codes"]),
                blocking=bool(codes) and not rule["report_only"])


def playable_range(child_raw):
    """Report only: per lane, the playable range of the first PLAYABLE entry whose name occurs in the lane name and the
    notes outside it; lanes with no entry are "unknown"."""
    out = {}
    for name, ps in sorted(pitched_lanes(child_raw).items()):
        hit = next((p for p in PLAYABLE if p[0] in name.lower()), None)
        out[name] = "unknown" if hit is None else dict(low=hit[1], high=hit[2], source=hit[3],
                                                       outside=sum(not hit[1] <= p <= hit[2] for p in ps), total=len(ps))
    return dict(lanes=out, note="report only (blocking only on an owner ruling)")


# Harmony drift (decision 154: HD1, pcset30 and bass_line block by default; each has a report_only switch): RG7 cannot see a backing lane transposed along the scale, which
# changes O's harmony (Music revoked 095-s003 for it). Per non-drum, non-lead lane, notes are paired with O's by onset
# (exact or +/-1 tick, pitches sorted, onsets with equal counts only); a moved note changed pitch. Its chord is O's sounding pitch classes
# at the onset on the other non-drum lanes (O's chart HARMONY is not read; an onset with nothing else sounding is
# skipped). Only pitch-class changes count as moves; octave-only moves are reported as octave_moves. revoice_share:
# the moved notes whose new pitch class already sounds in O at that onset (re-voicing rather than transposition).
# The scale is O's seven most used pitch classes (duration-weighted; the chart's KEY is not read here, so the
# key is always inferred). Flags: harmony_same_interval (one interval on > 50% of the lane's notes) and
# harmony_same_degree (more than moved_share of the lane's notes moved, and one non-zero degree shift, folded degree
# shift or interval mod 12 on > 50% of those moved notes; the moved_share floor keeps scattered one-note nudges out).
# HD1 (decision 153) is harmony_same_interval (raw semitones); harmony_same_degree stays a report-only view.
HARMONY_RULE = dict(id="harmony_drift", same_interval_share=0.5, moved_share=0.5, report_only=False,
                    pcset30_report_only=False, bass_line_report_only=False, new_pc_limit=0.30, bass_lane_codes=("08", "09"),
                    exempt_lane_codes=REGISTER_RULE["exempt_lane_codes"])   # 01-07 and 27, as before


BASS_LINE_PROVENANCE = ("aligned to Music's a31 lowpc.py rule after an independent first pass disagreed; not an "
                        "independent check. Known difference: 137-s024 70 CLAV + 1 trombone here vs 71 CLAV in lowpc.py, "
                        "suspected cause the inferred scale here vs the chart's KEY there (not chased)")


def harmony_drift(child_raw, original_raw, lead_track=None, rule=None):
    rule = dict(HARMONY_RULE, **(rule or {}))
    drum = lambda e: e["channel"] == 10 or e["track_name"].split(" ")[0] in rule["exempt_lane_codes"]
    o = [e for e in note_events(original_raw) if not drum(e)]
    c = [e for e in note_events(child_raw) if not drum(e)]
    weight = Counter()
    for e in o:
        weight[e["pitch"] % 12] += e["end"] - e["onset"]
    scale = sorted(pc for pc, _ in weight.most_common(7))

    def degree(p):
        below = [i for i, pc in enumerate(scale) if pc <= p % 12]
        return 7 * (p // 12) + (below[-1] if below else -1)

    starts = sorted({e["onset"] for e in o})
    by_lane = defaultdict(lambda: (defaultdict(list), defaultdict(list)))
    for side, notes in ((0, o), (1, c)):
        for e in notes:
            by_lane[e["track_name"]][side][e["onset"]].append(e["pitch"])
    lanes, flagged = {}, []
    for lane, (lo, lc) in sorted(by_lane.items()):
        if lane == lead_track or not lc:
            continue
        # Onsets pair exactly, else at +1 or -1 tick (the decision-128 timing nudge), with equal note counts.
        pairs, used = [], set()
        for t in sorted(lo):
            for u in (t, t + 1, t - 1):
                if u not in used and len(lc.get(u, [])) == len(lo[t]) and (u == t or u not in lo):
                    used.add(u)
                    pairs += [(a, b, t) for a, b in zip(sorted(lo[t]), sorted(lc[u]))]
                    break
        # A harmony move changes the pitch class; an octave-only move keeps it (RG7 governs register) and is counted apart.
        moved = [(a, b, t) for a, b, t in pairs if a % 12 != b % 12]
        octave_moves = sum(a != b and a % 12 == b % 12 for a, b, _ in pairs)
        sounding = lambda t: {e["pitch"] % 12 for e in o if e["onset"] <= t < e["end"]}
        revoiced = sum(b % 12 in sounding(t) for a, b, t in moved)
        on_o = on_c = judged = 0
        for a, b, t in moved:
            chord = {e["pitch"] % 12 for e in o if e["track_name"] != lane and e["onset"] <= t < e["end"]}
            if chord:
                judged += 1
                on_o += a % 12 in chord
                on_c += b % 12 in chord
        total = sum(len(v) for v in lc.values())
        steps = Counter(b - a for a, b, _ in moved)
        interval, count = steps.most_common(1)[0] if steps else (0, 0)
        row = dict(notes=total, moved=len(moved), octave_moves=octave_moves, judged=judged,
                   revoice_share=revoiced / len(moved) if moved else None,
                   chord_tone_share_o=on_o / judged if judged else None,
                   chord_tone_share_cand=on_c / judged if judged else None,
                   mean_degree_shift=sum(degree(b) - degree(a) for a, b, _ in moved) / len(moved) if moved else 0.0,
                   same_interval=interval, same_interval_share=count / total if total else 0.0, codes=[])
        # Second view (diatonic moves): shift in scale degrees of O's inferred key, octave-folded degree shift, and the
        # interval modulo 12, each as the share of the moved notes that share its most common non-zero value.
        views = dict(degree=Counter(degree(b) - degree(a) for a, b, _ in moved),
                     degree_folded=Counter((degree(b) - degree(a)) % 7 for a, b, _ in moved),
                     interval_mod12=Counter((b - a) % 12 for a, b, _ in moved))
        row["moved_views"] = {}
        for name, cnt in views.items():
            top = next(((v, k) for v, k in cnt.most_common() if v), (0, 0))
            row["moved_views"][name] = dict(shift=top[0], share=top[1] / len(moved) if moved else 0.0)
        if row["same_interval_share"] > rule["same_interval_share"]:
            row["codes"].append("harmony_same_interval")
        row["moved_share"] = len(moved) / total if total else 0.0
        # Music's harmcheck v2 view (ledger/harmcheck.py): a note is new when its pitch class is not in O's pitch-class
        # set for this lane at the same onset, or at the nearest O onset within 2 ticks (inversions and octave moves
        # keep the set); notes at an onset with no O onset near are counted as unmatched, not new. Bass lanes (codes
        # 08 and 09): every new pitch class must be an in-key snap of 1 or 2 semitones (pcset30 credit rule).
        new_pc = unmatched = 0
        for u, ps in lc.items():
            ref = next((lo[t] for t in (u, u - 1, u - 2, u + 1, u + 2) if t in lo), None)
            if ref is None:
                unmatched += len(ps)
                continue
            new_pc += sum(p % 12 not in {q % 12 for q in ref} for p in ps)
        row["new_pc"], row["unmatched"] = new_pc, unmatched
        row["new_pc_share"] = new_pc / total if total else 0.0
        bass = lane.split(" ")[0] in rule["bass_lane_codes"]
        if bass:
            # Pitch-class distance (signed into -6..+5): an octave plus a snap is a snap; register is RG7's.
            row["bass_bad_moves"] = sum(not (abs((b - a + 6) % 12 - 6) in (1, 2) and b % 12 in scale) for a, b, _ in moved)
        if row["new_pc_share"] >= rule["new_pc_limit"]:
            row["codes"].append("harmony_pcset")
        if bass and row["bass_bad_moves"]:
            row["codes"].append("bass_snap")
        if row["moved_share"] > rule["moved_share"] and \
                any(v["share"] > rule["same_interval_share"] for v in row["moved_views"].values()):
            row["codes"].append("harmony_same_degree")
        if row["codes"]:
            flagged.append(lane)
        lanes[lane] = row
    # Provenance: bass_line is NOT independent of Music's lowpc.py. A first independent pass (lowest note per onset,
    # candidate-side) disagreed with it; this version was then aligned to lowpc.py's rule after reading it.
    # Known difference: on 137-s024 this finds 70 CLAV changes plus 1 trombone where lowpc.py finds 71 CLAV; the
    # suspected cause is the inferred scale here versus the chart's KEY there (not chased).
    # bass_line (a31's lowest-part rule, Music's lowpc.py): every O note that is the lowest sounding pitch at its onset
    # (non-drum lanes, lead lane skipped) must still be held as a pitch class by the same candidate lane at that onset
    # (-1..+2 ticks). Decision 154: a change is an allowed snap only when the lane holds there an in-key pitch class
    # 1 or 2 semitones from O's (bass_snap's distance); any other change flags bass_line_changed (before decision 154
    # every change of an off-key O note counted as a snap). The scale is the inferred one above (the chart's KEY is not read on this MIDI-only path).
    spans = [(e["onset"], e["end"], e["pitch"]) for e in o]
    held = defaultdict(lambda: defaultdict(set))
    for e in c:
        held[e["track_name"]][e["onset"]].add(e["pitch"] % 12)
    bass_lanes = defaultdict(lambda: dict(lowest=0, changed=0, snaps=0, first_tick=None, keys=Counter()))
    for e in o:
        if e["track_name"] == lead_track:
            continue
        if e["pitch"] != min(p for s0, e0, p in spans if s0 <= e["onset"] < e0):
            continue
        row = bass_lanes[e["track_name"]]
        row["lowest"] += 1
        h = held[e["track_name"]]
        near = h[e["onset"]] | h[e["onset"] + 1] | h[e["onset"] + 2] | h[e["onset"] - 1]
        if e["pitch"] % 12 in near:
            continue
        # Decision 154: the only allowed change is a +-1/+-2 in-key snap (bass_snap's signed pitch-class distance).
        if any(abs((q - e["pitch"] + 6) % 12 - 6) in (1, 2) and q in scale for q in near):
            row["snaps"] += 1
            continue
        row["changed"] += 1
        row["first_tick"] = e["onset"] if row["first_tick"] is None else min(row["first_tick"], e["onset"])
        row["keys"][e["pitch"]] += 1
    bass_line = {k: dict(v, keys=dict(v["keys"].most_common(4)), codes=["bass_line_changed"] if v["changed"] else [])
                 for k, v in sorted(bass_lanes.items())}
    for k, v in bass_line.items():
        if v["codes"] and k in lanes:
            lanes[k]["codes"].append("bass_line_changed")
            flagged += [k] if k not in flagged else []
    codes = sorted({x for v in lanes.values() for x in v["codes"]} | {x for v in bass_line.values() for x in v["codes"]})
    rules = {}
    for name, want, off in (("HD1", {"harmony_same_interval"}, "report_only"), ("pcset30", {"harmony_pcset"},
                            "pcset30_report_only"), ("bass_line", {"bass_snap", "bass_line_changed"}, "bass_line_report_only")):
        hit = sorted({k for k, v in list(lanes.items()) + list(bass_line.items()) if want & set(v["codes"])})
        rules[name] = dict(codes=sorted(want & set(codes)), lanes=hit, blocking=bool(hit) and not rule[off])
    return dict(rule=rule, scale=scale, lanes=lanes, flagged=flagged, codes=codes, bass_line=bass_line,
                bass_line_provenance=BASS_LINE_PROVENANCE, rules=rules,
                missing_lanes=lane_presence({e["track_name"] for e in o}, {e["track_name"] for e in c},
                                            lambda k: k == lead_track), blocking=any(v["blocking"] for v in rules.values()))


# Legato (Music's AGENT-RULES legato rule; decision 154: both parts block by default, each with a report_only switch).
# Per non-drum lane:
# the held duration (sum of note lengths, ticks) as a ratio to O's; legato_ratio when over ratio_limit. On chop and
# stab lanes (codes in CHOP_LANES, data from Music's rule) any note longer than its O pair (onsets exact or +/-1 tick,
# equal counts, pitches sorted) flags legato_stretch, with the count and the largest stretch in ticks.
LEGATO_RULE = dict(id="legato", ratio_limit=1.25, chop_lane_codes=("10", "11", "13", "17", "18", "19", "20"),
                   source="Music's AGENT-RULES legato rule (lane list and 1.25 limit as relayed by the lead)",
                   exempt_lane_codes=REGISTER_RULE["exempt_lane_codes"],   # 01-07 and 27, as before
                   stretch_report_only=False, ratio_report_only=False)


def legato_check(child_raw, original_raw, rule=None):
    rule = dict(LEGATO_RULE, **(rule or {}))
    keep = lambda e: e["channel"] != 10 and e["track_name"].split(" ")[0] not in rule["exempt_lane_codes"]
    side = {}
    for k, raw in (("o", original_raw), ("c", child_raw)):
        lanes = defaultdict(lambda: defaultdict(list))
        for e in note_events(raw):
            if keep(e):
                lanes[e["track_name"]][e["onset"]].append((e["pitch"], e["end"] - e["onset"]))
        side[k] = lanes
    out, codes = {}, set()
    for lane, lc in sorted(side["c"].items()):
        lo = side["o"].get(lane, {})
        held_c = sum(d for v in lc.values() for _, d in v)
        held_o = sum(d for v in lo.values() for _, d in v)
        row = dict(held=held_c, held_o=held_o, ratio=held_c / held_o if held_o else None, codes=[])
        if row["ratio"] is not None and row["ratio"] > rule["ratio_limit"]:
            row["codes"].append("legato_ratio")
        if lane.split(" ")[0] in rule["chop_lane_codes"]:
            longer, worst, used = 0, 0, set()
            for t in sorted(lo):
                for u in (t, t + 1, t - 1):
                    if u not in used and len(lc.get(u, [])) == len(lo[t]) and (u == t or u not in lo):
                        used.add(u)
                        for (_, da), (_, db) in zip(sorted(lo[t]), sorted(lc[u])):
                            if db > da:
                                longer, worst = longer + 1, max(worst, db - da)
                        break
            row.update(longer_than_o=longer, largest_stretch=worst)
            if longer:
                row["codes"].append("legato_stretch")
        codes.update(row["codes"])
        out[lane] = row
    rules = {}
    for name, code, off in (("legato", "legato_stretch", "stretch_report_only"),
                            ("held_ratio", "legato_ratio", "ratio_report_only")):
        hit = sorted(k for k, v in out.items() if code in v["codes"])
        rules[name] = dict(codes=[code] if hit else [], lanes=hit, blocking=bool(hit) and not rule[off])
    return dict(rule=rule, lanes=out, codes=sorted(codes), flagged=sorted(k for k, v in out.items() if v["codes"]),
                rules=rules, missing_lanes=lane_presence(side["o"], side["c"]),
                blocking=any(v["blocking"] for v in rules.values()))


# E1 (owner decision 160, MG-3640): the scorer's own CHART term melody.interval_entropy (midigenesis suggest, the same
# term Music's ledger/ent160.py reads from chart_term_values), never recomputed here. The analyzer defines it as the
# whole-song melody line (Lead-role tracks merged, top note per onset, rests skipped), unsigned semitone intervals in 13
# bins (0..11 and 12+, repeats included), Shannon bits / log2(13), unknown under 4 intervals. A step fails when
# E1(final) - E1(O), unrounded, is below -max_drop - 1e-12 (0.2 on the normalised value; R8-5); bits = E1 * log2(13) are
# reported beside it. accept.py decides whether a failure blocks.
E1_RULE = dict(id="E1", version="E1/2 (unrounded, 1e-12)", term="melody.interval_entropy", side="chart", source="midigenesis suggest (scorer CHART term)",
               max_drop=0.2, tolerance=1e-12, bins=13, normaliser="log2(13)", report_only=False)


E1_TOLERANCE = 1e-12  # R8-5: the E1 limit's float tolerance (an exact -0.2 drop passes)


def entropy_check(final_norm, o_norm, rule=None, new_step=True):
    """E1 decision from the scorer's term values (None when the scorer reports the term unknown)."""
    rule = dict(E1_RULE, **(rule or {}))
    bits = lambda x: None if x is None else x * math.log2(rule["bins"])
    raw = None if final_norm is None or o_norm is None else final_norm - o_norm
    # R8-5: compare the unrounded difference with the limit, with a stated tolerance of 1e-12 so binary float noise on
    # an exact 0.2 drop does not fail it (an exact -0.2 passes); the 12-decimal rounding is only for the record.
    outcome = "unmeasured" if raw is None else "fail" if raw < -rule["max_drop"] - rule.get("tolerance", E1_TOLERANCE) else "pass"
    delta = None if raw is None else round(raw, 12)
    codes = {"unmeasured": ["e1_unmeasured"], "fail": ["e1_entropy_drop"]}.get(outcome, [])
    mode = bool(new_step) and not rule["report_only"]
    return dict(rule=rule, final=dict(norm=final_norm, bits=bits(final_norm)), o=dict(norm=o_norm, bits=bits(o_norm)),
                delta=delta, delta_bits=None if delta is None else round(bits(final_norm) - bits(o_norm), 12),
                outcome=outcome, codes=codes, blocking_mode=mode, blocking=mode and outcome == "fail")


# Hook survival (owner decisions 161 and 163, MG-3640): report only, never a cause. Music's frozen hook map
# (hookmaps/maps/<id>.json) lists O's hook occurrences on the lead's top line; this is Music's hooksurv.py method on the
# final MIDI: the top line (highest key per onset, drum channel 10 left out); per occurrence tick the first top-line note
# within +-PPQ/8 ticks; exact when the keys equal the map's, transposed when all are found with the map's intervals.
HOOK_LABEL = "lead/hook replaced"


def lead_top_line(raw, track):
    """[(tick, key)] of the track's highest key per onset, drum channel left out, sorted by tick."""
    top = {}
    for e in note_events(raw):
        if e["track_name"] == track and e["channel"] != 10:
            top[e["onset"]] = max(top.get(e["onset"], -1), e["pitch"])
    return sorted(top.items())


def hook_survival(hookmap, child_raw, o_midi_sha256):
    m = hookmap
    out = dict(id=m.get("id"), status=m.get("status"), lead_track=m.get("lead_track"), occurrences=0, exact=0,
               transposed=0, lost=0, lost_at=[], survival=None, label=None)
    if m.get("o_midi_sha256") != o_midi_sha256:
        return dict(out, status="map_mismatch", reason="the hook map is for another O MIDI")
    if m.get("status") != "mapped":
        return dict(out, reason=m.get("reason") or "title not mapped")
    occ = m.get("occurrences") or []
    if not occ:
        return dict(out, reason="the map has no hook occurrence")
    line = lead_top_line(child_raw, m["lead_track"])
    ticks = [t for t, _ in line]
    tol = int.from_bytes(child_raw[12:14], "big") // 8
    for oc in occ:
        keys = []
        for t in oc["ticks"]:
            i = bisect.bisect_left(ticks, t - tol)
            keys.append(line[i][1] if i < len(line) and line[i][0] <= t + tol else None)
        if keys == oc["keys"]:
            out["exact"] += 1
        elif None not in keys and [b - a for a, b in zip(keys, keys[1:])] == m["hook_intervals"]:
            out["transposed"] += 1
        else:
            out["lost"] += 1
            out["lost_at"].append("bar %s beat %s: %s -> %s" % (oc.get("bar"), oc.get("beat"), oc["keys"], keys))
    out.update(occurrences=len(occ), lost_at=out["lost_at"][:5],
               survival=(out["exact"] + out["transposed"]) / len(occ))
    out["label"] = HOOK_LABEL if out["survival"] == 0 else None
    return out


# MG-3691: the decision-171 label from the step's MG-3649 edit traces (mg.edit.trace/1), never from a registration flag.
GEN171_RULE = dict(version="MG-3691", non_generator_ops=["changes", "input_policy", "policy", "replace", "write"],
                   post_edit_fields=["duration", "pitch"], policies=["keep-attack-count", "allow"],
                   default_policy="keep-attack-count", post_edit_list=20,
                   note="a generator op is any other op (a catalogue strategy id); attack counts are checked against "
                        "the parent; a lane is exempt only when a generator edited it")
TRACE_KEYS = ("lane", "section", "before_sha256", "after_sha256", "directives", "occurrences")


def trace_objects(doc):
    """The traces in one file: a trace, a list of traces, or a chart-tool result (edit_trace or scopes[].edit_trace)."""
    if isinstance(doc, list):
        items = doc
    elif isinstance(doc, dict) and "edit_trace" in doc:
        items = [doc["edit_trace"]]
    elif isinstance(doc, dict) and isinstance(doc.get("scopes"), list):
        items = [s.get("edit_trace") if isinstance(s, dict) else None for s in doc["scopes"]]
    else:
        items = [doc]
    ok = items and all(isinstance(t, dict) and t.get("schema") == "mg.edit.trace/1" and all(k in t for k in TRACE_KEYS)
                       for t in items)
    return items if ok else None


def read_traces(refs, folder):
    """refs: the contract's [{path, sha256}] (paths relative to folder) or plain paths (--trace). Returns
    (traces, sha256 list, refusal reason or None)."""
    traces, shas = [], []
    if not refs:
        return [], [], "no edit trace"
    for r in refs:
        name = r.get("path") if isinstance(r, dict) else str(r)
        path = Path(folder) / str(name) if isinstance(r, dict) else Path(r)
        if not name or not path.is_file():
            return [], shas, "trace %s missing" % name
        got = file_hash(path)
        shas.append(got)
        if isinstance(r, dict) and r.get("sha256") != got:
            return [], shas, "trace %s does not match its recorded sha256" % name
        try:
            items = trace_objects(json.loads(path.read_text(encoding="utf-8")))
        except (ValueError, OSError, UnicodeDecodeError):
            items = None
        if items is None:
            return [], shas, "trace %s is not an edit trace" % name
        traces += items
    return traces, shas, None


def join_edits(traces, parent_sha, final_sha):
    """Edits (traces with the same before and after source hash) ordered from the parent's source to the final's; a
    trace off that path, a fork or a gap refuses. Returns (edits, reason)."""
    if parent_sha == final_sha:
        return [], "no edit between the parent and the final source"
    groups = {}
    for t in traces:
        groups.setdefault((t["before_sha256"], t["after_sha256"]), []).append(t)
    edits, at, used = [], parent_sha, set()
    while at != final_sha:
        nxt = [k for k in groups if k[0] == at and k not in used]
        if len(nxt) != 1:
            return [], "the traces do not join the parent to the final"
        used.add(nxt[0])
        edits.append(groups[nxt[0]])
        at = nxt[0][1]
    if len(used) != len(groups):
        return [], "the traces do not join the parent to the final"
    return edits, None


def gen171_provenance(edits, track_of, policy=None):
    """Label (gen171, gen171+post-edit, none), generator ids, post edits and the lanes exempt from the attack-count
    rule. track_of(lane, section) gives the MIDI track name or None. A generator note is the after note of a generator
    directive's added, changed or trimmed occurrence (reverted ones leave the note as it was), followed through later
    edits by (lane, section, onset, duration, pitch). A post edit is a later non-generator change of a generator note's
    pitch or duration, or its removal; inside a trace that also has a generator directive the order is not visible, so
    every such change by a non-generator directive counts (conservative). Onset and velocity changes never count."""
    rule = GEN171_RULE
    policy = policy or rule["default_policy"]
    if policy not in rule["policies"]:
        raise ValueError("post-edit policy must be one of %s" % ", ".join(rule["policies"]))
    gen = Counter()
    generators, post, gen_lanes, other_lanes, tracks = set(), [], set(), set(), {}
    key = lambda t, n: (t["lane"], t["section"], n["onset"], n["duration"], n["pitch"])
    for edit in edits:
        for t in edit:
            lane = (t["lane"], t["section"])
            if lane not in tracks:
                tracks[lane] = track_of(*lane)
                if tracks[lane] is None:
                    return None, "trace lane %s section %s names no track" % lane
            ops = {d["index"]: d["op"] for d in t["directives"]}
            gdirs = {i for i, op in ops.items() if op not in rule["non_generator_ops"]}
            mixed = bool(gdirs) and len(gdirs) < len(ops)
            for o in t["occurrences"]:
                b, a, kind = o.get("before"), o.get("after"), o["kind"]
                if kind == "reverted":
                    continue
                on_gen = b is not None and gen[key(t, b)] > 0
                if o["directive"] in gdirs or (kind == "removed" and o.get("reason") == "strategy" and gdirs):
                    generators.add(ops.get(o["directive"]) if o["directive"] in gdirs else ops[min(gdirs)])
                    gen_lanes.add(tracks[lane])
                    if on_gen:
                        gen[key(t, b)] -= 1
                    if a is not None and kind in ("added", "changed", "trimmed"):
                        gen[key(t, a)] += 1
                    continue
                fields = sorted(set(o.get("changed_fields") or []) & set(rule["post_edit_fields"]))
                edited = kind == "removed" or (kind in ("changed", "trimmed") and fields)
                if edited and (on_gen or (mixed and b is not None)):
                    post.append(dict(lane=t["lane"], section=t["section"], track=tracks[lane], op=ops.get(o["directive"]),
                                     kind=kind, fields=["removed"] if kind == "removed" else fields, before=b,
                                     after=None if kind == "removed" else a))
                elif kind in ("added", "removed"):
                    other_lanes.add(tracks[lane])
                if on_gen:   # follow the note to its new values (or drop it)
                    gen[key(t, b)] -= 1
                    if a is not None and kind != "removed":
                        gen[key(t, a)] += 1
    label = "none" if not generators else "gen171+post-edit" if post else "gen171"
    allowed = label == "gen171" or (label == "gen171+post-edit" and policy == "allow")
    exempt = sorted(gen_lanes - other_lanes) if allowed else []
    return dict(label=label, generators=sorted(generators), post_edits=post[:rule["post_edit_list"]],
                post_edit_count=len(post), exempt_lanes=exempt, generator_lanes=sorted(gen_lanes),
                policy=policy), None
