"""MG-795 governance.r6_cleanroom_compare: `evidence.py cleanroom --reference A --candidate B` reports `identical` for
two bundles of the same run folder, for a pair that differs only in a binary hash (named as the environment field
binary_sha256_informational) and for a pair that differs only in run-log text and timestamps; the report files equal
stdout and hold no absolute path; the summaries equal compare-golden.json."""
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cleanroom_common as C  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_cleanroom_compare"
BIN_FIELD = "configurations.release.clis.midigenesis.binary_sha256_informational"


def plant_binary(d: Path):
    C.replace(d / "E-81/manifest.json", b'"f00d"', b'"beef"')


def plant_times(d: Path):
    C.replace(d / "run.log", b"2026-12-05T10:00:00Z", b"2026-12-06T23:59:59Z")
    C.replace(d / "E-81/manifest.json", b'"started_utc": "2026-12-05T10:00:00Z"', b'"started_utc": "2026-12-07T01:02:03Z"')


def main():
    f, got = [], {}
    write = "--write-golden" in sys.argv
    tmp = Path(tempfile.mkdtemp(prefix="mg795c-"))
    try:
        for label, plant in (("identical", None), ("binary_hash", plant_binary), ("timestamps", plant_times)):
            ref, cand = C.pair(tmp, label, plant)
            rep = tmp / label / "report"
            r = C.run("--reference", ref, "--candidate", cand, "--report-dir", rep)
            if r.returncode != 0 or not r.doc:
                f.append(f"{label}: exit {r.returncode}: {r.stderr}")
                continue
            doc = r.doc
            got[label] = C.summary(doc)
            if doc["outcome"] != "identical":
                f.append(f"{label}: outcome {doc['outcome']}, want identical")
            if doc["reference"]["content_root"] != doc["candidate"]["content_root"]:
                f.append(f"{label}: content roots differ")
            if doc["mode"] != "compare" or doc["schema"] != "midigenesis.r6.cleanroom_report.v1":
                f.append(f"{label}: mode/schema {doc['mode']} {doc['schema']}")
            js = (rep / "cleanroom-report.json").read_text(encoding="utf-8")
            if json.loads(js) != doc:
                f.append(f"{label}: cleanroom-report.json differs from stdout")
            md = (rep / "cleanroom-report.md").read_text(encoding="utf-8")
            if "**identical**" not in md:
                f.append(f"{label}: cleanroom-report.md lacks the outcome")
            if str(tmp) in js or str(tmp).replace("\\", "/") in js:
                f.append(f"{label}: absolute path in the report")
        env = {d["path"]: d["fields"] for d in got.get("binary_hash", {}).get("environment_differences", [])}
        if env.get("raw/E-81/manifest.json") != [BIN_FIELD]:
            f.append(f"binary hash not named as an environment field: {env}")
        if got.get("identical", {}).get("environment_differences"):
            f.append("identical pair lists environment differences")
        env = {d["path"]: d["fields"] for d in got.get("timestamps", {}).get("environment_differences", [])}
        if env.get("raw/run.log") != ["bytes"] or env.get("raw/E-81/manifest.json") != ["started_utc"]:
            f.append(f"timestamp pair environment differences: {env}")
        golden = C.HERE / "compare-golden.json"
        if write:
            golden.write_bytes((json.dumps(got, indent=2, sort_keys=True) + "\n").encode("utf-8"))
        elif json.loads(golden.read_text(encoding="utf-8")) != got:
            f.append("summaries differ from compare-golden.json")
    finally:
        cleanup_temp(tmp)
    return C.PP.report(NAME, f, "identical, binary-hash-only and timestamp-only pairs; golden summaries")


if __name__ == "__main__":
    sys.exit(main())
