"""400 USD study, design v7.1 sections 20 and 21 item 1 (red team of the H1 step B2, B3, B5): the G1 profile
extraction script. Writer and runner: EL.

Its sha256 (git blob) goes into H1 before it runs. It reads the H1 manifest (manifest.py output) and, from every
listed file at the manifest's pinned output-repository commit, only the fields design section 21 item 1 names, for
every request of the study's model id, pooled, with no status, lane, arm, brief, effort or outcome filter:
  output_tokens, latency_ms, effort
A field that a request's lines do not carry is "absent"; nothing is inferred from another field or file (research
ruling 139 item 4), with ONE named mapping (research ruling 143, trace C:/GIT/MidiGenesis-tmp/study400/wall_ms-trace.md):
  latency_ms := wall_ms of wire.jsonl event:"result" rows only. Source and definition: LATENCY_SOURCE below.
  Excluded from latency_ms: result rows with failed_before_sending true, result rows whose failure_kind is "timeout"
  or "cancelled", and every other wall_ms field (song, window or run totals; any row that is not event:"result").
  These exclusions read "failed_before_sending" and "failure_kind" of result rows for latency only; the request still
  counts in n, in effort and in output_tokens. Timeouts and cancels are not dropped silently (research ruling 145):
  their count is published beside n and the percentiles, and with r = that count / (latency rows + that count), p99 is
  labelled "lower bound (timeouts excluded)" when r > 1% and p90 the same way when r > 10%.
Builds (research ruling 146): each listed file's build commit comes from the roots record the manifest names (its
blob sha256 is checked). latency_ms := wall_ms applies only to builds in LATENCY_BUILDS (3190b5597, 65bcd68d7, 0a05f7f21, 8555d5e46 after research step 4f); result rows
of other builds give no latency and are counted per build in the log. A missing or null "effort" counts as "absent".
"event", "id" and "model" are read only to select the study model's records; they are never published or computed
with (research ruling 144 item 2).
Time cut (research ruling 144 item 2): only lines whose own "utc" timestamp is at or before the manifest's T_cut are
used ("utc" with no UTC offset counts as unreadable). A line without a readable timestamp cuts its file there: it and every later line of that file are left out. The
log prints the number of lines left out and the files affected.

Which lines form one request: a dispatch line whose "model" is the study's model id opens a request; the next result
line with the same "id" in the same file belongs to it. "event", "id" and "model" are read only for that.

Rules, in order:
  1. The script refuses to run when its file differs from its git blob at HEAD (B2); its hash is the blob's sha256.
  2. The manifest is read as the git blob REV:PATH in --manifest-repo and hashed as that blob (no working file).
     --t-cut (YYYY-MM-DDTHH:MM:00-05:00) must equal the manifest's T_cut; else exit 2.
  2b. Every listed file is read as the git blob at the manifest's pinned commit (B5) and must hash to the manifest's
     sha256; else the run stops with exit 1 and publishes nothing.
  3. Published values (section 21 item 1 only): n (the number of requests); for output_tokens and latency_ms the
     p50, p90 and p99 by the nearest-rank rule (the value at position ceil(p/100 * count) of the sorted values
     present), or "absent" when no request carries the field; and the count of requests per effort value, "absent"
     counted as "absent".
  4. Fallback (section 21 item 1) only when n = 0: output 3000 tokens, latency p99 120,000 ms.
Every hash comes from mg_evidence (`sha256 --git-blob` for this script and the manifest, `sha256 --stdin` for the
bytes of each listed file as read); MG_EVIDENCE names that program or its folder.
The output also logs, outside the published values, the script hash, the manifest REV:PATH and blob sha256, PIN
(the pinned output-repository commit), T_cut, the model id and the fields read, for the RT extraction check.

Usage: MG_EVIDENCE=<mg_evidence> python -I extract_profile.py --repo DIR --manifest-repo DIR --manifest REV:PATH --t-cut T --model <lock-field model id> --out FILE
Exit: 0 profile written; 1 the manifest is INVALID or a listed file does not match it; 2 usage error, including a
script that differs from its committed blob.
"""
import argparse
import datetime
import json
import math
import os
import re
import subprocess
import sys

FIELDS = ("output_tokens", "latency_ms", "effort")
# research ruling 146 and step 4f: builds whose wall_ms is traced to the same timer; others publish "absent"
LATENCY_BUILDS = ("3190b5597", "65bcd68d7", "0a05f7f21", "8555d5e46")
LATENCY_SOURCE = ("tests/tools/real_validation.cpp:472-474,517 at 3190b5597: one non-streamed HTTP POST, client-side"
                  " end-to-end (DNS/TLS/JSON included), retries and rollover outside the timer")
