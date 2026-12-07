"""MG-791 governance.r6_bundle_volatile_split: no content entry of a planted run's bundle (and of the committed synthetic
run folder's) holds a volatile key name, an ISO 8601 timestamp or an absolute path; the environment part holds the run
log, the raw manifests with their start and end UTC and environment.json with the host; a volatile key nested in a list
is absent from the content copy and present in the raw copy."""
import json
import re
import shutil
import sys
import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "orchestrator"))
import pipeline_plant as PP  # noqa: E402
import evidence  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_bundle_volatile_split"


def scan(zpath: Path, label: str, f: list):
    with zipfile.ZipFile(zpath) as z:
        names = z.namelist()
        for n in names:
            if not n.startswith("content/") or n.endswith(".mid"):
                continue
            text = z.read(n).decode("utf-8", "replace")
            keys = [k for k in evidence.VOLATILE_KEYS if f'"{k}"' in text]
            iso = evidence.ISO.search(text)
            path = evidence.ABS.search(text) or re.search(r'"/[A-Za-z]', text)
            if keys or iso or path:
                f.append(f"{label} {n}: keys {keys} timestamp {iso and iso.group(0)} path {path and path.group(0)}")
        env = json.loads(z.read("environment/environment.json"))
        if not env.get("host") or "environment/raw/run.log" not in names:
            f.append(f"{label}: environment part lacks the host or the run log")
        data = {n: z.read(n) for n in names}
        return data.__getitem__, names


def main():
    bins = PP.bins_from_args()
    f = []
    tmp = Path(tempfile.mkdtemp(prefix="mg791s-"))
    try:
        run = tmp / "fixture-run"
        shutil.copytree(HERE / "fixture-run", run)
        with PP.Pipeline(["E81"], git=False) as p:
            p.run("bundle", str(run))
        read, names = scan(run / "bundle.zip", "fixture", f)
        content = json.loads(read("content/summary.json"))
        raw = json.loads(read("environment/raw/summary.json"))
        if "pid" in content.get("probe", [{}])[0] or raw["probe"][0].get("pid") != 4242:
            f.append(f"nested list key: content {content.get('probe')} raw {raw.get('probe')}")
        if "started_utc" not in json.loads(read("environment/raw/E-81/manifest.json")):
            f.append("raw manifest without its start time")
        with PP.three(bins) as p:
            out = p.tmp / "run"
            r = p.run("run-all", "--dev-bin", PP.dev_bin(bins), "--out", str(out))
            if r.returncode or not (out / "bundle.zip").is_file():
                f.append(f"planted run: exit {r.returncode} {r.stderr[-300:]}")
            else:
                read, names = scan(out / "bundle.zip", "planted", f)
                for e in ("E-81", "E-82", "E-83"):
                    m = json.loads(read(f"environment/raw/{e}/manifest.json"))
                    if not (m.get("started_utc") and m.get("ended_utc")):
                        f.append(f"{e}: raw manifest without start and end UTC")
                if "environment/raw/journal.jsonl" not in names or "content/journal.jsonl" in names:
                    f.append("the journal is not an environment file")
    finally:
        cleanup_temp(tmp)
    return PP.report(NAME, f, "content free of volatile keys, timestamps and paths; environment holds them")


if __name__ == "__main__":
    sys.exit(main())
