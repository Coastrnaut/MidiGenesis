"""400 USD study, design v7.1 sections 20 and 21 item 1: the G1 profile extraction script. Writer and runner: EL.

Its sha256 goes into H1 before it runs. It reads the H1 manifest (manifest.py output) and, from every listed file,
only these fields of every request of the study's model id, pooled, with no status, lane, arm, brief, effort or
outcome filter:
  output_tokens  the "output_tokens" field of the request's result line;
  latency_ms     the "wall_ms" field of the same result line (the wire log's name for the request's latency);
  effort         the "effort" field of the request's dispatch line, "absent" when the line has none (never
                 inferred from any other field or file; research ruling 139 item 4).
To find those it also reads, per line, only "event" (dispatch or result), "id" (pairs a result with its dispatch)
and, on dispatch lines, "model" (the study's model id). No other field is read.

Rules, in order:
  1. Every listed file must exist and hash to the manifest's sha256; else the run stops with exit 1 and publishes
     nothing.
  2. A request = a dispatch line whose model is --model. Its result line is the next result line with the same id in
     the same file. A request with no result line has no output_tokens or latency_ms; it is counted only as
     "requests without a result line" and adds no value to either percentile.
  3. Published values only: n, and for output_tokens and latency_ms the p50, p90 and p99 by the nearest-rank rule
     (the value at position ceil(p/100 * count) of the sorted values), plus the count of requests per effort value.
  4. Fallback (design section 21 item 1) only when n = 0: output 3000 tokens, latency p99 120,000 ms.

Usage: python -I extract_profile.py --repo DIR --manifest FILE --model claude-opus-5-5 --out FILE
Exit: 0 profile written; 1 a listed file is missing or does not match the manifest; 2 usage error.
"""
import argparse
import hashlib
import json
import math
import os
import sys


def nearest_rank(values, p):
    ordered = sorted(values)
    return ordered[max(1, math.ceil(p / 100 * len(ordered))) - 1]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True, help="the output repository checkout the manifest names")
    ap.add_argument("--manifest", required=True)
    ap.add_argument("--model", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    header, listed = [], []
    with open(a.manifest, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("#"):
                header.append(line)
            elif line:
                sha, _mtime, path = line.split("  ", 2)
                listed.append((sha, path))
    if any("INVALID" in h for h in header[:1]):
        print("the manifest is marked INVALID; nothing extracted")
        return 1

    output_tokens, latency_ms, effort, no_result = [], [], {}, 0
    for sha, path in listed:
        full = os.path.join(a.repo, path)
        if not os.path.isfile(full):
            print("listed file missing: " + path)
            return 1
        with open(full, "rb") as f:
            data = f.read()
        if hashlib.sha256(data).hexdigest() != sha:
            print("listed file does not match the manifest sha256: " + path)
            return 1
        open_requests = {}  # id -> effort, for dispatch lines of the study's model still waiting for a result
        for raw in data.decode("utf-8", errors="replace").splitlines():
            try:
                line = json.loads(raw)
            except ValueError:
                continue
            if not isinstance(line, dict):
                continue
            event = line.get("event")
            if event == "dispatch" and line.get("model") == a.model:
                if line.get("id") in open_requests:
                    no_result += 1
                open_requests[line.get("id")] = str(line["effort"]) if "effort" in line else "absent"
            elif event == "result" and line.get("id") in open_requests:
                value = open_requests.pop(line.get("id"))
                effort[value] = effort.get(value, 0) + 1
                if isinstance(line.get("output_tokens"), (int, float)):
                    output_tokens.append(line["output_tokens"])
                if isinstance(line.get("wall_ms"), (int, float)):
                    latency_ms.append(line["wall_ms"])
        for value in open_requests.values():
            effort[value] = effort.get(value, 0) + 1
            no_result += 1

    n = sum(effort.values())
    with open(a.manifest, "rb") as f:
        manifest_sha = hashlib.sha256(f.read()).hexdigest()
    with open(__file__, "rb") as f:
        script_sha = hashlib.sha256(f.read()).hexdigest()
    profile = {
        "schema": "study400.g1_profile/1",
        "extraction_script_sha256": script_sha,
        "manifest_sha256": manifest_sha,
        "manifest_header": header,
        "model": a.model,
        "fields_read": ["output_tokens", "latency_ms (wire field wall_ms)", "effort"],
        "n": n,
        "requests_without_a_result_line": no_result,
        "effort_counts": dict(sorted(effort.items())),
        "fallback_used": n == 0,
    }
    for name, values in (("output_tokens", output_tokens), ("latency_ms", latency_ms)):
        profile[name] = {"count": len(values)}
        if values:
            profile[name].update({"p%d" % p: nearest_rank(values, p) for p in (50, 90, 99)})
    if n == 0:
        profile["fallback"] = {"output_tokens": 3000, "latency_ms_p99": 120000}
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        json.dump(profile, f, indent=2)
        f.write("\n")
    print(json.dumps({k: profile[k] for k in ("n", "output_tokens", "latency_ms", "effort_counts", "fallback_used")}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
