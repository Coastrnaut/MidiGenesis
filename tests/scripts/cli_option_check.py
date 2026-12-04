"""Research bug audit RP-178 F6-01 / F6-02 (+F2-03): option tables of the midigenesis and midigenesis_ws command lines.

Usage: cli_option_check.py legacy|ws needs-value|unknown EXE WORK_DIR

needs-value: a value option given without a value (at the end, or followed by another option) exits 2, names the
  option ("--X needs a value") and writes nothing (no file named "true", no new workspace, no export).
unknown: an unknown or misspelled option exits 2 with "unknown option --X", a "did you mean" hint for a near match,
  and writes nothing; existing workspaces stay byte-identical. Documented forms (`analyze --all FILE`, flags in any
  position) still work.
Prints "cli_option_check: OK" on success; exits 1 with "FAIL ..." lines otherwise. Standard library only; offline.
"""
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

FAILS = []


def check(cond, what):
    if not cond:
        FAILS.append(what)
        print("FAIL " + what)


def run(exe, args, cwd):
    p = subprocess.run([exe] + args, capture_output=True, timeout=300, cwd=cwd)
    return p.returncode, p.stdout.decode("utf-8", "replace"), p.stderr.decode("utf-8", "replace")


def tree(work):
    """Every file under work with its hash (the write-nothing check)."""
    out = {}
    for f in sorted(Path(work).rglob("*")):
        if f.is_file():
            out[str(f.relative_to(work))] = hashlib.sha256(f.read_bytes()).hexdigest()
    return out


def refused(exe, work, args, needle, hint=None):
    before = tree(work)
    rc, out, err = run(exe, args, work)
    text = " ".join(args)
    check(rc == 2, f"'{text}' exits 2 (got {rc}; stdout {out[:200]!r}; stderr {err[:200]!r})")
    said = err + out  # with --json, midigenesis_ws puts the refusal in the JSON envelope on stdout
    check(needle in said, f"'{text}' names the option: {needle!r} not in output {said[:300]!r}")
    if hint:
        check(f"did you mean {hint}?" in said, f"'{text}' suggests {hint}: output {said[:300]!r}")
    after = tree(work)
    check(before == after, f"'{text}' wrote nothing (changed: {sorted(set(after.items()) ^ set(before.items()))[:5]})")
    check(not (Path(work) / "true").exists(), f"'{text}' left no file named 'true'")


def ok(exe, work, args, what):
    rc, out, err = run(exe, args, work)
    check(rc == 0, f"{what}: '{' '.join(args)}' exits 0 (got {rc}; stderr {err[:300]!r})")
    return out


def legacy(exe, work, case):
    song = str(work / "song.mid")
    proj = str(work / "song.mgproj")
    ok(exe, work, ["generate", "--preset", "progressive_trance", "--seed", "3", "--out", song, "--project", proj], "fixture song")
    if case == "needs-value":
        for args, opt in [
            (["generate", "--preset", "progressive_trance", "--out"], "--out"),
            (["generate", "--out", str(work / "x.mid"), "--title"], "--title"),
            (["generate", "--title", "--out", str(work / "x.mid")], "--title"),
            (["generate", "--seed", "--out", str(work / "x.mid")], "--seed"),
            (["analyze", proj, "--weights"], "--weights"),
            (["render", proj, "--out"], "--out"),
            (["export", proj, "--dir", str(work / "b"), "--name"], "--name"),
            (["export", proj, "--dir"], "--dir"),
            (["av", proj, "--dir", str(work / "av"), "--fps"], "--fps"),
            (["midi-export", proj, "--dir"], "--dir"),
            (["batch", "cfg.json", "--dir"], "--dir"),
            (["campaign", "--resume"], "--resume"),
            (["campaign", "c.json", "--dir", str(work / "c"), "--max-jobs"], "--max-jobs"),
            (["aliases", "--resolve"], "--resolve"),
            (["strategies", "--search"], "--search"),
            (["preview", "melody.motif_sequence", "--seed"], "--seed"),
            (["pipeline", "p.json", "--project"], "--project"),
        ]:
            refused(exe, work, args, f"option {opt} needs a value")
    else:
        refused(exe, work, ["generate", "--preset", "progressive_trance", "--out", str(work / "x.mid"), "--tempoo", "200"],
                "unknown option --tempoo for generate", "--tempo")
        refused(exe, work, ["generate", "--preset", "progressive_trance", "--out", str(work / "x.mid"), "--sed", "7"],
                "unknown option --sed", "--seed")
        refused(exe, work, ["generate", "--preset", "progressive_trance", "--out", str(work / "x.mid"), "--strict", "true"],
                "generate takes no file argument")
        for args, name, hint in [
            (["catalog", "--bogus"], "--bogus", None),
            (["presets", "--bogus"], "--bogus", None),
            (["validate", song, "--bogus"], "--bogus", None),
            (["analyze", proj, "--weight", "pop"], "--weight", "--weights"),
            (["render", proj, "--outt", str(work / "r.wav")], "--outt", "--out"),
            (["export", proj, "--dir", str(work / "b"), "--no-audo"], "--no-audo", "--no-audio"),
            (["av", proj, "--dir", str(work / "av"), "--fsp", "30"], "--fsp", "--fps"),
            (["midi-export", proj, "--dir", str(work / "m"), "--exclude-mute"], "--exclude-mute", "--exclude-muted"),
            (["batch", "cfg.json", "--dir", str(work / "b"), "--bogus"], "--bogus", None),
            (["campaign", "c.json", "--dir", str(work / "c"), "--max-job", "2"], "--max-job", "--max-jobs"),
            (["reproduce", "g.json", "--bogus"], "--bogus", None),
            (["aliases", "--reslove", "pop"], "--reslove", "--resolve"),
            (["strategies", "--serch", "arp"], "--serch", "--search"),
            (["preview", "melody.motif_sequence", "--bar", "4"], "--bar", "--bars"),
            (["pipeline", "p.json", "--jsn"], "--jsn", "--json"),
        ]:
            refused(exe, work, args, f"unknown option {name}", hint)
        # Documented forms keep working: a flag before the file, and the same flag after it.
        ok(exe, work, ["analyze", "--all", proj], "flag before the file")
        ok(exe, work, ["analyze", proj, "--all"], "flag after the file")
        ok(exe, work, ["aliases", "--resolve", "calm ambient piece"], "aliases --resolve")
        ok(exe, work, ["strategies", "--include-disabled", "--search", "arp"], "strategies flag and value")


