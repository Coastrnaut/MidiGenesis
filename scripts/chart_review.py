"""Offline comparison of caller-specified edits. Requires the matching MG-3605 tools."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def digest(data):
    return hashlib.sha256(data).hexdigest()


def require(ok, message):
    if not ok:
        raise ValueError(message)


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
        self.credit = credit
        self.cli = folder / "midigenesis.exe"
        self.studio = folder / "midigenesis_studio_core.exe"
        self.deadline = deadline
        self.work = work
        self.dialect = dialect
        self.weights = weights

    def remaining(self):
        left = self.deadline - time.monotonic()
        if left <= 0:
            raise BudgetExpired
        return left

    def call(self, *args, binary=False):
        try:
            child = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                   stdin=subprocess.DEVNULL, timeout=self.remaining(), cwd=self.work)
        except subprocess.TimeoutExpired as error:
            raise BudgetExpired from error
        self.remaining()
        if child.returncode:
            raise ValueError(child.stderr.decode("utf-8", "replace").strip()[:360]
                             or f"{args[1]} failed ({child.returncode})")
        return None if binary else json.loads(child.stdout)

    def extract(self, source, lane, section):
        return self.call(self.cli, "chart-extract", source, "--dialect", self.dialect,
                         "--section", str(section), "--lane", lane, "--boundary-policy", "preserve")

    def score(self, source, lead, track):
        common = (source, "--dialect", self.dialect, "--json")
        check = self.call(self.studio, "studio", "chart", "check", *common)["result"]
        require(check["accepted"], "chart failed validation")
        chart = self.call(self.studio, "studio", "chart", "analyze", *common,
                          "--weights", self.weights, "--lead-lane", lead)["result"]
        require([x["lane"] for x in chart["leads"]] == [lead], "chart lead mismatch")
        require(chart["leads"][0]["onsets"] >= 5, "insufficient lead observations")
        mid = source.with_suffix(".mid")
        credit = ("--credit", self.credit) if self.credit is not None else ()
        self.call(self.cli, "midi-export", source, "--dialect", self.dialect, "--out", mid, *credit, binary=True)
        midi = self.call(self.cli, "analyze", mid, "--weights", self.weights, "--melody-track", track)
        require(midi["melodySource"]["tracks"] == [track], "MIDI lead mismatch")
        raw = mid.read_bytes()
        require(raw[:4] == b"MThd" and len(raw) >= 14, "missing MIDI header")
        tracks = int.from_bytes(raw[10:12], "big")
        require(tracks > 1 and int.from_bytes(raw[12:14], "big") == 480, "invalid MIDI layout")
        c, m = chart["composite"], midi["composite"]
        require(c["weights"] == m["profile"] == self.weights, "weight profile changed")
        metrics = {"chart": {k: number(v) for k, v in chart["metrics"].items() if v not in (None, 'unknown')},
                   "midi": {k: number(v["value"]) for k, v in midi["metrics"].items() if not v["unknown"]}}
        summary = dict(chart=number(c["value"]), midi=number(m["score"]),
                       chart_coverage=number(c["coverage"]), midi_coverage=number(m["coverage"]),
                       excluded=sorted(c["excluded"]), basis=[c["basis"], m["basis"]],
                       warnings=check["counts"]["warning"], hard_gate=midi["hardGatePassed"],
                       midi_tracks=tracks, midi_sha256=digest(raw),
                       gate_reasons=midi.get("hardGateReasons", []))
        return summary, metrics

    def candidate(self, base, part, edit, lead, track, tracks):
        require(isinstance(edit, dict), "edit must be an object")
        fields = set(edit) - {"note_indices"}
        morph = set(edit) == {"morph"}
        require(morph or (len(fields) == 1 and fields <= {"transpose", "transpose_degrees", "pitch_range"}),
                "specify morph or one pitch operation with optional note_indices")
        request = self.work / "request.json"
        request.write_text(json.dumps({**part["request"], **edit}, allow_nan=False), encoding="utf-8")
        out = self.work / "proposal.mgchart"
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
        if morph:
            expected = [n["pitch"] for n in before["notes"]]
            for change in edit["morph"].get("changes", []):
                if "pitch" in change:
                    expected[change["index"] - 1] = change["pitch"]
            require(sorted(expected) == sorted(n["pitch"] for n in after["request"]["notes"]),
                    "unexpected pitch or attack count change")
        else:
            require(performance(before["notes"]) == performance(after["request"]["notes"]),
                    "timing, attack count or dynamics changed")
        scores, metrics = self.score(out, lead, track)
        require(scores["midi_tracks"] == tracks, "exported track count changed")
        self.remaining()
        return scores, metrics, data, proposal


def compare(baseline, reference, scores, metrics):
    delta = {k: scores[k] - baseline[k] for k in ("chart", "midi")}
    changes = {k: {name: val - reference[k][name] for name, val in metrics[k].items()
                   if name in reference[k] and val != reference[k][name]} for k in metrics}
    if not scores["hard_gate"]:
        reason = "MIDI hard gate failed"
    elif scores["midi_sha256"] == baseline["midi_sha256"]:
        reason = "identical MIDI"
    elif scores["warnings"] > baseline["warnings"]:
        reason = "additional chart warnings"
    elif (any(scores[k] != baseline[k] for k in ("chart_coverage", "midi_coverage", "excluded", "basis"))
          or any(metrics[k].keys() != reference[k].keys() for k in metrics)):
        reason = "measurement coverage changed"
    elif min(delta.values()) <= 1e-9:
        reason = "both scores must improve"
    else:
        reason = "eligible"
    return dict(scores=scores, delta=delta, metric_delta=changes, status=reason)


def rank(row):
    gains = row["delta"].values()
    return min(gains), sum(gains), -row["index"]


def patch_profile(path, dialect, lane):
    if path is None:
        return None
    raw = bounded_file(path, 16384)
    profile = json.loads(raw, object_pairs_hook=unique)
    require(isinstance(profile, dict) and set(profile) <=
            {"dialect", "lane", "patch", "blocked_keys", "allowed_keys"}, "invalid patch profile")
    require(profile.get("dialect") == dialect and profile.get("lane") == lane,
            "patch profile does not match dialect and edited lane")
    require(isinstance(profile.get("patch"), str) and profile["patch"].strip(), "missing patch name")
    for field in ("blocked_keys", "allowed_keys"):
        keys = profile.get(field, [])
        require(isinstance(keys, list) and all(type(k) is int and 0 <= k <= 127 for k in keys)
                and len(set(keys)) == len(keys), "invalid patch key list")
    require("allowed_keys" not in profile or profile["allowed_keys"], "empty allowed_keys")
    require(profile.get("blocked_keys") or profile.get("allowed_keys"), "empty patch profile")
    require(not set(profile.get("blocked_keys", [])).intersection(profile.get("allowed_keys", [])),
            "conflicting patch keys")
    return {**profile, "sha256": digest(raw)}


def check_patch(row, added, profile):
    # The caller knows the loaded patch. MIDI alone cannot prove a sample sounded.
    keys = {n["pitch"] for n in added}
    blocked = set()
    if profile:
        blocked = keys.intersection(profile.get("blocked_keys", []))
        if "allowed_keys" in profile:
            blocked.update(keys.difference(profile["allowed_keys"]))
    row["patch_check"] = dict(status="blocked" if blocked else "unverified",
                              blocked_keys=sorted(blocked), changed_keys=sorted(keys))
    if blocked and row["status"] == "eligible":
        row["status"] = "patch key blocked"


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


def review(args):
    start = time.monotonic()
    require(math.isfinite(args.seconds) and 0 < args.seconds <= 30, "budget must be in (0,30] seconds")
    require(args.section >= 1 and (args.lead_section is None or args.lead_section >= 1), "invalid section")
    require(0 <= args.tie_tolerance <= 1, "invalid tie tolerance")
    for path in (args.source, args.edits, args.bin_dir, args.patch_check):
        if path is None:
            continue
        require("holdout" not in str(path.absolute()).lower() and "holdout" not in str(path.resolve()).lower(),
                "restricted input")
    profile = patch_profile(args.patch_check, args.dialect, args.lane)
    original = bounded_file(args.source, 262144)
    require(digest(original) == args.sha256.lower(), "stale source SHA-256")
    edits = json.loads(bounded_file(args.edits, 524288), object_pairs_hook=unique,
                       parse_constant=lambda _: require(False, "nonfinite input"))
    require(isinstance(edits, list) and 1 <= len(edits) <= 256, "expected 1..256 explicit edits")
    report = dict(schema="mg.chart.review/1", source_sha256=digest(original), dialect=args.dialect,
                  weights=args.weights, lead=args.lead, lane=args.lane, section=args.section,
                  budget_seconds=args.seconds, requested=len(edits), results=[], ranking=[],
                  timed_out=False, recommendation=None, decision="retain original")
    report.update(patch_profile=profile, tie_tolerance=args.tie_tolerance,
                  warning="Patch audibility unverified. Key filters cannot verify the loaded instrument or mix.")
    best = None
    try:
        with tempfile.TemporaryDirectory(prefix="mg-review-") as folder:
            work = Path(folder)
            require(args.credit is None or 0 < len(args.credit) <= 4096, "invalid credit length")
            runner = Review(args.bin_dir.resolve(), start + args.seconds, work, args.dialect, args.weights, args.credit)
            report["credit_override"] = args.credit is not None
            base = work / "original.mgchart"
            base.write_bytes(original)
            part = runner.extract(base, args.lane, args.section)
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
            report["baseline"] = baseline
            for index, edit in enumerate(edits, 1):
                runner.remaining()
                row = dict(index=index, edit=edit)
                try:
                    scores, metrics, data, proposal = runner.candidate(
                        base, part, edit, args.lead, track, baseline["midi_tracks"])
                    row.update(compare(baseline, reference, scores, metrics))
                    check_patch(row, proposal["added"], profile)
                    row.update(source_sha256=digest(data), changes=len(proposal["removed"]))
                    if row["status"] == "eligible" and (best is None or rank(row) > best[0]):
                        best = (rank(row), dict(index=index, source=data.decode("utf-8"),
                                                source_sha256=digest(data), added=proposal["added"],
                                                removed=proposal["removed"]))
                except ValueError as error:
                    row.update(status="refused", reason=str(error))
                report["results"].append(row)
    except BudgetExpired:
        report["timed_out"] = True
    require(original == bounded_file(args.source, 262144), "source changed during review")
    report["ranking"] = [r["index"] for r in sorted(
        (r for r in report["results"] if r["status"] == "eligible"), key=rank, reverse=True)]
    report["near_ties"] = near_ties(report["results"], report["ranking"], args.tie_tolerance)
    if best:
        best[1]["patch_check"] = report["results"][best[1]["index"]-1]["patch_check"]
        report.update(recommendation=best[1], decision="review best completed candidate")
    report["completed"] = len(report["results"])
    report["elapsed_seconds"] = round(time.monotonic() - start, 4)
    report["pending"] = len(edits) - report["completed"]
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--sha256", required=True, help="expected SHA-256 of the original file")
    parser.add_argument("--dialect", required=True, choices=("funk", "industrial"))
    parser.add_argument("--weights", required=True)
    parser.add_argument("--lane", required=True)
    parser.add_argument("--section", required=True, type=int)
    parser.add_argument("--lead", required=True, help="fixed pitched lane for both analyses")
    parser.add_argument("--lead-section", type=int, help="section with sounding lead for track lookup")
    parser.add_argument("--edits", required=True, type=Path, help="JSON array of independent explicit edits")
    parser.add_argument("--credit", help="exact existing export credit for every compared MIDI")
    parser.add_argument("--patch-check", type=Path, help="local JSON patch profile for the edited lane")
    parser.add_argument("--tie-tolerance", type=float, default=0.0001, help="absolute score gap on the 0 to 1 scale")
    parser.add_argument("--seconds", type=float, default=30)
    parser.add_argument("--bin-dir", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    try:
        report = review(args)
        print(json.dumps(report, allow_nan=False, separators=(",", ":")))
        return 0 if "baseline" in report else 3
    except (ValueError, OSError, KeyError, IndexError, TypeError, RecursionError, OverflowError) as error:
        print(json.dumps({"error": str(error), "recommendation": None}), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
