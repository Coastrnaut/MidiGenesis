"""governance.r6_evidence_build_after_products (MG-769, R6-230, User Stories 1 and 3): the freeze commit descends from
the gated revision of every ledger predecessor of MG-769 (the full list, never a sample) and of every later freeze
precondition (MG-890, MG-891, MG-894, MG-895); `build-freeze --check-only` refuses open predecessors, a missing later
id, an undecided parser branch and a commit off main, and the freeze code never names the sealed holdout folder or its
backup. Planted repositories and ledgers first, then the live check on this repository."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402

N = 97


def planted(scratch: Path, name: str, n=N, states=None, later=P.LATER, ledger_extra=P.LATER, tempo="merged",
            drop_rev=()):
    """A repository whose ledger and records are committed at HEAD; predecessors gated at the base commit.
    drop_rev: ids without a source_revision."""
    r = P.Repo(scratch, name)
    base = r.commit({"src/a.cpp": "int a;\n"}, "base (gated revision of every predecessor)")
    ids = P.preds(n)
    revs = {i: base for i in ids + list(ledger_extra)}
    for i in drop_rev:
        revs[i] = None
    r.write_json(P.LEDGER, P.ledger(ids, revs, states, ledger_extra))
    r.write_json(P.PRECONDITIONS, P.preconditions(later))
    r.write_json(P.PARSER_INPUTS, P.parser_inputs(base, tempo))
    fc = r.commit(msg="ledger and records")
    r.base, r.ids, r.fc = base, ids, fc
    return r


def with_record(r: P.Repo, ids=None) -> P.Repo:
    r.write_json(P.RECORD, P.record(r.fc, ids if ids is not None else r.ids + list(P.LATER), r.base))
    r.commit(msg="record")
    return r


def main(argv=None) -> int:
    a = P.args(argv)
    scratch = Path(a.scratch).resolve() / "after_products"
    c = P.Checks("after-products")

    # build-check after-products
    r = planted(scratch, "none")
    c.outcome(r.run("build-check", "after-products"), "pre_freeze", "no record -> pre_freeze")
    r = with_record(planted(scratch, "allok"))
    c.outcome(r.run("build-check", "after-products"), "ok", "all predecessors and preconditions ancestors -> ok")

    last = P.preds(N)[-1]
    r = planted(scratch, "last-open")
    side = r.side_commit()
    led = P.ledger(r.ids, dict({i: r.base for i in r.ids + list(P.LATER)}, **{last: side}), None, P.LATER)
    r.write_json(P.LEDGER, led)
    r.fc = r.commit(msg="ledger: the last predecessor gated on a branch never merged")
    with_record(r)
    c.outcome(r.run("build-check", "after-products"), "predecessor_open",
              f"the {N}th of {N} predecessors with a non-ancestor revision is named", [last])

    r = with_record(planted(scratch, "norev", drop_rev=[P.preds(N)[40]]))
    c.outcome(r.run("build-check", "after-products"), "predecessor_open", "a predecessor without source_revision",
              [P.preds(N)[40]])

    r = with_record(planted(scratch, "mg890-missing", ledger_extra=("MG-891", "MG-894", "MG-895")))
    c.outcome(r.run("build-check", "after-products"), "predecessor_open", "MG-890 missing from the ledger",
              ["MG-890"])
    r = with_record(planted(scratch, "mg890-pending", states={"MG-890": "pending"}))
    c.outcome(r.run("build-check", "after-products"), "predecessor_open", "MG-890 pending", ["MG-890"])

    r = planted(scratch, "differs")
    with_record(r, r.ids[1:] + list(P.LATER))
    c.outcome(r.run("build-check", "after-products"), "checked_list_differs", "record checked list differs",
              [r.ids[0]])

    r = with_record(planted(scratch, "na", states={P.preds(N)[3]: "not_applicable"}, drop_rev=[P.preds(N)[3]]))
    c.outcome(r.run("build-check", "after-products"), "ok", "not_applicable without a revision is accepted")

    # build-freeze --check-only (User Story 1 refusals)
    two = P.preds(N)[10], P.preds(N)[N - 1]
    r = planted(scratch, "fz-open", states={two[0]: "pending", two[1]: "fail"})
    c.outcome(r.run("build-freeze", "--check-only"), "refused_preconditions", "every open predecessor listed",
              list(two))
    r = planted(scratch, "fz-891", ledger_extra=("MG-890", "MG-894", "MG-895"))
    c.outcome(r.run("build-freeze", "--check-only"), "refused_preconditions", "MG-891 absent from the ledger",
              ["MG-891"])
    r = planted(scratch, "fz-noprecond")
    (r.root / P.PRECONDITIONS).unlink()
    r.commit(msg="no preconditions record")
    c.outcome(r.run("build-freeze", "--check-only"), "refused_preconditions", "preconditions record missing",
              ["evidence-build-preconditions.json"])
    r = planted(scratch, "fz-tempo", tempo="pending")
    c.outcome(r.run("build-freeze", "--check-only"), "refused_parser_inputs", "undecided tempo branch named",
              ["prompt_tempo_parser_fix"])
    r = planted(scratch, "fz-side")
    side = r.side_commit()
    c.outcome(r.run("build-freeze", "--check-only", "--commit", side), "refused_commit_not_on_main",
              "a commit off main is refused")
    r = planted(scratch, "fz-ok")
    doc = c.outcome(r.run("build-freeze", "--check-only"), "preconditions_ok", "all preconditions met")
    c.expect(len(doc.get("checked") or []) == N + len(P.LATER), "check-only lists every checked id",
             f"{len(doc.get('checked') or [])} ids")
    c.expect(not (r.root / "out").exists() and not (r.root / P.RECORD).exists(), "check-only builds and writes nothing")
    code, _, _, err = r.run("build-freeze", "--commit", "no-such-rev")
    c.expect(code == 2, "unknown --commit is a usage error (exit 2)", f"exit {code} {err.strip()}")

    # --rehearse (lead decision 2026-12-06): reports the preconditions, builds only under out/r6-evidence-rehearsal/,
    # never writes the record. The planted repository has no CMakePresets.json, so its configure step fails at once.
    r = planted(scratch, "rehearse", states={P.preds(N)[5]: "pending"})
    doc = c.outcome(r.run("build-freeze", "--rehearse"), "build_failed", "rehearsal on a planted root without presets",
                    ["release: configure"])
    c.expect((doc.get("preconditions") or {}).get("outcome") == "refused_preconditions" and
             P.preds(N)[5] in json.dumps(doc.get("preconditions")), "rehearsal still reports the preconditions",
             json.dumps(doc.get("preconditions"))[:300])
    c.expect(doc.get("record_written") is False and not (r.root / P.RECORD).exists(), "rehearsal writes no record")
    out = r.root / "out"
    c.expect(sorted(p.name for p in out.iterdir()) == ["r6-evidence-rehearsal"] if out.is_dir() else False,
             "rehearsal writes only under out/r6-evidence-rehearsal/", str(list(out.iterdir()) if out.is_dir() else []))
    c.expect((out / "r6-evidence-rehearsal" / r.head() / "logs" / "release-configure.log").is_file() and
             not (out / "r6-evidence-rehearsal" / r.head() / "src").exists(),
             "rehearsal keeps its logs and removes its worktree")
    kept_file = out / "r6-evidence-rehearsal" / r.head() / "rehearsal.json"
    kept = json.loads(kept_file.read_text(encoding="utf-8")) if kept_file.is_file() else {}
    c.expect(kept.get("outcome") == "build_failed" and kept.get("configurations") == {},
             "a failed rehearsal still writes rehearsal.json with the configurations that built", str(kept)[:300])
    code, _, _, err = r.run("build-freeze", "--rehearse", "--check-only")
    c.expect(code == 2, "--rehearse with --check-only is a usage error (exit 2)", f"exit {code} {err.strip()}")
    code, _, _, err = r.run("build-freeze", "--rehearse", "--rebuild")
    c.expect(code == 2, "--rehearse --rebuild without a built release configuration is a usage error", f"exit {code} {err.strip()}")
    c.expect(not (r.root / P.RECORD).exists(), "no record after the refused runs either")

    # static scan: the freeze code and these tests never name the sealed holdout folder or its backup
    needles = ("r6-" + "holdout", "holdout-" + "backup")
    files = [P.EVIDENCE] + sorted(P.HERE.glob("*.py"))
    hits = [f"{f.name}: {n}" for f in files for n in needles if n in f.read_text(encoding="utf-8")]
    c.expect(not hits, "no reference to the sealed holdout folder or its backup", "; ".join(hits))

    live = P.run(P.REPO, "build-check", "after-products")
    got = (live[1] or {}).get("outcome")
    c.outcome(live, got if got in ("ok", "pre_freeze") else "ok|pre_freeze",
              "live check on this repository (ok or pre_freeze)")
    return c.finish()


if __name__ == "__main__":
    sys.exit(main())
