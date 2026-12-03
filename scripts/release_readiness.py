#!/usr/bin/env python3
"""MG-571 release readiness gate. Standard library only, offline, read-only except for its own report.

Aggregates the recorded Round 3 evidence into one status per readiness area and states the release decision, which is
always HOLD (owner decision OD-4 of 2026-11-30, reaffirmed 2026-12-01). Inputs: `.autonomy/ledger.json`, the evidence
logs and their SHA-256 digests, the MG-551 performance gate manifest, the newest MG-570 gate evidence report
(`verify-*.json`, schema midigenesis.gate-evidence), the hosted CI workflow files and the MG-299 packaging review.

Commands (all accept --root DIR, default: this repository):
  verify   print the readiness per area; exit 1 on an integrity error, 2 when an input is missing or unreadable
  write    write docs/lab/engineering/release/release-readiness.json and .md
  check    recompute and compare with the committed report (exit 1 when stale)

Area status (precedence no-go > pending > hold > go):
  no-go    a feature failed or blocked (not an owner hold), an integrity error, or a blocking finding (MG-551 manifest
           blockers, a newest CI verdict other than verified)
  pending  a feature not yet recorded as pass, or no recorded CI verdict
  hold     only owner holds remain (MG-010 withdrawn, MG-135 release candidate, open owner decisions)
  go       every feature passed with verified evidence and no blocking finding
Owner-pending real-validation sub-gates are listed separately and never count as passes.
MG-610: when the ledger declares Round 4, a tenth area `round4` covers MG-582..MG-610 plus recorded owner amendments
(MG-611) with the owner sub-gates MG-607, MG-608 and MG-609.
MG-612: when the ledger declares Round 5, an eleventh area `round5` covers MG-612..MG-643 with the owner sub-gate MG-642.

Rules: RR1 area ID not in the ledger; RR2 fake pass (no checks, no native-windows check, non-zero exit code, missing or
changed log, no source revision); RR3 real-validation pass without real evidence, with missing or changed evidence or
with a mock marker; RR4 a git tag exists or MG-135 is recorded as pass.

This tool never contacts a network service, never builds or runs tests, never creates tags or releases and never edits
the ledger. It makes no claim about musical quality or usability.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from ledger import NON_MOCK_KINDS, REAL_GATES  # noqa: E402
from final_reconcile import MOCK_WORD, ROUND4_AMENDMENTS, mock_marker  # noqa: E402

SCHEMA = "midigenesis.release_readiness"
LEDGER = ".autonomy/ledger.json"
EVIDENCE = ".autonomy/evidence"
PERF_MANIFEST = "docs/lab/engineering/rounds/round3/performance/gate-manifest.json"
WORKFLOWS = ".github/workflows"
PACKAGING = "docs/lab/engineering/licenses-review/packaging-review.md"
OUT_JSON = "docs/lab/engineering/release/release-readiness.json"
OUT_MD = "docs/lab/engineering/release/release-readiness.md"
REAL_KINDS = NON_MOCK_KINDS - {"native-windows"}
OWNER_HOLDS = {"MG-010": "withdrawn by owner decision", "MG-135": "release candidate held by owner decision OD-4"}
RELEASE_REASON = ("Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01): hold. No tag, no release and no "
                  "publication without the owner's separate, explicit authorization. This tool cannot change it.")
QUALITY = ("This gate reconciles recorded engineering evidence. It makes no claim about musical quality, usability or "
           "listening; automated checks are not user research, and owner-pending items are not done.")


def ids(lo: int, hi: int) -> list[str]:
    return [f"MG-{i:03d}" for i in range(lo, hi + 1)]


# key, title, feature IDs, owner real-validation sub-gate IDs
AREAS = [
    ("workspace", "Workspace and durability (MG-317..MG-356)", ids(317, 356), ["MG-351"]),
    ("provider", "Provider safety and privacy (MG-357..MG-376, MG-566, MG-576)", ids(357, 376) + ["MG-566", "MG-576"],
     ["MG-286", "MG-375", "MG-496"]),
    ("performance", "Performance (MG-542..MG-551)", ids(542, 551), ["MG-429"]),
    ("accessibility", "Accessibility (MG-537..MG-541, MG-568)", ids(537, 541) + ["MG-568"], ["MG-540", "MG-541"]),
    ("faults", "Fault suites (MG-558..MG-567)", ids(558, 567), ["MG-567"]),
    ("journeys", "Journeys (MG-466, MG-481, MG-511, MG-552..MG-557)", ["MG-466", "MG-481", "MG-511"] + ids(552, 557),
     ["MG-431", "MG-569"]),
    ("docs", "Documentation (MG-572..MG-578)", ids(572, 578), []),
    ("ci", "Continuous integration (MG-570)", ["MG-570"], ["MG-142"]),
    ("licensing", "Licensing and distribution (MG-123, MG-133, MG-135, MG-299)", ["MG-123", "MG-133", "MG-135", "MG-299"],
     ["MG-123", "MG-135", "MG-299", "MG-579"]),
]
ROUND4_OWNER_GATES = ["MG-607", "MG-608", "MG-609"]
ROUND5_OWNER_GATES = ["MG-642"]


def round4_area(ledger: dict) -> list:
    """MG-610: the Round 4 area (MG-582..MG-610 plus recorded owner amendments such as MG-611), only when the ledger
    declares Round 4; older ledgers and fixtures keep the nine Round 3 areas unchanged."""
    r4 = ledger.get("round4")
    if not (isinstance(r4, dict) and isinstance(r4.get("baseline_count"), int)
            and isinstance(r4.get("new_count"), int)):
        return []
    first, last = r4["baseline_count"] + 1, r4["baseline_count"] + r4["new_count"]
    present = {str(f.get("id")) for f in ledger.get("features") or [] if isinstance(f, dict)}
    members = ids(first, last) + [a for a in ROUND4_AMENDMENTS if a in present]
    return [("round4", f"Round 4 AI-first studio ({members[0]}..{members[-1]})", members,
             [g for g in ROUND4_OWNER_GATES if g in members])]


def round5_area(ledger: dict) -> list:
    """MG-612: the Round 5 area (MG-612..MG-643), only when the ledger declares Round 5."""
    r5 = ledger.get("round5")
    if not (isinstance(r5, dict) and isinstance(r5.get("baseline_count"), int)
            and isinstance(r5.get("new_count"), int)):
        return []
    members = ids(r5["baseline_count"] + 1, r5["baseline_count"] + r5["new_count"])
    return [("round5", f"Round 5 full songs and albums ({members[0]}..{members[-1]})", members,
             [g for g in ROUND5_OWNER_GATES if g in members])]


OD_RE = re.compile(r"^- \*\*(OD-\d+)\*\*\s*(.+)$")
QT_RE = re.compile(r"version:\s*'(\d+\.\d+\.\d+)'")
RUN_RE = re.compile(r"^\d{8}T\d{6}Z$")


class Fatal(Exception):
    pass


def git(root: Path, *args: str) -> tuple[int, str]:
    r = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return r.returncode, r.stdout.strip()


def load_json(root: Path, rel: str):
    p = root / rel
    if not p.is_file():
        raise Fatal(f"missing input file {rel}")
    try:
        return json.loads(p.read_text(encoding="utf-8-sig"))
    except ValueError as e:
        raise Fatal(f"unreadable input file {rel}: {e}")


def section(text: str, heading: str) -> list[str]:
    out, inside = [], False
    for ln in text.splitlines():
        if ln.strip() == heading:
            inside = True
            continue
        if inside and ln.startswith("## "):
            break
        if inside:
            out.append(ln)
    return out


def short(s, n: int = 240) -> str:
    s = " ".join(str(s or "").split())
    return s if len(s) <= n else s[: n - 3] + "..."


class Gate:
    def __init__(self, root: Path):
        self.root = root
        self.errors: list[dict] = []
        self._hash: dict[str, str | None] = {}

    def err(self, rule: str, ident: str, msg: str) -> None:
        e = {"rule": rule, "id": ident, "message": msg}
        if e not in self.errors:
            self.errors.append(e)

    def digest(self, rel: str) -> str | None:
        if rel not in self._hash:
            p = self.root / rel
            self._hash[rel] = hashlib.sha256(p.read_bytes()).hexdigest() if rel and p.is_file() else None
        return self._hash[rel]

    # RR2 -----------------------------------------------------------------------------------------------------------
    def pass_ok(self, f: dict) -> bool:
        fid, checks, ok = f["id"], f.get("checks") or [], True
        if not checks:
            self.err("RR2", fid, "pass with no checks (fake pass)")
            return False
        if not any(c.get("kind") == "native-windows" for c in checks):
            self.err("RR2", fid, "pass without a native-windows check")
            ok = False
        for c in checks:
            if c.get("exit_code") != 0:
                self.err("RR2", fid, f"check '{c.get('name')}' exit code {c.get('exit_code')}")
                ok = False
            log = str(c.get("log") or "")
            h = self.digest(log) if log else None
            if h is None:
                self.err("RR2", fid, f"check '{c.get('name')}' log missing: {log}")
                ok = False
            elif h != c.get("log_sha256"):
                self.err("RR2", fid, f"check '{c.get('name')}' log digest mismatch: {log}")
                ok = False
        if not f.get("source_revision"):
            self.err("RR2", fid, "pass without a source revision")
            ok = False
        return ok

    # RR3 -----------------------------------------------------------------------------------------------------------
    def real_ok(self, f: dict) -> None:
        fid, rv = f["id"], f.get("real_validation") or {}
        if rv.get("state") != "pass":
            return
        evs = [e for e in rv.get("evidence") or [] if isinstance(e, dict)]
        if not any(str(e.get("kind")) in REAL_KINDS for e in evs):
            self.err("RR3", fid, "real-validation pass without real evidence")
        for e in evs:
            kind, path = str(e.get("kind") or ""), str(e.get("path") or "")
            h = self.digest(path) if path else None
            if h is None:
                self.err("RR3", fid, f"real-validation evidence missing: {path}")
                continue
            if e.get("sha256") and h != e.get("sha256"):
                self.err("RR3", fid, f"real-validation evidence digest mismatch: {path}")
            reason = None
            if MOCK_WORD.search(kind) or kind not in REAL_KINDS:
                reason = f"kind '{kind}' is not a real evidence kind"
            elif any(MOCK_WORD.search(part) for part in Path(path).parts):
                reason = f"mock path {path}"
            elif path.lower().endswith(".json") and (self.root / path).stat().st_size < 16 << 20:
                try:
                    m = mock_marker(json.loads((self.root / path).read_text(encoding="utf-8-sig")))
                    reason = f"mock marker: {m}" if m else None
                except ValueError:
                    reason = None
            if reason:
                self.err("RR3", fid, f"mock evidence labelled real ({reason})")

    # inputs --------------------------------------------------------------------------------------------------------
    def ci_verdict(self) -> dict | None:
        base = self.root / EVIDENCE
        best = None
        for p in sorted(base.rglob("verify-*.json")) if base.is_dir() else []:
            try:
                d = json.loads(p.read_text(encoding="utf-8-sig"))
            except (ValueError, OSError):
                continue
            if not isinstance(d, dict) or d.get("schema") != "midigenesis.gate-evidence":
                continue
            run = str(d.get("run_id") or "")
            if not RUN_RE.match(run):
                continue
            key = (run, p.as_posix())
            if best is None or key > best[0]:
                best = (key, d, p.relative_to(self.root).as_posix())
        if best is None:
            return None
        d = best[1]
        return {"path": best[2], "feature": d.get("feature"), "run_id": d.get("run_id"),
                "source_revision": d.get("source_revision"), "verdict": d.get("verdict"),
                "ci_conclusion": (d.get("ci") or {}).get("conclusion"),
                "findings": [short(x, 160) for x in (d.get("findings") or [])][:5]}

    def workflow_qt(self) -> list[str]:
        base = self.root / WORKFLOWS
        vers = set()
        for p in sorted(base.glob("*.yml")) if base.is_dir() else []:
            vers.update(QT_RE.findall(p.read_text(encoding="utf-8", errors="replace")))
        return sorted(vers)

    def owner_decisions(self) -> dict:
        p = self.root / PACKAGING
        if not p.is_file():
            raise Fatal(f"missing input file {PACKAGING}")
        text = p.read_text(encoding="utf-8")
        res = {}
        for key, head in (("open", "## Open owner decisions"), ("decided", "## Decided owner decisions")):
            items: list[list[str]] = []
            for ln in section(text, head):
                m = OD_RE.match(ln)
                if m:
                    items.append([m.group(1), m.group(2)])
                elif items and ln.startswith("  ") and ln.strip():
                    items[-1][1] += " " + ln.strip()  # continuation line of the same bullet
                elif not ln.strip() or ln.startswith("- "):
                    if items and ln.startswith("- "):
                        items.append(["", ""])  # a bullet that is not an owner decision ends the previous one
            res[key] = [{"id": i, "text": short(t, 200)} for i, t in items if i]
        return res

    # --------------------------------------------------------------------------------------------------------------
    def run(self) -> dict:
        ledger = load_json(self.root, LEDGER)
        try:
            feats = {str(f["id"]): f for f in ledger["features"]}
        except (KeyError, TypeError) as e:
            raise Fatal(f"unreadable ledger {LEDGER}: {e}")
        manifest = load_json(self.root, PERF_MANIFEST)
        if not isinstance(manifest, dict):
            raise Fatal(f"unreadable input file {PERF_MANIFEST}: not an object")
        ods = self.owner_decisions()
        ci = self.ci_verdict()
        qt = self.workflow_qt()

        for f in feats.values():
            self.real_ok(f)
        areas = []
        for key, title, members, owner_ids in AREAS + round4_area(ledger) + round5_area(ledger):
            area_errors_before = len(self.errors)
            passed, pending, failed, holds = [], [], [], []
            for fid in members:
                f = feats.get(fid)
                if f is None:
                    self.err("RR1", fid, f"area '{key}' names {fid}, which is not in the ledger")
                    failed.append(fid)
                    continue
                st = f.get("state")
                if st == "pass":
                    (passed if self.pass_ok(f) else failed).append(fid)
                elif st in ("blocked", "failed") and fid in OWNER_HOLDS and st == "blocked":
                    holds.append(fid)
                elif st in ("blocked", "failed"):
                    failed.append(fid)
                else:
                    pending.append(fid)
            findings, context = [], []
            if key == "performance":
                for b in manifest.get("blockers") or []:
                    findings.append({"source": PERF_MANIFEST, "text": short(b), "blocking": True})
                if manifest.get("reference_host") is not None:
                    context.append(f"reference host: {short(manifest.get('reference_host'), 120)}")
            if key == "ci":
                if ci is None:
                    findings.append({"source": EVIDENCE, "text": "no recorded CI verdict (MG-570 verify report)",
                                     "blocking": False})
                else:
                    context.append(f"newest gate evidence report: {ci['path']} ({ci['feature']}, run {ci['run_id']}, "
                                   f"verdict {ci['verdict']}, hosted CI {ci['ci_conclusion']})")
                    if ci["verdict"] != "verified":
                        findings.append({"source": ci["path"], "blocking": True,
                                         "text": f"newest CI verdict {ci['verdict']}: " + "; ".join(ci["findings"])})
                if qt:
                    context.append(f"hosted CI workflow installs Qt {', '.join(qt)}")
            if key == "licensing":
                for od in ods["open"]:
                    findings.append({"source": PACKAGING, "text": f"{od['id']} open: {od['text']}", "blocking": False})
            owner = []
            for oid in owner_ids:
                f = feats.get(oid)
                if f is None:
                    self.err("RR1", oid, f"area '{key}' names owner sub-gate {oid}, which is not in the ledger")
                    continue
                rv = f.get("real_validation") or {}
                if rv.get("state") in ("pending", "blocked", None):
                    owner.append({"id": oid, "scope": rv.get("scope") or REAL_GATES.get(oid, ""),
                                  "state": rv.get("state") or "pending", "note": short(rv.get("note"), 300)})
            erred = len(self.errors) > area_errors_before
            blocking = any(x["blocking"] for x in findings)
            if failed or blocking or erred:
                status = "no-go"
            elif pending or (key == "ci" and ci is None):
                status = "pending"
            elif holds or (key == "licensing" and ods["open"]):
                status = "hold"
            else:
                status = "go"
            areas.append({"key": key, "title": title, "status": status, "features": len(members),
                          "passed": len(passed), "pending": pending, "failed": failed, "holds": holds,
                          "findings": findings, "owner_pending": owner, "context": context})

        rc, tags = git(self.root, "for-each-ref", "--format=%(refname:short)", "refs/tags")
        tag_list = tags.split() if rc == 0 and tags else []
        for t in tag_list:
            self.err("RR4", t, f"tag '{t}' exists; tags and releases need the owner's separate authorization")
        if (feats.get("MG-135") or {}).get("state") == "pass":
            self.err("RR4", "MG-135", "release candidate recorded as pass: a release needs the owner's authorization")
        sts = [a["status"] for a in areas]
        verdict = "no-go" if "no-go" in sts else ("pending" if "pending" in sts else "go")
        if self.errors:
            verdict = "no-go"
        all_owner = []
        for fid, f in feats.items():
            rv = f.get("real_validation") or {}
            if fid in REAL_GATES and rv.get("state") in ("pending", "blocked"):
                all_owner.append({"id": fid, "scope": rv.get("scope") or REAL_GATES[fid], "state": rv["state"],
                                  "note": short(rv.get("note"), 300)})
        return {
            "schema": SCHEMA, "version": 1, "ledger_updated_utc": ledger.get("updated_utc"),
            "verdict": verdict, "areas": areas,
            "release": {"decision": "HOLD", "reason": RELEASE_REASON, "tags": tag_list},
            "owner_decisions": ods,
            "owner_pending": sum(len(a["owner_pending"]) for a in areas),
            "owner_pending_all": all_owner,
            "errors": self.errors, "quality_claim": QUALITY,
        }


def summary(root: Path) -> dict:
    """Compact result for other tools (MG-580 final reconciliation); raises Fatal on a missing input."""
    r = Gate(root).run()
    return {"verdict": r["verdict"], "decision": r["release"]["decision"],
            "areas": {a["key"]: a["status"] for a in r["areas"]}, "owner_pending": r["owner_pending"],
            "errors": [f"[{e['rule']}] {e['id']}" for e in r["errors"]]}


def cell(s) -> str:
    return str(s if s is not None else "").replace("|", "/").replace("\n", " ")


def render_md(r: dict) -> str:
    L = ["# Release readiness (MG-571)", "",
         "Generated by `python -I scripts/release_readiness.py write`; verify with `check`. Do not edit by hand. "
         "Rules: [release-readiness-gate.md](release-readiness-gate.md).", "",
         f"**Engineering verdict: {r['verdict']}. Release: {r['release']['decision']}.**", "",
         "## Release decision", "", r["release"]["reason"], "",
         f"Tags present: {', '.join(r['release']['tags']) or 'none'}.", "",
         "## Quality statement", "", r["quality_claim"], "",
         "## Areas", "", "| Area | Status | Passed | Pending | Failed | Holds | Owner-pending |",
         "|---|---|---:|---|---|---|---:|"]
    for a in r["areas"]:
        L.append(f"| {cell(a['title'])} | {a['status']} | {a['passed']}/{a['features']} | "
                 f"{', '.join(a['pending']) or '-'} | {', '.join(a['failed']) or '-'} | {', '.join(a['holds']) or '-'} | "
                 f"{len(a['owner_pending'])} |")
    L += ["", "## Findings and context", ""]
    for a in r["areas"]:
        for x in a["findings"]:
            L.append(f"- {a['key']} ({'blocking' if x['blocking'] else 'not blocking'}): {cell(x['text'])}")
        for c in a["context"]:
            L.append(f"- {a['key']} (context): {cell(c)}")
    L += ["", "## Owner-pending real validation (never counted as passed)", "",
          "| Feature | Scope | State | Note |", "|---|---|---|---|"]
    L += [f"| {x['id']} | {cell(x['scope'])} | {x['state']} | {cell(x['note']) or '-'} |"
          for x in r["owner_pending_all"]] or ["| none | | | |"]
    L += ["", "## Owner decisions (packaging review)", ""]
    L += [f"- Open: {x['id']} - {cell(x['text'])}" for x in r["owner_decisions"]["open"]] or ["- Open: none"]
    L += [f"- Decided: {x['id']} - {cell(x['text'])}" for x in r["owner_decisions"]["decided"]]
    L += ["", "## Integrity errors", ""]
    L += [f"- [{x['rule']}] {x['id']}: {cell(x['message'])}" for x in r["errors"]] or ["None."]
    return "\n".join(L) + "\n"


def render_json(r: dict) -> str:
    return json.dumps(r, indent=2, ensure_ascii=False) + "\n"


def print_report(r: dict) -> None:
    for a in r["areas"]:
        extra = []
        if a["pending"]:
            extra.append("pending " + ", ".join(a["pending"]))
        if a["failed"]:
            extra.append("failed " + ", ".join(a["failed"]))
        if a["holds"]:
            extra.append("holds " + ", ".join(a["holds"]))
        print(f"area {a['key']}: {a['status']} ({a['passed']}/{a['features']} passed"
              + (("; " + "; ".join(extra)) if extra else "") + f"; owner-pending {len(a['owner_pending'])})")
        for x in a["findings"]:
            print(f"  finding [{'blocking' if x['blocking'] else 'not blocking'}]: {x['text']}")
        for c in a["context"]:
            print(f"  context: {c}")
    for a in r["areas"]:
        for x in a["owner_pending"]:
            print(f"owner-pending {x['id']} ({a['key']}) {x['scope']}: {x['state']} - {x['note'] or 'no note'}")
    for od in r["owner_decisions"]["open"]:
        print(f"owner decision open: {od['id']} {od['text']}")
    for x in r["errors"]:
        print(f"ERROR [{x['rule']}] {x['id']}: {x['message']}")
    print(r["quality_claim"])
    print(f"release readiness integrity: {'OK' if not r['errors'] else str(len(r['errors'])) + ' error(s)'}")
    print(f"release readiness: {r['verdict']}; release: {r['release']['decision']} (OD-4)")


def cmd_verify(root: Path, _a) -> int:
    r = Gate(root).run()
    print_report(r)
    return 1 if r["errors"] else 0


def cmd_write(root: Path, _a) -> int:
    r = Gate(root).run()
    (root / OUT_JSON).parent.mkdir(parents=True, exist_ok=True)
    (root / OUT_JSON).write_text(render_json(r), encoding="utf-8", newline="\n")
    (root / OUT_MD).write_text(render_md(r), encoding="utf-8", newline="\n")
    print(f"wrote {OUT_JSON} and {OUT_MD} (verdict {r['verdict']}, release HOLD, {len(r['errors'])} error(s))")
    return 0


def cmd_check(root: Path, _a) -> int:
    jp, mp = root / OUT_JSON, root / OUT_MD
    if not jp.is_file() or not mp.is_file():
        print(f"STALE {OUT_JSON} or {OUT_MD} missing; run `release_readiness.py write`")
        return 1
    r = Gate(root).run()
    norm = lambda s: s.replace("\r\n", "\n")  # noqa: E731
    stale = [p for p, want in ((OUT_JSON, render_json(r)), (OUT_MD, render_md(r)))
             if norm((root / p).read_text(encoding="utf-8")) != want]
    if stale:
        print(f"STALE {', '.join(stale)} differ(s) from the repository state; run `release_readiness.py write`")
        return 1
    print(f"release readiness report: OK (verdict {r['verdict']}, release HOLD)")
    return 0


def main(argv: list[str]) -> int:
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except (AttributeError, ValueError):
        pass
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = p.add_subparsers(dest="cmd", required=True)
    for name, fn in (("verify", cmd_verify), ("write", cmd_write), ("check", cmd_check)):
        s = sub.add_parser(name)
        s.add_argument("--root", default=str(HERE.parent))
        s.set_defaults(fn=fn)
    a = p.parse_args(argv)
    try:
        return a.fn(Path(a.root).resolve(), a)
    except Fatal as e:
        print(f"release readiness: error: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