LATENCY_EXCLUDED_KINDS = ("timeout", "cancelled")


def fail(text):
    """Usage error or blob mismatch: print the reason, exit 2."""
    print(text)
    sys.exit(2)


def git(repo, *args):
    return subprocess.run(["git", "-C", repo] + list(args), capture_output=True, check=True).stdout


def evidence(*args, data=None):
    """stdout of `mg_evidence <args>` (stdin: data); MG_EVIDENCE names the program or its folder."""
    tool = os.environ.get("MG_EVIDENCE", "")
    if os.path.isdir(tool):
        tool = os.path.join(tool, "mg_evidence.exe" if os.name == "nt" else "mg_evidence")
    if not os.path.isfile(tool):
        fail("set MG_EVIDENCE to the mg_evidence program or its folder")
    return subprocess.run([tool] + list(args), input=data, capture_output=True, check=True).stdout.decode("utf-8").strip()


def blob_hash(repo, spec):
    """The sha256 of the raw git blob REV:PATH (mg_evidence sha256 --git-blob)."""
    return evidence("sha256", "--git-blob", repo, spec)


def committed_self_hash():
    here = os.path.dirname(os.path.abspath(__file__))
    top = git(here, "rev-parse", "--show-toplevel").decode().strip()
    rel = os.path.relpath(os.path.abspath(__file__), top).replace("\\", "/")
    blob = git(top, "cat-file", "blob", "HEAD:" + rel)
    with open(__file__, "rb") as f:
        if f.read() != blob:
            fail("this script differs from its committed blob at HEAD; commit it (eol=lf) before running")
    return blob_hash(top, "HEAD:" + rel)


def is_number(value):
    return isinstance(value, (int, float)) and not isinstance(value, bool)


def read_builds(manifest_text):
    """Run folder -> build commit, from the roots record the manifest names (checked against its blob sha256)."""
    found = re.search(r"^# roots record: (\S+) in (.+), sha256 \(git blob\) ([0-9a-f]{64})$", manifest_text, re.MULTILINE)
    blob = git(found.group(2), "cat-file", "blob", found.group(1))
    if blob_hash(found.group(2), found.group(1)) != found.group(3):
        fail("the roots record differs from the sha256 the manifest names")
    builds = {}
    for line in blob.decode("utf-8").splitlines():
        if line.startswith("  (") and "; build " in line:
            builds[line.split()[1]] = line.rsplit("; build ", 1)[1].rstrip("]")
    return builds


def line_time(raw):
    """The line's own "utc" timestamp, or None when the line has none that can be read."""
    try:
        line = json.loads(raw)
        stamp = datetime.datetime.fromisoformat(line["utc"].replace("Z", "+00:00"))
        return (stamp, line) if stamp.tzinfo is not None else (None, None)  # no UTC offset: unreadable
    except (ValueError, KeyError, TypeError, AttributeError):
        return None, None


