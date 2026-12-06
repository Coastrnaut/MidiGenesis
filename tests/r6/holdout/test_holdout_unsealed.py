"""governance.r6_holdout_unsealed (MG-776, R6-235, User Story 1): `corpus.py holdout unseal|verify` on a synthetic
stand-in set. Never opens the real sealed set: the stand-in lives in a scratch folder under the build tree."""
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import standin as S  # noqa: E402


def main(argv=None) -> int:
    a = S.args(argv)
    exe = Path(a.midigenesis)
    c = S.Checks("r6_holdout_unsealed")

    # AC1 + AC5: a clean unseal copies and records the 72 files; verify after commit; a one-byte change is reported.
    with S.StandIn(a.scratch) as s:
        r = s.unseal(exe)
        d = r.doc or {}
        c.expect(r.returncode == 0 and d.get("outcome") == "unsealed", f"AC1 unsealed exit 0: {r.returncode} {r.stdout} {r.stderr}")
        c.expect(d.get("files") == 72 and d.get("set_sha256") == S.render_hash_file(s.files).split()[-1],
                 "AC1 summary names 72 files and the set hash")
        want = sorted(list(s.files) + ["sealed.sha256", "unseal.json"])
        c.expect(s.holdout_files() == want, "AC1 the holdout folder holds the 72 files, the hash file and the record")
        same = all((s.repo / S.HOLDOUT / rel).read_bytes() == data for rel, data in s.files.items())
        c.expect(same, "AC1 every copied file is byte-identical to the sealed one")
        rec_text = (s.repo / S.UNSEAL).read_text(encoding="utf-8")
        rec = json.loads(rec_text)
        c.expect(rec.get("schema") == "midigenesis.r6.holdout_unseal.v1" and rec.get("files") == 72, "AC1 record schema/count")
        c.expect(rec.get("evidence_source_commit") == s.source_commit, "AC1 record names the evidence source commit")
        c.expect(len(rec.get("evidence_build_sha256", "")) == 64 and rec.get("songs_checked") == 12
                 and rec.get("excluded") == [] and rec.get("users") == ["E43", "E63"], "AC1 record fields")
        c.expect(str(s.tmp) not in rec_text and str(s.tmp).replace("\\", "/") not in rec_text
                 and "Synthetic stand-in brief" not in rec_text, "FR-005 record holds no path or file content")
        r = s.run("verify")
        c.expect(r.doc and r.doc.get("outcome") == "unseal_not_committed", f"verify before commit: {r.stdout}")
        s.commit("unseal the stand-in holdout")
        r = s.run("verify")
        c.expect(r.returncode == 0 and r.doc and r.doc.get("outcome") == "verified", f"AC5 verified: {r.stdout} {r.stderr}")
        p = s.repo / S.HOLDOUT / "sidecars/brief-11.targets.json"
        p.write_bytes(p.read_bytes()[:-1] + b" ")
        r = s.run("verify")
        c.expect(r.doc and r.doc.get("outcome") == "holdout_hash_mismatch"
                 and "sidecars/brief-11.targets.json" in json.dumps(r.doc.get("problems")), f"AC5 one-byte change: {r.stdout}")

    # AC2: one changed byte in the sealed folder: nothing copied, nothing repaired.
    with S.StandIn(a.scratch) as s:
        p = s.sealed / "songs/song-03.mgl"
        changed = p.read_bytes().replace(b"TEMPO", b"TEMPO ")
        p.write_bytes(changed)
        r = s.unseal(exe)
        d = r.doc or {}
        c.expect(r.returncode == 0 and d.get("outcome") == "holdout_hash_mismatch"
                 and "songs/song-03.mgl" in json.dumps(d.get("problems")), f"AC2 mismatch named: {r.stdout} {r.stderr}")
        c.expect(s.holdout_files() == ["sealed.sha256"], "AC2 nothing copied")
        c.expect(p.read_bytes() == changed, "AC2 the mismatched file is not repaired")
        c.expect(d.get("not_estimable") == "holdout_hash_mismatch", "FR-003 entries record not_estimable: holdout_hash_mismatch")

    # AC3: a listed file missing: nothing copied.
    with S.StandIn(a.scratch) as s:
        (s.sealed / "briefs/brief-07.md").unlink()
        r = s.unseal(exe)
        d = r.doc or {}
        c.expect(r.returncode == 0 and d.get("outcome") == "holdout_files_missing"
                 and "briefs/brief-07.md" in json.dumps(d.get("problems")), f"AC3 missing named: {r.stdout}")
        c.expect(s.holdout_files() == ["sealed.sha256"], "AC3 nothing copied")

    # AC4: an MGL song failing `midigenesis mgl validate` is copied unchanged and listed as excluded.
    with S.StandIn(a.scratch, invalid_song=5) as s:
        r = s.unseal(exe)
        d = r.doc or {}
        exc = d.get("excluded") or []
        c.expect(r.returncode == 0 and d.get("outcome") == "unsealed", f"AC4 unsealed: {r.stdout} {r.stderr}")
        c.expect(len(exc) == 1 and exc[0].get("file") == "songs/song-05.mgl"
                 and str(exc[0].get("code", "")).startswith("mgl.parse."), f"AC4 excluded with its diagnostic: {exc}")
        c.expect((s.repo / S.HOLDOUT / "songs/song-05.mgl").read_bytes() == s.files["songs/song-05.mgl"],
                 "AC4 the invalid song is copied unchanged (never repaired)")

    # FR-007 exit classes: usage, io, validation.
    with S.StandIn(a.scratch) as s:
        r = s.run("unseal", "--midigenesis", str(exe))
        c.expect(r.returncode == 2, f"exit 2 without --from: {r.returncode}")
        r = s.unseal(exe, source=s.tmp / "no-such-folder")
        c.expect(r.returncode == 3, f"exit 3 for an unreadable source folder: {r.returncode} {r.stderr}")
        s.write(S.HASH_FILE, b"not a hash file\n")
        r = s.unseal(exe)
        c.expect(r.returncode == 5, f"exit 5 for a malformed sealed.sha256: {r.returncode} {r.stderr}")
        c.expect(s.holdout_files() == ["sealed.sha256"], "malformed hash file: nothing copied")

    # Repository mode: the real repository is still sealed (before MG-769) or verified (after the unseal).
    r = subprocess.run([sys.executable, "-I", str(S.CORPUS), "holdout", "verify"], capture_output=True, text=True,
                       timeout=300, cwd=str(S.REPO))
    d = json.loads(r.stdout) if r.stdout.strip() else {}
    c.expect(r.returncode == 0 and d.get("outcome") in ("sealed", "verified"),
             f"repository holdout state sealed or verified: {r.returncode} {r.stdout} {r.stderr}")
    print("repository holdout:", d.get("outcome"))
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
