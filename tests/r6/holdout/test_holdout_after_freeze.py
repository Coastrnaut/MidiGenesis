"""governance.r6_holdout_after_freeze (MG-776, R6-235, User Story 2): the holdout is unsealed only after the evidence
build (MG-769) is recorded, the unseal commit descends from its source commit, and only experiment features (and the
Round 6 integration feature) depend on MG-776. Synthetic stand-in only; the real sealed set is never opened."""
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import standin as S  # noqa: E402

LEDGER = ".autonomy/ledger.json"
INTEGRATION_R6 = "R6-060"


def note(feature, prefix):
    for n in feature.get("notes") or []:
        if isinstance(n, str) and n.startswith(prefix):
            return n[len(prefix):].strip()
    return None


def bad_dependants(features) -> list:
    """Features that list MG-776 as a predecessor but are neither experiments nor the integration feature."""
    out = []
    for f in features:
        if "MG-776" not in (f.get("predecessors") or []):
            continue
        kind, r6 = note(f, "R6 proposal kind:"), note(f, "R6 id:")
        if kind != "experiment" and r6 != INTEGRATION_R6:
            out.append(f"{f.get('id')} ({r6}, kind {kind})")
    return out


def main(argv=None) -> int:
    a = S.args(argv)
    exe = Path(a.midigenesis)
    c = S.Checks("r6_holdout_after_freeze")

    # AC1: no evidence-build record -> refused (exit 7), nothing touched.
    with S.StandIn(a.scratch, evidence_build=False) as s:
        r = s.unseal(exe)
        c.expect(r.returncode == 7, f"AC1 refused without an evidence-build record: {r.returncode} {r.stdout} {r.stderr}")
        c.expect(s.holdout_files() == ["sealed.sha256"], "AC1 nothing copied")
        r = s.run("verify")
        c.expect(r.returncode == 0 and r.doc and r.doc.get("outcome") == "sealed", f"AC4 stand-in still sealed: {r.stdout}")

    # Edge: a partially copied target (an interrupted unseal) is refused.
    with S.StandIn(a.scratch) as s:
        s.write(S.HOLDOUT + "/briefs/brief-01.md", s.files["briefs/brief-01.md"])
        r = s.unseal(exe)
        c.expect(r.returncode == 7, f"target already holding files refused: {r.returncode} {r.stdout}")
        r = s.run("verify")
        c.expect(r.doc and r.doc.get("outcome") == "holdout_files_unexpected", f"unexpected file reported: {r.stdout}")

    # AC2: committed record after the freeze verifies; a record naming another commit is reported.
    with S.StandIn(a.scratch) as s:
        r = s.unseal(exe)
        c.expect(r.doc and r.doc.get("outcome") == "unsealed", f"unseal after the freeze: {r.stdout} {r.stderr}")
        s.commit("unseal")
        r = s.run("verify")
        c.expect(r.doc and r.doc.get("outcome") == "verified", f"AC2 verified: {r.stdout} {r.stderr}")
        p = s.repo / S.UNSEAL
        rec = json.loads(p.read_text(encoding="utf-8"))
        rec["evidence_source_commit"] = "0" * 40
        p.write_text(json.dumps(rec, indent=1, sort_keys=True) + "\n", encoding="utf-8")
        s.commit("planted record naming another commit")
        r = s.run("verify")
        c.expect(r.doc and r.doc.get("outcome") == "unseal_not_after_freeze", f"AC2 other commit reported: {r.stdout}")

    # AC2: an unseal commit that does not descend from the evidence source commit is reported.
    with S.StandIn(a.scratch, evidence_build=False) as s:
        tree = S.git(s.repo, "rev-parse", "HEAD^{tree}")
        orphan = S.git(s.repo, "commit-tree", tree, "-m", "unrelated history")
        s.freeze(source_commit=orphan)
        r = s.unseal(exe)
        c.expect(r.doc and r.doc.get("outcome") == "unsealed", f"unseal with an unrelated source commit: {r.stdout}")
        s.commit("unseal on unrelated history")
        r = s.run("verify")
        c.expect(r.doc and r.doc.get("outcome") == "unseal_not_after_freeze", f"AC2 not descending reported: {r.stdout}")

    # AC3: only experiment features and the integration feature depend on MG-776 (planted cases, then the ledger).
    planted = [{"id": "MG-9001", "predecessors": ["MG-776"], "notes": ["R6 id: R6-900", "R6 proposal kind: experiment"]},
               {"id": "MG-9002", "predecessors": ["MG-776"], "notes": ["R6 id: R6-060", "R6 proposal kind: build"]}]
    c.expect(bad_dependants(planted) == [], "AC3 experiment and integration dependants accepted")
    planted.append({"id": "MG-9003", "predecessors": ["MG-776"], "notes": ["R6 id: R6-901", "R6 proposal kind: build"]})
    c.expect(bad_dependants(planted) == ["MG-9003 (R6-901, kind build)"], "AC3 planted product dependant reported")
    ledger = json.loads((S.REPO / LEDGER).read_text(encoding="utf-8"))
    bad = bad_dependants(ledger.get("features") or [])
    c.expect(bad == [], f"AC3 ledger: non-experiment features depend on MG-776: {bad}")
    users = sorted(f["id"] for f in ledger.get("features") or [] if "MG-776" in (f.get("predecessors") or []))
    print("MG-776 dependants:", ", ".join(users))

    # AC4: the repository before the unseal holds only sealed.sha256 in the holdout folder (or a verified unseal).
    r = subprocess.run([sys.executable, "-I", str(S.CORPUS), "holdout", "verify"], capture_output=True, text=True,
                       timeout=300, cwd=str(S.REPO))
    d = json.loads(r.stdout) if r.stdout.strip() else {}
    if (S.REPO / S.UNSEAL).is_file():
        c.expect(d.get("outcome") == "verified", f"AC2 repository unseal verified: {r.stdout} {r.stderr}")
    else:
        files = sorted(p.name for p in (S.REPO / S.HOLDOUT).rglob("*") if p.is_file())
        c.expect(d.get("outcome") == "sealed" and files == ["sealed.sha256"], f"AC4 repository still sealed: {r.stdout}")
    print("repository holdout:", d.get("outcome"))
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