def nearest_rank(values, p):
    ordered = sorted(values)
    return ordered[max(1, math.ceil(p / 100 * len(ordered))) - 1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True, help="the output repository the manifest names")
    ap.add_argument("--manifest-repo", required=True, help="the repository holding the committed manifest")
    ap.add_argument("--manifest", required=True, help="REV:PATH of the committed manifest (its git blob is read and hashed)")
    ap.add_argument("--t-cut", required=True, help="T_cut as YYYY-MM-DDTHH:MM:00-05:00; must equal the manifest's")
    ap.add_argument("--model", required=True, help="the H1 lock-field model id")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    script_sha = committed_self_hash()
    if not re.fullmatch(r"\d{4}-\d\d-\d\dT\d\d:\d\d:00-05:00", a.t_cut):
        fail("--t-cut must have the form YYYY-MM-DDTHH:MM:00-05:00")
    manifest_bytes = git(a.manifest_repo, "cat-file", "blob", a.manifest)
    text = manifest_bytes.decode("utf-8")
    if " INVALID" in text.splitlines()[0]:
        print("the manifest is marked INVALID; nothing extracted")
        return 1
    rev = re.search(r"^# output repository: .* at pinned commit ([0-9a-f]{40})$", text, re.MULTILINE).group(1)
    listed = [line.split("  ", 2) for line in text.splitlines()[1:] if line and not line.startswith("#")]
    if re.search(r"^# T_cut: (\S+)$", text, re.MULTILINE).group(1) != a.t_cut:
        fail("--t-cut differs from the manifest's T_cut")
    t_cut = datetime.datetime.fromisoformat(a.t_cut)
    left_out, affected = 0, []
    timeouts_and_cancels = 0

    values = {"output_tokens": [], "latency_ms": []}
    effort, n = {}, 0
    builds = read_builds(text)
    files_by_build, absent_by_build = {}, {}
    for sha, _added, path in listed:
        build = builds.get(path.rpartition("/")[0], "not recorded")
        files_by_build[build] = files_by_build.get(build, 0) + 1
        data = git(a.repo, "cat-file", "blob", "%s:%s" % (rev, path))
        if evidence("sha256", "--stdin", data=data) != sha:
            print("listed file does not match the manifest sha256: " + path)
            return 1
        open_requests = {}  # id -> effort of a dispatch of the study's model still waiting for its result line
        rows = [raw for raw in data.decode("utf-8", errors="replace").splitlines() if raw.strip()]
        for i, raw in enumerate(rows):
            stamp, line = line_time(raw)
            if stamp is None:  # no timestamp: the file is cut here
                left_out += len(rows) - i
                affected.append(path)
                break
            if stamp > t_cut:
                left_out += 1
                if path not in affected:
                    affected.append(path)
                continue
            if line.get("event") == "dispatch" and line.get("model") == a.model:
                n += 1
                value = "absent" if line.get("effort") is None else str(line["effort"])  # missing or null
                effort[value] = effort.get(value, 0) + 1
                open_requests[line.get("id")] = True
            elif line.get("event") == "result" and open_requests.pop(line.get("id"), None):
                if is_number(line.get("output_tokens")):
                    values["output_tokens"].append(line["output_tokens"])
                if build not in LATENCY_BUILDS:  # ruling 146: wall_ms of this build is not traced
                    absent_by_build[build] = absent_by_build.get(build, 0) + 1
                    continue
                latency_excluded = line.get("failed_before_sending") is True or line.get("failure_kind") in LATENCY_EXCLUDED_KINDS
                if line.get("failed_before_sending") is not True and line.get("failure_kind") in LATENCY_EXCLUDED_KINDS:
                    timeouts_and_cancels += 1
                if is_number(line.get("wall_ms")) and not latency_excluded:
                    values["latency_ms"].append(line["wall_ms"])

    profile = {
        "schema": "study400.g1_profile/2",
        "log": {
            "writer": "EL",
            "extraction_script_sha256_git_blob": script_sha,
            "manifest": a.manifest,
            "manifest_sha256_git_blob": blob_hash(a.manifest_repo, a.manifest),
            "pin": rev,
            "t_cut": a.t_cut,
            "model": a.model,
            "fields_read": list(FIELDS),
            "files_by_build": dict(sorted(files_by_build.items())),
            "time_cut": {"t_cut": t_cut.isoformat(), "lines_left_out": left_out, "files_affected": affected},
            "latency_ms_mapping": {
                "latency_ms": "wall_ms of wire.jsonl event:result rows only (research ruling 143)",
                "source_and_definition": LATENCY_SOURCE,
                "builds_allowed": list(LATENCY_BUILDS),
                "source_by_build": {b: (LATENCY_SOURCE if b == "3190b5597" else "same mapping, traced for %s by research step 4f" % b)
                                    if b in LATENCY_BUILDS else "not traced; latency_ms absent"
                                    for b in sorted(set(files_by_build) | set(LATENCY_BUILDS))},
                "result_rows_absent_by_build": dict(sorted(absent_by_build.items())),
                "excluded": ["result rows with failed_before_sending true", "result rows with failure_kind timeout or cancelled",
                             "every other wall_ms field (song, window or run totals; rows other than event:result)"],
            },
        },
        "n": n,
        "latency_timeouts_and_cancels_excluded": timeouts_and_cancels,
        "effort_counts": dict(sorted(effort.items())),
    }
    for name, found in values.items():
        profile[name] = {"p%d" % p: nearest_rank(found, p) for p in (50, 90, 99)} if found else "absent"
    share = timeouts_and_cancels / (len(values["latency_ms"]) + timeouts_and_cancels) if timeouts_and_cancels else 0.0
    if isinstance(profile["latency_ms"], dict):
        labels = {}
        if share > 0.01:
            labels["p99"] = "lower bound (timeouts excluded)"
        if share > 0.10:
            labels["p90"] = "lower bound (timeouts excluded)"
        if labels:
            profile["latency_ms"]["labels"] = labels
    profile["fallback_used"] = n == 0
    if n == 0:
        profile["fallback"] = {"output_tokens": 3000, "latency_ms_p99": 120000}
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        json.dump(profile, f, indent=2)
        f.write("\n")
    print(json.dumps({k: profile[k] for k in ("n", "latency_timeouts_and_cancels_excluded", "output_tokens", "latency_ms",
                                              "effort_counts", "fallback_used")}))
    print("time cut: %d lines left out; files affected: %s" % (left_out, ", ".join(affected) or "none"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