def ws(exe, work, case):
    d = work / "w1"
    ok(exe, work, ["create", str(d), "--title", "Option table"], "fixture workspace")
    w = str(d)
    if case == "needs-value":
        refused(exe, work, ["create", str(work / "w2"), "--title"], "option --title needs a value")
        check(not (work / "w2").exists(), "create without a title value made no directory")
        refused(exe, work, ["create", str(work / "w3"), "--title", "--json"], "option --title needs a value")
        check(not (work / "w3").exists(), "create --title --json made no directory")
        for args, opt in [
            (["export", w, "--out"], "--out"),
            (["export", w, "--out", str(work / "e.mid"), "--branch"], "--branch"),
            (["history", w, "--limit"], "--limit"),
            (["health", w, "--min-free-mb"], "--min-free-mb"),
            (["import", "x.mid", "--into"], "--into"),
            (["command", w, "--request"], "--request"),
            (["compose", w, "--seed"], "--seed"),
            (["merge", w, "--from", "a", "--into"], "--into"),
            (["promote", w, "--candidate"], "--candidate"),
            (["library", "list", "--index"], "--index"),
            (["album", "set", w, "--file"], "--file"),
            (["album", "export", w, "--out"], "--out"),
        ]:
            refused(exe, work, args, f"option {opt} needs a value")
    else:
        for args, name, hint in [
            (["info", w, "--bogus"], "--bogus", None),
            (["info", w, "--json", "--bogus", "1"], "--bogus", None),
            (["export", w, "--out", str(work / "e.mid"), "--brach", "idea"], "--brach", "--branch"),
            (["history", w, "--brach", "idea"], "--brach", "--branch"),
            (["validate", w, "--bogus"], "--bogus", None),
            (["health", w, "--min-free", "99999999"], "--min-free", "--min-free-mb"),
            (["create", str(work / "w4"), "--title", "T", "--bogus"], "--bogus", None),
            (["import", "x.mid", "--into", str(work / "w5"), "--titel", "T"], "--titel", "--title"),
            (["command", w, "--request", "r.json", "--bogus"], "--bogus", None),
            (["compose", w, "--tempoo", "120"], "--tempoo", "--tempo"),
            (["merge", w, "--from", "a", "--into", "b", "--bogus"], "--bogus", None),
            (["promote", w, "--candidate", "c", "--hash", "h", "--into", "b", "--aply"], "--aply", "--apply"),
            (["library", "list", "--index", str(work / "lib.json"), "--recnt", "3"], "--recnt", "--recent"),
            (["album", "show", w, "--colour"], "--colour", None),
        ]:
            refused(exe, work, args, f"unknown option {name}", hint)
        check(not (work / "w4").exists() and not (work / "w5").exists(), "refused create/import made no workspace")
        ok(exe, work, ["info", "--json", w], "flag before the directory")
        ok(exe, work, ["history", w, "--branch", "main", "--limit", "5", "--json"], "history with its options")


def main():
    if len(sys.argv) != 5 or sys.argv[1] not in ("legacy", "ws") or sys.argv[2] not in ("needs-value", "unknown"):
        print(__doc__)
        return 2
    mode, case, exe, work = sys.argv[1], sys.argv[2], str(Path(sys.argv[3]).resolve()), Path(sys.argv[4]).resolve()
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    (legacy if mode == "legacy" else ws)(exe, work, case)
    if FAILS:
        print(f"cli_option_check: {len(FAILS)} failure(s)")
        return 1
    print("cli_option_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
