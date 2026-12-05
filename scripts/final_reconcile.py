#!/usr/bin/env python3
"""MG-301 and MG-580 final reconciliation. Standard library only, offline, read-only except for its own report.

Reconciles every feature ID MG-001..MG-301 (rounds 1 and 2) across the archived plans, the execution ledger and the
Spec Kit directories;
verifies gate evidence, real-validation sub-gates and the commit history; states the release hold; and hands off an
exact, ordered next-action list. MG-301 scope (no Round 3 declaration in the ledger): MG-001..MG-301, the round-1 plan (docs/lab/engineering/rounds/archive/autocreator-round1.md)
and the archived round-2 plan (docs/lab/engineering/rounds/archive/autocreator-round2.md). Later ledger records (Round 3, MG-302 onward, planned
in the root autocreator.md) are reported as out of scope with their states, never as missing or failed.

Commands (all accept --root DIR, default: this repository):
  verify [--require-complete]  print the reconciliation; exit 1 on any integrity error (or while incomplete with
                               --require-complete); exit 2 when an input is missing or unreadable
  write                        write docs/lab/engineering/release/final-reconciliation.json and .md (history pinned to HEAD)
  check                        recompute with history pinned to the revision recorded in the committed report (it must
                               be an ancestor of HEAD), compare with the committed files, and scan later commits

Rules (see specs/301-mg-301-final-reconciliation/plan.md):
  R1 plan definitions and table rows: every ID exactly once      R6 not_applicable needs a reason; blocked a note
  R2 ledger: every ID exactly once, in plan order, same name     R7 mock evidence labelled real
  R3 round 2: exactly one specs/NNN-mg-NNN-* directory           R8 blocked items, release hold, no tags
  R4 pass: checks, native check, exit 0, logs + digests, revision R9 commit messages: no attribution, no forbidden wording
  R5 real sub-gate pass: real evidence present with its digest   R10 next actions

MG-580 extension: when the ledger declares the Round 3 extension (`round3.baseline_count` + `round3.new_count`), the
scope is MG-001..MG-<total> (581): Round 3 IDs (MG-302 onward) must be defined once in the active plan autocreator.md
and follow the round-2 rules (spec directory, revision in history); the report adds per-round summaries, the evidence
index (R11: every ID listed; stale is a next action), the owner review freshness and the MG-571 release readiness
summary (R12: its integrity errors). Without the declaration everything above is unchanged (MG-301 scope).

MG-582 extension: once the Round 3 plan is archived (docs/lab/engineering/rounds/archive/autocreator-round3.md), Round 3 IDs must be defined
there and the active autocreator.md is the Round 4 plan. A ledger that declares `round4` widens the scope to
MG-001..MG-610 (per-round summaries for rounds 1..4, round-4 spec directories); without it the Round 4 plan entries
are reported as planned (not in the ledger yet), never as integrity errors. Without the archive (older checkouts and
fixtures) the Round 3 plan is the active autocreator.md, as before.

MG-610 extension: with the Round 4 declaration the report adds a `round4` summary (MG-582..MG-<last>, owner amendments
included): states, open records, Round 4 real-validation sub-gates, the owner hands-on checks of ROUND4_OWNER_CHECKS
(pass only when every mapped sub-gate is pass or not_applicable with a note; otherwise owner-pending, never counted as
passed), the release hold and a Round 4 result. R13: an owner check maps to an ID that is not in the ledger. Completion
still depends on feature states only (MG-580 rule).

MG-612 extension: once the Round 4 plan is archived (docs/lab/engineering/rounds/archive/autocreator-round4.md), Round 4 IDs (MG-582..MG-611)
must be defined there and the active autocreator.md is the Round 5 plan. A ledger that declares `round5` widens the scope
to MG-001..MG-643 (rounds 1..5, round-5 spec directories; the Round 4 row and summary stop at MG-611); without it the
Round 5 plan entries are reported as planned, never as integrity errors.

MG-643 extension: with the Round 5 declaration the report adds a `round5` summary (MG-612..MG-<last>) built like the
Round 4 summary: states, open records, the Round 5 real-validation sub-gate (MG-642), the owner hands-on checks of
ROUND5_OWNER_CHECKS (REAL-SONG-R5 mapped to MG-642; blind listening and the real prompt A/Bs have no ledger sub-gate and
stay owner-pending), the release hold and a Round 5 result. R13 applies to Round 5 owner checks too. The Round 4
summary and every earlier section are unchanged.

MG-644 extension: once the Round 5 plan is archived (docs/lab/engineering/rounds/archive/autocreator-round5.md), Round 5
IDs (MG-612..MG-643) must be defined there and the active autocreator.md is the Round 6 plan. A ledger that declares
`round6` widens the scope to MG-001..MG-827 (rounds 1..6, round-6 spec directories; the Round 5 row and summary stop at
MG-643); without it the Round 6 plan entries are reported as planned, never as integrity errors. A Round 6 summary is
MG-827's work (R6-060). The Round 6 amendments (rp178 MG-828..MG-835, then cpptools and later ones from the id map,
`ledger.py amend-round6`) widen the scope by the amendment records present or declared (before that they are reported
as planned); the Round 6 row spans MG-644 to the last amendment record.

This tool never contacts a network service, never creates tags or releases and never edits the ledger. It makes no
claim about musical quality.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from ledger import NON_MOCK_KINDS, REAL_GATES, ROUND6_AMENDMENTS as _R6_AMENDMENTS, declared_amendment_ids  # noqa: E402

# Forbidden wording and attribution lines, assembled from fragments so this file never contains them (the same patterns
# as `mg_repo_check quality-gate scan`; were imported from scripts/quality_gate.py before MG-858 ported it to C++).
_TERM_PARTS = (("pat", "ent"), ("i", "p", " pol", "icy"))
_ATTRIBUTION_PARTS = (("co-auth", "ored-by"), ("generated with ", "claude ", "code"))


def _rx(parts):
    words = "".join(parts).split(" ")
    return re.compile(r"\b" + r"\s+".join(re.escape(w) for w in words), re.IGNORECASE)


TERMS = [_rx(p) for p in _TERM_PARTS]
ATTRIBUTION = [_rx(p) for p in _ATTRIBUTION_PARTS]

SCHEMA = "midigenesis.final_reconciliation"
LAST_ID = 301
ROUND2_FIRST = 137
EXPECTED = [f"MG-{i:03d}" for i in range(1, LAST_ID + 1)]
REAL_KINDS = NON_MOCK_KINDS - {"native-windows"}
OWNER_BLOCKED = ("MG-010", "MG-135")
ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round1.md"
ACTIVE = "docs/lab/engineering/rounds/archive/autocreator-round2.md"
LEDGER = ".autonomy/ledger.json"
ACTIVE3 = "docs/lab/engineering/autocreator.md"
ROUND3_FIRST = 302
ROUND3_ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round3.md"
ROUND4_FIRST = 582
ROUND4_ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round4.md"  # MG-612: Round 4 plan archived at the Round 5 activation
ROUND5_FIRST = 612
ROUND5_ARCHIVE = "docs/lab/engineering/rounds/archive/autocreator-round5.md"  # MG-644: Round 5 plan archived at the Round 6 activation
ROUND6_FIRST = 644
# MG-611: Round 4 owner amendments after MG-610 (owner chat 2026-12-02), as in scripts/ledger.py ROUND4_AMENDMENTS.
ROUND4_AMENDMENTS = ("MG-611",)
# Round 6 amendments after MG-827 (rp178, cpptools, ...; `ledger.py amend-round6`): every amendment MG id of the
# Round 6 id map, as in scripts/ledger.py ROUND6_AMENDMENTS.
ROUND6_AMENDMENTS = tuple(_R6_AMENDMENTS)
# MG-610: owner hands-on checks still open at the end of Round 4, each mapped to the ledger IDs whose real-validation
# sub-gates track it. A check is "pass" only when it maps to at least one sub-gate and every mapped sub-gate is pass or
# not_applicable with a recorded note; otherwise it stays "owner-pending". A check with no mapped sub-gate (Ableton
# manual import) can only change when the owner records evidence and a sub-gate is mapped here.
ROUND4_OWNER_CHECKS = (
    ("NR-R4", "Narrator over the Round 4 surfaces", ("MG-608",), "docs/lab/engineering/rounds/round4/accessibility-gate.md"),
    ("HC-R4", "High-contrast walk-through of the Round 4 surfaces", ("MG-608",), "docs/lab/engineering/rounds/round4/accessibility-gate.md"),
    ("AX-R4", "Axe.Windows or FastPass scan of the Round 4 dialogs (owner-installed tool)", ("MG-608",),
     "docs/lab/engineering/rounds/round4/accessibility-gate.md"),
    ("SCREENSHOT-REVIEW", "Owner visual review of the native screenshots", ("MG-609",), "docs/lab/engineering/rounds/round4/handoff.md"),
    ("LISTENING", "Owner listening with approved instruments and speakers", ("MG-092", "MG-127", "MG-294"),
     "docs/lab/owner/owner-validation.md"),
    ("MIDI-DEVICE", "Actual MIDI input and output device (loopMIDI, then a physical device)", ("MG-521", "MG-523"),
     "cmake/owner/midi_device_check.cmake"),
    ("GPU-CONSOLE", "GPU check at the physical console on a quiet host", ("MG-429",),
     "cmake/owner/gpu_console_check.cmake"),
    ("CLEAN-VM", "Clean Windows VM install and launch", ("MG-123", "MG-299", "MG-579"),
     "scripts/owner/hyperv-clean-vm.ps1"),
    ("POWER-CUT", "Power-cut recovery (virtual power cut; physical optional)", ("MG-351",),
     "scripts/owner/hyperv-clean-vm.ps1"),
    ("ABLETON-IMPORT", "Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note)", (),
     "docs/production/daw-import-checklist.md"),
)
# MG-643: owner hands-on checks of Round 5, same rule as ROUND4_OWNER_CHECKS. The real song and album run is the lead's
# under the owner's spend cap (MG-642 sub-gate); blind listening and the real prompt A/Bs are owner-only and have no
# ledger sub-gate, so they stay owner-pending until the owner records evidence and a sub-gate is mapped here.
ROUND5_OWNER_CHECKS = (
    ("REAL-SONG-R5", "Real Claude and local Qwen song and album production run within the owner spend cap",
     ("MG-642",), "docs/lab/engineering/rounds/round5/round5-plan.md"),
    ("BLIND-LISTENING-R5", "Owner blind A/B listening of the Round 5 songs with the preference loop", (),
     "docs/lab/owner/listening-loop.md"),
    ("PROMPT-AB-R5", "Real prompt A/Bs of the prompt kit and the songwriter guide under an owner cap (no benefit "
     "claimed before the result)", (), "specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md"),
)
EVIDENCE_INDEX = "docs/lab/engineering/reports/feature-evidence.md"
OWNER_REVIEW = "docs/lab/engineering/rounds/round2/owner-review.md"
OUT_JSON = "docs/lab/engineering/release/final-reconciliation.json"
OUT_MD = "docs/lab/engineering/release/final-reconciliation.md"
RELEASE_HOLD = ("Release hold: no tag, no release and no publication without the owner's separate authorization. "
                "Owner decision OD-4 (2026-11-30): hold. MG-135 (release candidate) stays blocked until the owner "
                "authorizes a release; this tool never creates tags, releases or uploads.")
OUT_OF_SCOPE = "out of scope: Round 3, planned in autocreator.md; not part of the MG-001..MG-301 reconciliation"
QUALITY = ("This is a technical reconciliation of identifiers, evidence and history. It makes no claim about musical "
           "quality; a complete result is not a listening verdict.")

HEAD_RE = re.compile(r"^#### (MG-\d{3}) — (.+?)\s*$", re.M)
ROW_RE = re.compile(r"^\| (MG-\d{3}) \|", re.M)
SPEC_RE = re.compile(r"^(\d{3})-mg-(\d{3})-")
MOCK_WORD = re.compile(r"mock|fake|simulat", re.I)
MOCK_KEYS = {"mock", "is_mock", "fake", "is_fake", "simulated", "is_simulated"}
MOCK_PROVIDERS = {"mock", "fake", "simulated", "stub"}


class Fatal(Exception):
    pass


def git(root: Path, *args: str) -> tuple[int, str]:
    r = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return r.returncode, r.stdout.strip()


def read_text(root: Path, rel: str) -> str:
    p = root / rel
    if not p.is_file():
        raise Fatal(f"missing input file {rel}")
    return p.read_text(encoding="utf-8")


def mock_marker(obj, depth: int = 0) -> str | None:
    """Return a reason when a JSON evidence document marks itself as mock, fake or simulated."""
    if depth > 40:
        return None
    if isinstance(obj, dict):
        for k, v in obj.items():
            kl = str(k).lower()
            if kl in MOCK_KEYS and (v is True or str(v).lower() == "true"):
                return f"field '{k}' is true"
            if kl in ("provider", "backend") and isinstance(v, str) and v.lower() in MOCK_PROVIDERS:
                return f"{k} '{v}'"
            if kl == "kind" and isinstance(v, str) and MOCK_WORD.search(v):
                return f"kind '{v}'"
            r = mock_marker(v, depth + 1)
            if r:
                return r
    elif isinstance(obj, list):
        for v in obj:
            r = mock_marker(v, depth + 1)
            if r:
                return r
    return None


class Reconciler:
    def __init__(self, root: Path, pin: str, ledger_path: Path | None = None):
        self.root = root
        self.pin = pin
        self.ledger_path = ledger_path  # tests: reconcile a ledger copy against this repository
        archived = (root / ROUND3_ARCHIVE).is_file()
        archived4 = archived and (root / ROUND4_ARCHIVE).is_file()
        self.plan3 = ROUND3_ARCHIVE if archived else ACTIVE3
        self.plan4 = ROUND4_ARCHIVE if archived4 else (ACTIVE3 if archived else None)
        archived5 = archived4 and (root / ROUND5_ARCHIVE).is_file()
        self.plan5 = ROUND5_ARCHIVE if archived5 else (ACTIVE3 if archived4 else None)
        self.plan6 = ACTIVE3 if archived5 else None
        self.planned: list[str] = []
        self.errors: list[dict] = []
        self._hash: dict[str, str | None] = {}
        self._exists: dict[str, str | None] = {}
        self.historical: set[str] = set()
        self.last, self.expected, self.extended, self.declared = LAST_ID, EXPECTED, False, None
        rc, out = git(root, "rev-list", pin)
        if rc != 0:
            raise Fatal(f"no git history at {pin}")
        self.reachable = set(out.split())

    def err(self, rule: str, ident: str, msg: str) -> None:
        self.errors.append({"id": ident, "rule": rule, "message": msg})

    def digest(self, rel: str) -> str | None:
        if rel not in self._hash:
            p = self.root / rel
            self._hash[rel] = hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else None
        return self._hash[rel]

    def full(self, rev: str) -> str | None:
        if rev not in self._exists:
            rc, out = git(self.root, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}")
            self._exists[rev] = out if rc == 0 and out else None
        return self._exists[rev]

    # R1 ------------------------------------------------------------------------------------------------------------
    def plan(self) -> dict[str, str]:
        texts = {ARCHIVE: read_text(self.root, ARCHIVE), ACTIVE: read_text(self.root, ACTIVE)}
        if self.extended:
            texts[self.plan3] = read_text(self.root, self.plan3)
            if self.plan4:
                texts[self.plan4] = read_text(self.root, self.plan4)
            if self.plan5:
                texts[self.plan5] = read_text(self.root, self.plan5)
            if self.plan6:
                texts[self.plan6] = read_text(self.root, self.plan6)
        heads, rows, names = collections.Counter(), collections.Counter(), {}
        where: dict[str, set] = collections.defaultdict(set)
        for rel, text in texts.items():
            for m in HEAD_RE.finditer(text):
                heads[m.group(1)] += 1
                names.setdefault(m.group(1), m.group(2))
                where[m.group(1)].add(rel)
            for m in ROW_RE.finditer(text):
                rows[m.group(1)] += 1
        for fid in self.expected:
            n = int(fid[3:])
            home = ARCHIVE if n < ROUND2_FIRST else (ACTIVE if n < ROUND3_FIRST else (
                self.plan3 if not self.plan4 or n < ROUND4_FIRST else (
                    self.plan4 if not self.plan5 or n < ROUND5_FIRST else (
                        self.plan5 if not self.plan6 or n < ROUND6_FIRST else self.plan6))))
            if heads[fid] != 1:
                self.err("R1", fid, f"appears {heads[fid]} time(s) among plan feature definitions (expected 1)")
            elif where[fid] != {home}:
                self.err("R1", fid, f"defined in {sorted(where[fid])[0]}, expected {home}")
            if rows[fid] != 1:
                self.err("R1", fid, f"appears {rows[fid]} time(s) in the plan feature tables (expected 1)")
        for fid in sorted((set(heads) | set(rows)) - set(self.expected)):
            home = self.home_of_planned(int(fid[3:]))
            if (home and int(fid[3:]) > self.last and where.get(fid) == {home} and heads[fid] == 1
                    and rows[fid] == 1):
                self.planned.append(fid)  # planned in its round's plan, not appended to the ledger yet
                continue
            self.err("R1", fid, "unexpected ID in the plan")
        return names

    # R2 ------------------------------------------------------------------------------------------------------------
    def load_ledger(self) -> dict:
        try:
            if self.ledger_path is not None:
                if not Path(self.ledger_path).is_file():
                    raise Fatal(f"missing input file {self.ledger_path}")
                d = json.loads(Path(self.ledger_path).read_text(encoding="utf-8"))
            else:
                d = json.loads(read_text(self.root, LEDGER))
            assert isinstance(d["features"], list)
        except Fatal:
            raise
        except (ValueError, KeyError, AssertionError, TypeError) as e:
            raise Fatal(f"unreadable ledger {LEDGER}: {e}")
        r3 = d.get("round3")
        if (isinstance(r3, dict) and isinstance(r3.get("baseline_count"), int)
                and isinstance(r3.get("new_count"), int) and r3["baseline_count"] + r3["new_count"] > LAST_ID):
            self.extended = True
            self.last = r3["baseline_count"] + r3["new_count"]
            self.expected = [f"MG-{i:03d}" for i in range(1, self.last + 1)]
            self.declared = f"ledger round3: {r3['baseline_count']} + {r3['new_count']}"
        r4 = d.get("round4")
        if (self.extended and isinstance(r4, dict) and isinstance(r4.get("baseline_count"), int)
                and isinstance(r4.get("new_count"), int) and r4["baseline_count"] + r4["new_count"] > self.last):
            self.last = r4["baseline_count"] + r4["new_count"]
            self.expected = [f"MG-{i:03d}" for i in range(1, self.last + 1)]
            self.declared = f"ledger round4: {r4['baseline_count']} + {r4['new_count']}"
            # MG-611: owner amendments appended after the Round 4 records (ledger.py amend-round4) widen the scope by
            # the amendment records present, in order; the round4 block itself never changes.
            ids = {f.get("id") for f in d["features"] if isinstance(f, dict)}
            amended = [a for a in ROUND4_AMENDMENTS if a in ids]
            if amended:
                self.last += len(amended)
                self.expected = [f"MG-{i:03d}" for i in range(1, self.last + 1)]
                self.declared += f" + {len(amended)} owner amendment(s) ({', '.join(amended)})"
        r5 = d.get("round5")
        if (self.last >= ROUND4_FIRST and isinstance(r5, dict) and isinstance(r5.get("baseline_count"), int)
                and isinstance(r5.get("new_count"), int) and r5["baseline_count"] + r5["new_count"] > self.last):
            # MG-612: the Round 5 baseline already counts the Round 4 owner amendments
            self.last = r5["baseline_count"] + r5["new_count"]
            self.expected = [f"MG-{i:03d}" for i in range(1, self.last + 1)]
            self.declared = f"ledger round5: {r5['baseline_count']} + {r5['new_count']}"
        r6 = d.get("round6")
        if (self.last >= ROUND5_FIRST and isinstance(r6, dict) and isinstance(r6.get("baseline_count"), int)
                and isinstance(r6.get("new_count"), int) and r6["baseline_count"] + r6["new_count"] > self.last):
            # MG-644: Round 6 follows the 643 records of Rounds 1..5
            self.last = r6["baseline_count"] + r6["new_count"]
            self.expected = [f"MG-{i:03d}" for i in range(1, self.last + 1)]
            self.declared = f"ledger round6: {r6['baseline_count']} + {r6['new_count']}"
            # Round 6 amendments (ledger.py amend-round6) widen the scope by the amendment records present, in
            # order, and by every id of an amendment `round6_amendments` declares; the round6 block never changes.
            ids = {f.get("id") for f in d["features"] if isinstance(f, dict)}
            declared = declared_amendment_ids(d)
            amended = sorted(set(declared) | {a for a in ROUND6_AMENDMENTS if a in ids}, key=lambda i: int(i[3:]))
            if amended:
                self.last += len(amended)
                self.expected = [f"MG-{i:03d}" for i in range(1, self.last + 1)]
                self.declared += f" + {len(amended)} amendment record(s) ({amended[0]}..{amended[-1]})"
        return d

    def home_of_planned(self, n: int) -> str | None:
        """The plan document that defines a planned (not yet appended) ID n of a later round."""
        if self.plan6 and n >= ROUND6_FIRST:
            return self.plan6
        return self.plan5 if self.plan5 and n >= ROUND5_FIRST else self.plan4

    def ledger(self, names: dict[str, str], d: dict) -> list[dict]:
        feats = d["features"]
        later = [] if self.extended else [
            f for f in feats if re.fullmatch(r"MG-\d{3,}", str(f.get("id"))) and int(str(f["id"])[3:]) > LAST_ID]
        self.later = later
        feats = [f for f in feats if not any(f is x for x in later)]
        ids = [f.get("id") for f in feats]
        count = collections.Counter(ids)
        exp = self.expected
        for fid in exp:
            if count[fid] != 1:
                self.err("R2", fid, f"appears {count[fid]} time(s) in the ledger (expected 1)")
        for fid in sorted(set(i for i in ids if i not in exp), key=str):
            self.err("R2", str(fid), "unexpected ID in the ledger")
        if sorted(ids, key=str) == exp and ids != exp:
            i = next(k for k, (a, b) in enumerate(zip(ids, exp)) if a != b)
            self.err("R2", exp[i], f"ledger out of plan order at position {i + 1}: found {ids[i]}")
        for f in feats:
            want = names.get(f.get("id"))
            if want is not None and f.get("name") != want:
                self.err("R2", f["id"], f"ledger name '{f.get('name')}' differs from plan name '{want}'")
        return feats

    # R3 ------------------------------------------------------------------------------------------------------------
    def spec_dirs(self, states: dict[str, str]) -> collections.Counter:
        dirs = collections.Counter()
        base = self.root / "specs"
        for p in sorted(base.iterdir()) if base.is_dir() else []:
            m = SPEC_RE.match(p.name)
            if p.is_dir() and m and m.group(1) == m.group(2):
                dirs[f"MG-{m.group(2)}"] += 1
        for fid in self.expected[ROUND2_FIRST - 1:]:
            # a feature that has not started yet may lack its directory (listed as a next action); never duplicates
            if dirs[fid] > 1 or (dirs[fid] == 0 and states.get(fid) not in ("pending", "in_progress")):
                self.err("R3", fid, f"{dirs[fid]} spec directories specs/{fid[3:]}-mg-{fid[3:]}-* (expected 1)")
        return dirs

    # R4 ------------------------------------------------------------------------------------------------------------
    def pass_evidence(self, f: dict, totals: dict) -> None:
        fid, checks = f["id"], f.get("checks") or []
        totals["passed"] += 1
        if not checks:
            self.err("R4", fid, "pass with no checks (fake pass)")
        elif not any(c.get("kind") == "native-windows" for c in checks):
            self.err("R4", fid, "pass without a native-windows check (mock-only cannot pass)")
        for c in checks:
            totals["checks_verified"] += 1
            if c.get("exit_code") != 0:
                self.err("R4", fid, f"check '{c.get('name')}' exit code {c.get('exit_code')}")
            log = str(c.get("log") or "")
            h = self.digest(log) if log else None
            if h is None:
                self.err("R4", fid, f"check '{c.get('name')}' log missing: {log}")
            elif h != c.get("log_sha256"):
                self.err("R4", fid, f"check '{c.get('name')}' log digest mismatch: {log}")
        rev = f.get("source_revision")
        if not rev:
            self.err("R4", fid, "pass without a source revision")
            return
        full = self.full(rev)
        if full is None and int(fid[3:]) < ROUND2_FIRST:
            # round-1 records are frozen history that predates the current history root; their records are
            # protected by the frozen digest (scripts/baseline_check.py), so this is reported, not failed
            self.historical.add(rev)
            totals["round1_outside_history"] += 1
        elif full is None:
            self.err("R4", fid, f"source revision {rev} is not in the history")
        elif int(fid[3:]) >= ROUND2_FIRST and full not in self.reachable:
            self.err("R4", fid, f"source revision {rev} is not in the history of {self.pin[:10]} (stale source)")

    # R5..R7 --------------------------------------------------------------------------------------------------------
    def real(self, f: dict, totals: dict) -> dict | None:
        fid = f["id"]
        rv = f.get("real_validation") or {}
        st, evs = rv.get("state"), [e for e in rv.get("evidence") or [] if isinstance(e, dict)]
        kinds = []
        for e in evs:
            kind, path = str(e.get("kind") or ""), str(e.get("path") or "")
            kinds.append(kind)
            h = self.digest(path) if path else None
            if h is None:
                self.err("R5", fid, f"real-validation evidence missing: {path}")
            elif e.get("sha256") and h != e.get("sha256"):
                self.err("R5", fid, f"real-validation evidence digest mismatch: {path}")
            reason = None
            if MOCK_WORD.search(kind):
                reason = f"kind '{kind}'"
            elif any(MOCK_WORD.search(part) for part in Path(path).parts):
                reason = f"path {path}"
            elif h is not None and path.lower().endswith(".json") and (self.root / path).stat().st_size < 16 << 20:
                try:
                    reason = mock_marker(json.loads((self.root / path).read_text(encoding="utf-8-sig")))
                except ValueError:
                    reason = None
            if reason and (kind in REAL_KINDS or st == "pass"):
                self.err("R7", fid, f"mock evidence labelled real ({reason})")
            elif st == "pass" and kind not in REAL_KINDS:
                self.err("R7", fid, f"mock evidence labelled real: kind '{kind}' is not a real evidence kind")
        if st == "pass":
            if not any(k in REAL_KINDS for k in kinds):
                self.err("R5", fid, "real-validation pass without real evidence")
            else:
                totals["real_passes"] += 1
        note = str(rv.get("note") or "").strip()
        if st == "not_applicable" and fid in REAL_GATES and f.get("state") == "pass" and not note:
            self.err("R6", fid, "defined real sub-gate marked not_applicable without a recorded reason")
        if st == "blocked" and not note:
            self.err("R6", fid, "blocked real sub-gate without a note naming the owner action")
        if fid in REAL_GATES or len(rv) > 1:
            return {"id": fid, "scope": rv.get("scope") or REAL_GATES.get(fid, ""), "state": st,
                    "kinds": sorted(set(kinds)), "note": note}
        return None

    # R9 ------------------------------------------------------------------------------------------------------------
    def scan_messages(self, rev_range: str) -> tuple[int, int]:
        rc, out = git(self.root, "log", "--format=%H%x1f%B%x1e", rev_range)
        attr = words = 0
        for rec in out.split("\x1e") if rc == 0 else []:
            if "\x1f" not in rec:
                continue
            h, msg = rec.strip().split("\x1f", 1)
            if any(rx.search(msg) for rx in ATTRIBUTION):
                attr += 1
                self.err("R9", h[:10], "commit message carries a co-author or AI attribution trailer")
            if any(rx.search(msg) for rx in TERMS):
                words += 1
                self.err("R9", h[:10], "forbidden wording in commit message")
        return attr, words

    # ----------------------------------------------------------------------------------------------------------------
    def run(self) -> dict:
        data = self.load_ledger()
        names = self.plan()
        self.later: list[dict] = []
        feats = self.ledger(names, data)
        dirs = self.spec_dirs({str(f.get("id")): str(f.get("state")) for f in feats})
        totals = {"passed": 0, "checks_verified": 0, "logs_verified": 0, "real_passes": 0,
                  "round1_outside_history": 0, "round1_revisions_outside_history": 0}
        real_rows, blocked, not_passed = [], [], []
        for f in feats:
            fid, st = f.get("id"), f.get("state")
            if fid not in self.expected:
                continue
            if st == "pass":
                self.pass_evidence(f, totals)
                if fid == "MG-135":
                    self.err("R8", fid, "release candidate recorded as pass: a release requires the owner's separate "
                                        "authorization")
            else:
                not_passed.append({"id": fid, "name": f.get("name"), "state": st})
            if st in ("blocked", "failed"):
                if not str(f.get("blocker") or "").strip():
                    self.err("R8", fid, f"{st} without blocker text")
                blocked.append({"id": fid, "name": f.get("name"), "blocker": f.get("blocker")})
            row = self.real(f, totals)
            if row:
                real_rows.append(row)
        totals["logs_verified"] = sum(1 for v in self._hash.values() if v is not None)
        totals["round1_revisions_outside_history"] = len(self.historical)
        for x in not_passed:
            x["spec_dir"] = dirs[x["id"]] > 0 if int(x["id"][3:]) >= ROUND2_FIRST else None
        rc, tags = git(self.root, "for-each-ref", "--format=%(refname:short)", "refs/tags")
        tags_list = tags.split() if rc == 0 and tags else []
        for t in tags_list:
            self.err("R8", t, f"tag '{t}' exists; tags and releases need the owner's separate authorization")
        rc, n = git(self.root, "rev-list", "--count", self.pin)
        attr, words = self.scan_messages(self.pin)
        history = {"revision": self.pin, "commits": int(n) if rc == 0 else 0, "attribution_findings": attr,
                   "wording_findings": words}
        states = dict(sorted(collections.Counter(str(f.get("state")) for f in feats).items()))
        open_feats = [x for x in not_passed if not (x["id"] in OWNER_BLOCKED and x["state"] == "blocked")]
        extras = self.extended_sections(feats) if self.extended else None
        if extras is not None and self.plan4 and self.last >= ROUND4_FIRST:
            extras["round4"] = self.round4_summary(feats)
        if extras is not None and self.plan5 and self.last >= ROUND5_FIRST:
            extras["round5"] = self.round5_summary(feats)
        result = "fail" if self.errors else ("incomplete" if open_feats else "complete")
        for key, lo, hi, checks in (("round4", ROUND4_FIRST, self.r4_last(), ROUND4_OWNER_CHECKS),
                                    ("round5", ROUND5_FIRST, self.r5_last(), ROUND5_OWNER_CHECKS)):
            if extras is None or key not in extras:
                continue
            rs = extras[key]
            span = {f"MG-{i:03d}" for i in range(lo, hi + 1)}
            own = tuple(f"owner check {c[0]} " for c in checks)  # R13 findings of this round's owner checks only
            rs["result"] = ("fail" if any(e["id"] in span or (e["rule"] == "R13" and e["message"].startswith(own))
                                          for e in self.errors)
                            else ("incomplete" if rs["open"] else "complete"))
        rep = {
            "schema": SCHEMA, "version": 1, "revision": self.pin, "result": result,
            "plan_count": len(names) - len(self.planned), "ledger_count": len(feats),
            "spec_dirs": {"round1": sum(dirs[i] for i in EXPECTED[:ROUND2_FIRST - 1]),
                          "round2": sum(dirs[i] for i in EXPECTED[ROUND2_FIRST - 1:])},
            "states": states, "not_passed": not_passed, "evidence": totals, "real_validation": real_rows,
            "blocked": blocked, "tags": tags_list, "release_hold": RELEASE_HOLD, "quality_claim": QUALITY,
            "out_of_scope": {"ids": (f"{self.later[0]['id']}..{self.later[-1]['id']}" if self.later else "none"),
                             "count": len(self.later), "note": OUT_OF_SCOPE,
                             "states": dict(sorted(collections.Counter(str(f.get("state")) for f in self.later).items()))},
            "history": history, "errors": self.errors,
            "next_actions": next_actions(self.errors, open_feats, real_rows, blocked, extras),
        }
        if extras is not None:
            rep["spec_dirs"]["round2"] = sum(dirs[i] for i in self.expected[ROUND2_FIRST - 1:ROUND3_FIRST - 1])
            r3_end = ROUND4_FIRST - 1 if self.plan4 else self.last
            rep["spec_dirs"]["round3"] = sum(dirs[i] for i in self.expected[ROUND3_FIRST - 1:r3_end])
            if self.last >= ROUND4_FIRST:
                rep["spec_dirs"]["round4"] = sum(dirs[i] for i in self.expected[ROUND4_FIRST - 1:self.r4_last()])
            if self.last >= ROUND5_FIRST:
                rep["spec_dirs"]["round5"] = sum(dirs[i] for i in self.expected[ROUND5_FIRST - 1:self.r5_last()])
            if self.last >= ROUND6_FIRST:
                rep["spec_dirs"]["round6"] = sum(dirs[i] for i in self.expected[ROUND6_FIRST - 1:])
            if self.plan4 and self.planned:
                rep["planned"] = {"ids": f"{self.planned[0]}..{self.planned[-1]}",
                                  "count": len(self.planned),
                                  "plan": self.home_of_planned(int(self.planned[0][3:])),
                                  "note": "planned in the active plan; not in the ledger until the lead runs "
                                          + ("`python scripts/ledger.py amend-round6`"
                                             if set(self.planned) <= set(ROUND6_AMENDMENTS) else
                                             "`python scripts/ledger.py extend`")}
            rep["out_of_scope"] = {"ids": "none", "count": 0, "states": {},
                                   "note": f"none: the ledger declares the Round 3 extension ({self.declared})"}
            rep.update(extras)
        return rep

    def r4_last(self) -> int:
        """Last Round 4 ID in scope: MG-611 once Round 5 records are in scope (MG-612), else the scope's last ID."""
        return min(self.last, ROUND5_FIRST - 1)

    def r5_last(self) -> int:
        """Last Round 5 ID in scope: MG-643 once Round 6 records are in scope (MG-644), else the scope's last ID."""
        return min(self.last, ROUND6_FIRST - 1)

    # MG-610 --------------------------------------------------------------------------------------------------------
    def round4_summary(self, feats: list[dict]) -> dict:
        """Round 4 (MG-582..last, owner amendments included): states, open records, real sub-gates, owner checks."""
        return self.round_summary(feats, ROUND4_FIRST, self.r4_last(), ROUND4_OWNER_CHECKS)

    # MG-643 --------------------------------------------------------------------------------------------------------
    def round5_summary(self, feats: list[dict]) -> dict:
        """Round 5 (MG-612..last): states, open records, real sub-gates, owner checks, as the Round 4 summary."""
        return self.round_summary(feats, ROUND5_FIRST, self.r5_last(), ROUND5_OWNER_CHECKS)

    def round_summary(self, feats: list[dict], lo: int, hi: int, owner_checks: tuple) -> dict:
        by_id = {str(f.get("id")): f for f in feats}
        span = [f"MG-{i:03d}" for i in range(lo, hi + 1)]
        members = [by_id[i] for i in span if i in by_id]
        open_ = [{"id": f["id"], "name": f.get("name"), "state": f.get("state")} for f in members
                 if f.get("state") != "pass"]
        subgates = []
        for f in members:
            rv = f.get("real_validation") or {}
            if f["id"] in REAL_GATES or len(rv) > 1:
                subgates.append({"id": f["id"], "scope": rv.get("scope") or REAL_GATES.get(f["id"], ""),
                                 "state": rv.get("state"), "note": str(rv.get("note") or "").strip()})
        checks = []
        for key, title, ids, source in owner_checks:
            ok = bool(ids)
            for fid in ids:
                f = by_id.get(fid)
                if f is None:
                    self.err("R13", fid, f"owner check {key} maps to {fid}, which is not in the ledger")
                    ok = False
                    continue
                rv = f.get("real_validation") or {}
                st, note = rv.get("state"), str(rv.get("note") or "").strip()
                if not (st == "pass" or (st == "not_applicable" and note)):
                    ok = False
            checks.append({"key": key, "title": title, "ids": list(ids), "source": source,
                           "state": "pass" if ok else "owner-pending"})
        return {"ids": f"{span[0]}..{span[-1]}", "count": len(members),
                "states": dict(sorted(collections.Counter(str(f.get("state")) for f in members).items())),
                "passed": sum(1 for f in members if f.get("state") == "pass"), "open": open_,
                "result": None, "real_subgates": subgates,
                "owner_pending": sum(1 for x in subgates if x["state"] in ("pending", "blocked")),
                "owner_checks": checks, "release_hold": RELEASE_HOLD}

    # MG-580 --------------------------------------------------------------------------------------------------------
    def generator_check(self, *args: str) -> bool | None:
        """Run one of the repository's own generators in --check mode; None when it is not present in the root."""
        script = self.root / "scripts" / args[0]
        if not script.is_file():
            return None
        r = subprocess.run([sys.executable, "-I", str(script), *args[1:]], cwd=self.root, capture_output=True,
                           text=True, encoding="utf-8", errors="replace")
        return r.returncode == 0

    def extended_sections(self, feats: list[dict]) -> dict:
        by_id = {str(f.get("id")): f for f in feats}
        rounds = []
        spans = [(1, 1, ROUND2_FIRST - 1, ARCHIVE), (2, ROUND2_FIRST, ROUND3_FIRST - 1, ACTIVE),
                 (3, ROUND3_FIRST, min(self.last, ROUND4_FIRST - 1) if self.plan4 else self.last, self.plan3)]
        if self.plan4 and self.last >= ROUND4_FIRST:
            spans.append((4, ROUND4_FIRST, self.r4_last(), self.plan4))
        if self.plan5 and self.last >= ROUND5_FIRST:
            spans.append((5, ROUND5_FIRST, self.r5_last(), self.plan5))
        if self.plan6 and self.last >= ROUND6_FIRST:
            spans.append((6, ROUND6_FIRST, self.last, self.plan6))
        for rnd, lo, hi, plan in spans:
            members = [by_id[i] for i in self.expected[lo - 1:hi] if i in by_id]
            revs = {f.get("source_revision") for f in members if f.get("state") == "pass" and f.get("source_revision")}
            rounds.append({"round": rnd, "ids": f"MG-{lo:03d}..MG-{hi:03d}", "plan": plan,
                           "states": dict(sorted(collections.Counter(str(f.get("state")) for f in members).items())),
                           "passed": sum(1 for f in members if f.get("state") == "pass"),
                           "source_revisions": len(revs)})
        idx_path = self.root / EVIDENCE_INDEX
        listed: set[str] = set()
        missing: list[str] = list(self.expected)
        if not idx_path.is_file():
            self.err("R11", EVIDENCE_INDEX, "evidence index missing; run `python -I scripts/feature_evidence.py`")
        else:
            listed = set(re.findall(r"\bMG-\d{3}\b", idx_path.read_text(encoding="utf-8")))
            missing = [i for i in self.expected if i not in listed]
            for fid in missing:
                self.err("R11", fid, f"not listed in the evidence index {EVIDENCE_INDEX}")
        evidence_index = {"path": EVIDENCE_INDEX, "ids_listed": len(set(self.expected) & listed),
                          "missing": missing[:50], "fresh": self.generator_check("feature_evidence.py", "--check")}
        owner_review = {"path": OWNER_REVIEW, "fresh": self.generator_check("ledger.py", "owner-review", "--check")}
        try:
            g = release_readiness_summary(self.root)
            readiness = {"available": True, "verdict": g["verdict"], "decision": g["decision"], "areas": g["areas"],
                         "owner_pending": g["owner_pending"], "errors": len(g["errors"])}
            if g["errors"]:
                self.err("R12", "MG-571", f"release readiness gate reports {len(g['errors'])} integrity error(s): "
                                          + "; ".join(g["errors"][:5]))
        except ReadinessUnavailable as e:
            readiness = {"available": False, "reason": str(e)}
        return {"scope": {"first": "MG-001", "last": f"MG-{self.last:03d}", "declared_by": self.declared},
                "rounds": rounds, "evidence_index": evidence_index, "owner_review": owner_review,
                "readiness": readiness}


class ReadinessUnavailable(Exception):
    """The release readiness gate could not run (a missing input, or the native tool is not available)."""


def release_readiness_summary(root: Path) -> dict:
    """MG-571 compact summary from `mg_repo_check release-readiness summary` (MG-857 moved the gate to C++; the binary
    path comes from MG_REPO_CHECK_EXE, set by CTest). Read-only: the tool reads the repository and prints one JSON line;
    exit 2 is a missing input, reported as unavailable like the former Fatal."""
    exe = os.environ.get("MG_REPO_CHECK_EXE", "")
    if not exe:
        raise ReadinessUnavailable("missing input: MG_REPO_CHECK_EXE is not set (the mg_repo_check binary that runs "
                                   "`release-readiness summary`)")
    try:
        r = subprocess.run([exe, "release-readiness", "summary", "--root", str(root)], capture_output=True, text=True,
                           encoding="utf-8", errors="replace", timeout=300)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise ReadinessUnavailable(f"mg_repo_check release-readiness summary could not run: {e}") from None
    if r.returncode != 0:
        msg = (r.stderr.strip().splitlines() or [f"exit {r.returncode}"])[-1]
        raise ReadinessUnavailable(msg.removeprefix("release readiness: error: "))
    return json.loads(r.stdout)


def next_actions(errors, open_feats, real_rows, blocked, extras=None) -> list[str]:
    acts = []
    if errors:
        acts.append(f"Lead: fix the {len(errors)} integrity error(s) in this report, then re-run "
                    "`python -I scripts/final_reconcile.py verify`.")
    if extras is not None:
        if extras["evidence_index"]["fresh"] is False:
            acts.append(f"Lead: regenerate the evidence index (`python -I scripts/feature_evidence.py`); "
                        f"{EVIDENCE_INDEX} differs from the ledger.")
        if extras["owner_review"]["fresh"] is False:
            acts.append(f"Lead: regenerate the owner review (`python scripts/ledger.py owner-review --write`); "
                        f"{OWNER_REVIEW} differs from the ledger.")
        if not extras["readiness"]["available"]:
            acts.append(f"Lead: the release readiness gate (MG-571) could not run: {extras['readiness']['reason']}.")
        elif extras["readiness"]["verdict"] != "go":
            acts.append(f"Lead: release readiness verdict is {extras['readiness']['verdict']} (areas: "
                        + ", ".join(f"{k} {v}" for k, v in extras["readiness"]["areas"].items())
                        + "); see docs/lab/engineering/release/release-readiness.md. Release stays on HOLD.")
    for x in open_feats:
        extra = " (no spec directory on this revision yet: run the Spec Kit workflow first)"             if x.get("spec_dir") is False else ""
        acts.append(f"Lead: land, gate and record {x['id']} ({x['name']}); ledger state is {x['state']}{extra}.")
    if open_feats:
        acts.append("Lead: after the last feature is recorded on clean main, run "
                    "`python -I scripts/final_reconcile.py verify --require-complete`, then `write`, commit the "
                    "report and run `check`.")
    else:
        acts.append("Lead: after any ledger change run `python -I scripts/final_reconcile.py write`, commit the "
                    "report and confirm `check` passes.")
    for r in real_rows:
        if r["state"] in ("pending", "blocked"):
            what = r["note"] or "provide real evidence or record not_applicable with a reason"
            acts.append(f"Owner: {r['id']} real-validation sub-gate '{r['scope']}' is {r['state']}: {what}")
    for rnd, c in ([(4, c) for c in (extras or {}).get("round4", {}).get("owner_checks", [])]
                   + [(5, c) for c in (extras or {}).get("round5", {}).get("owner_checks", [])]):
        if c["state"] != "pass":
            acts.append(f"Owner: Round {rnd} owner check {c['key']} ({c['title']}) is owner-pending; procedure: "
                        f"{c['source']}; tracked by "
                        + (", ".join(c["ids"]) + " real-validation sub-gate(s)" if c["ids"] else
                           "no ledger sub-gate (record evidence before it can count)") + ".")
    for b in blocked:
        if b["id"] == "MG-010":
            acts.append(f"Owner: none for MG-010 ({b['blocker']} It stays blocked.)")
        elif b["id"] == "MG-135":
            acts.append(f"Owner: MG-135 release candidate stays blocked ({str(b['blocker']).rstrip('.')}). Decide whether and when to "
                        "authorize a release; until then nothing is tagged or published.")
        else:
            acts.append(f"Owner: resolve or confirm the blocker of {b['id']}: {b['blocker']}")
    acts.append("Owner: no tag, release or publication will be made by automation; authorize any release "
                "separately and explicitly.")
    return acts


def cell(s) -> str:
    return str(s if s is not None else "").replace("|", "/").replace("\n", " ")


def round4_line(r4: dict, rnd: int = 4) -> str:
    opened = ", ".join(f"{x['id']} ({x['state']})" for x in r4["open"]) or "none"
    return (f"round {rnd} summary {r4['ids']}: passed {r4['passed']} of {r4['count']}; open {opened}; "
            f"result {r4['result']}")


def render_round4_md(r4: dict, rnd: int = 4) -> list[str]:
    pend = [c for c in r4["owner_checks"] if c["state"] != "pass"]
    L = [f"## Round {rnd} summary ({r4['ids']})", "",
         f"**Round {rnd} result: {r4['result']}.** Passed {r4['passed']} of {r4['count']}; states: "
         + ", ".join(f"{k} {v}" for k, v in r4["states"].items()) + ". Owner-pending real-validation sub-gates: "
         f"{r4['owner_pending']}; owner checks pending: {len(pend)} of {len(r4['owner_checks'])}. Owner-pending items "
         "are never counted as passed.", "",
         f"### Open Round {rnd} records", "", "| Feature | Name | State |", "|---|---|---|"]
    L += [f"| {x['id']} | {cell(x['name'])} | {x['state']} |" for x in r4["open"]] or ["| none | | |"]
    L += ["", f"### Round {rnd} real-validation sub-gates", "", "| Feature | Scope | State | Note |", "|---|---|---|---|"]
    L += [f"| {x['id']} | {cell(x['scope'])} | {x['state']} | {cell(x['note']) or '-'} |"
          for x in r4["real_subgates"]] or ["| none | | | |"]
    L += ["", "### Owner hands-on checks", "", "| Check | Title | Ledger sub-gates | State | Procedure |",
          "|---|---|---|---|---|"]
    L += [f"| {c['key']} | {cell(c['title'])} | {', '.join(c['ids']) or 'none'} | {c['state']} | `{c['source']}` |"
          for c in r4["owner_checks"]]
    L += ["", r4["release_hold"], ""]
    return L


def render_md(r: dict) -> str:
    h = r["history"]
    ext = "scope" in r
    last = r["scope"]["last"] if ext else f"MG-{LAST_ID:03d}"
    title = f"# Final reconciliation (MG-580, MG-001..{last})" if ext else "# Final reconciliation (MG-301)"
    L = [title, "",
         "Generated from the repository state by `python -I scripts/final_reconcile.py write`; verify with `check`.",
         "Do not edit by hand.", "",
         f"**Result: {r['result']}** at revision `{r['revision'][:10]}`.", "",
         "## Release hold", "", r["release_hold"], "",
         "## Quality statement", "", r["quality_claim"], "",
         "## Inventory", "",
         f"- Plan feature definitions: {r['plan_count']} (MG-001..{last})",
         f"- Ledger entries: {r['ledger_count']}",
         (f"- Spec directories: {r['spec_dirs']['round1']} round 1, {r['spec_dirs']['round2']} round 2, "
          f"{r['spec_dirs']['round3']} round 3"
          + (f", {r['spec_dirs']['round4']} round 4" if "round4" in r["spec_dirs"] else "")
          + (f", {r['spec_dirs']['round5']} round 5" if "round5" in r["spec_dirs"] else "")
          + (f", {r['spec_dirs']['round6']} round 6" if "round6" in r["spec_dirs"] else "") if ext else
          f"- Spec directories: {r['spec_dirs']['round1']} round 1, {r['spec_dirs']['round2']} round 2"),
         "- States: " + ", ".join(f"{k} {v}" for k, v in r["states"].items())]
    if ext:
        L += [f"- Scope: MG-001..{last} ({r['scope']['declared_by']})"]
        if "planned" in r:
            L += [f"- Planned, not in the ledger yet: {r['planned']['ids']} ({r['planned']['count']}) in "
                  f"`{r['planned']['plan']}`"]
        L += ["",
              "## Rounds", "", "| Round | IDs | Plan | Passed | States | Distinct source revisions |",
              "|---|---|---|---:|---|---:|"]
        L += [f"| {x['round']} | {x['ids']} | `{x['plan']}` | {x['passed']} | "
              + ", ".join(f"{k} {v}" for k, v in x["states"].items()) + f" | {x['source_revisions']} |"
              for x in r["rounds"]]
        ei, orv, rd = r["evidence_index"], r["owner_review"], r["readiness"]
        fresh = {True: "current", False: "stale (regenerate)", None: "not checked (generator absent)"}
        L += ["", "## Evidence index and owner review", "",
              f"- Evidence index `{ei['path']}`: {ei['ids_listed']} of {r['plan_count']} "
              f"IDs listed; missing: {', '.join(ei['missing']) or 'none'}; {fresh[ei['fresh']]}.",
              f"- Owner review `{orv['path']}`: {fresh[orv['fresh']]}.", "",
              "## Release readiness (MG-571)", ""]
        if rd["available"]:
            L += [f"Engineering verdict: {rd['verdict']}; release: {rd['decision']}; owner-pending sub-gates in the "
                  f"areas: {rd['owner_pending']}; readiness integrity errors: {rd['errors']}.", "",
                  "| Area | Status |", "|---|---|"]
            L += [f"| {k} | {v} |" for k, v in rd["areas"].items()]
        else:
            L += [f"Not available: {rd['reason']}."]
        L += [""]
        if "round4" in r:
            L += render_round4_md(r["round4"])
        if "round5" in r:
            L += render_round4_md(r["round5"], 5)
    else:
        L += [f"- Later ledger records {r['out_of_scope']['ids']} ({r['out_of_scope']['count']}): "
              f"{r['out_of_scope']['note']}; states: "
              + (", ".join(f"{k} {v}" for k, v in r["out_of_scope"]["states"].items()) or "none"), ""]
    L += ["## Features not passed", "", "| Feature | Name | State |", "|---|---|---|"]
    L += [f"| {x['id']} | {cell(x['name'])} | {x['state']} |" for x in r["not_passed"]] or ["| none | | |"]
    e = r["evidence"]
    L += ["", "## Evidence", "",
          f"Passed features verified: {e['passed']}; checks verified: {e['checks_verified']}; distinct logs hashed: "
          f"{e['logs_verified']}; real-validation passes with real evidence: {e['real_passes']}.", "",
          f"Round-1 passes whose recorded source revision predates the current history root: "
          f"{e['round1_outside_history']} ({e['round1_revisions_outside_history']} distinct revisions). These frozen "
          "records are protected by the round-1 baseline digest (`python -I scripts/baseline_check.py check`); their "
          "logs and digests above were verified.", "",
          "## Real-validation sub-gates", "", "| Feature | Scope | State | Evidence kinds | Note |", "|---|---|---|---|---|"]
    L += [f"| {x['id']} | {cell(x['scope'])} | {x['state']} | {', '.join(x['kinds']) or '-'} | {cell(x['note']) or '-'} |"
          for x in r["real_validation"]] or ["| none | | | | |"]
    L += ["", "## Blocked", "", "| Feature | Name | Blocker |", "|---|---|---|"]
    L += [f"| {x['id']} | {cell(x['name'])} | {cell(x['blocker'])} |" for x in r["blocked"]] or ["| none | | |"]
    L += ["", f"Tags present: {', '.join(r['tags']) or 'none'}.", "",
          "## Commit history", "",
          f"Revision `{h['revision'][:10]}`; commits: {h['commits']}; attribution findings: "
          f"{h['attribution_findings']}; forbidden-wording findings: {h['wording_findings']}.", "",
          "## Integrity errors", ""]
    L += [f"- [{x['rule']}] {x['id']}: {cell(x['message'])}" for x in r["errors"]] or ["None."]
    L += ["", "## Next actions", ""]
    L += [f"{i}. {a}" for i, a in enumerate(r["next_actions"], 1)]
    return "\n".join(L) + "\n"


def render_json(r: dict) -> str:
    return json.dumps(r, indent=2, ensure_ascii=False) + "\n"


def print_report(r: dict) -> None:
    h, e = r["history"], r["evidence"]
    ext = "scope" in r
    last = r["scope"]["last"] if ext else f"MG-{LAST_ID:03d}"
    print(f"plan IDs: {r['plan_count']} (MG-001..{last}); ledger entries: {r['ledger_count']}; "
          f"round-2 spec directories: {r['spec_dirs']['round2']}"
          + (f"; round-3 spec directories: {r['spec_dirs']['round3']}" if ext else "")
          + (f"; round-4 spec directories: {r['spec_dirs']['round4']}" if "round4" in r["spec_dirs"] else "")
          + (f"; round-5 spec directories: {r['spec_dirs']['round5']}" if "round5" in r["spec_dirs"] else "")
          + (f"; round-6 spec directories: {r['spec_dirs']['round6']}" if "round6" in r["spec_dirs"] else ""))
    print("states: " + ", ".join(f"{k}={v}" for k, v in r["states"].items()))
    if ext:
        print(f"scope: MG-001..{last} ({r['scope']['declared_by']})")
        if "planned" in r:
            print(f"planned (not in the ledger yet): {r['planned']['ids']} ({r['planned']['count']})")
        for x in r["rounds"]:
            print(f"round {x['round']} {x['ids']}: passed {x['passed']}; "
                  + ", ".join(f"{k}={v}" for k, v in x["states"].items())
                  + f"; distinct source revisions {x['source_revisions']}")
        ei, orv, rd = r["evidence_index"], r["owner_review"], r["readiness"]
        print(f"evidence index: {ei['ids_listed']} IDs listed, missing {len(ei['missing'])}, fresh={ei['fresh']}; "
              f"owner review fresh={orv['fresh']}")
        print(f"release readiness: {rd['verdict'] + ', release ' + rd['decision'] if rd['available'] else 'unavailable (' + rd['reason'] + ')'}")
        if "round4" in r:
            r4 = r["round4"]
            pend = [c["key"] for c in r4["owner_checks"] if c["state"] != "pass"]
            print(round4_line(r4))
            print(f"round 4 owner checks: {len(pend)} owner-pending of {len(r4['owner_checks'])} "
                  f"({', '.join(pend) or 'none'}); real sub-gates owner-pending {r4['owner_pending']}")
        if "round5" in r:
            r5 = r["round5"]
            pend = [c["key"] for c in r5["owner_checks"] if c["state"] != "pass"]
            print(round4_line(r5, 5))
            print(f"round 5 owner checks: {len(pend)} owner-pending of {len(r5['owner_checks'])} "
                  f"({', '.join(pend) or 'none'}); real sub-gates owner-pending {r5['owner_pending']}")
    else:
        o = r["out_of_scope"]
        print(f"later records {o['ids']} ({o['count']}): {o['note']}; states: "
              + (", ".join(f"{k}={v}" for k, v in o["states"].items()) or "none"))
    print("not passed: " + (", ".join(f"{x['id']} ({x['state']})" for x in r["not_passed"]) or "none"))
    print(f"evidence: passed={e['passed']} checks verified={e['checks_verified']} logs hashed={e['logs_verified']} "
          f"real passes={e['real_passes']} round-1 revisions outside history={e['round1_revisions_outside_history']}")
    for x in r["blocked"]:
        print(f"blocked: {x['id']} - {x['blocker']}")
    print(r["release_hold"])
    print(f"history: revision {h['revision'][:10]}, commits: {h['commits']}, attribution findings: "
          f"{h['attribution_findings']}, wording findings: {h['wording_findings']}")
    for x in r["errors"]:
        print(f"ERROR [{x['rule']}] {x['id']}: {x['message']}")
    print("next actions:")
    for i, a in enumerate(r["next_actions"], 1):
        print(f"  {i}. {a}")
    print(r["quality_claim"])


def head(root: Path) -> str:
    rc, out = git(root, "rev-parse", "HEAD")
    if rc != 0 or not out:
        raise Fatal("no git history (HEAD unresolved)")
    return out


def cmd_verify(root: Path, a) -> int:
    r = Reconciler(root, head(root)).run()
    print_report(r)
    print(f"final reconciliation: {r['result']}")
    if r["result"] == "fail" or (a.require_complete and r["result"] != "complete"):
        return 1
    return 0


def cmd_write(root: Path, _a) -> int:
    r = Reconciler(root, head(root)).run()
    (root / OUT_JSON).parent.mkdir(parents=True, exist_ok=True)
    (root / OUT_JSON).write_text(render_json(r), encoding="utf-8", newline="\n")
    (root / OUT_MD).write_text(render_md(r), encoding="utf-8", newline="\n")
    print(f"wrote {OUT_JSON} and {OUT_MD} (result: {r['result']}, {len(r['errors'])} error(s))")
    return 0


def cmd_check(root: Path, _a) -> int:
    jp, mp = root / OUT_JSON, root / OUT_MD
    if not jp.is_file() or not mp.is_file():
        print(f"STALE {OUT_JSON} or {OUT_MD} missing; run `final_reconcile.py write`")
        return 1
    try:
        rev = json.loads(jp.read_text(encoding="utf-8"))["revision"]
    except (ValueError, KeyError):
        print(f"STALE {OUT_JSON} unreadable; run `final_reconcile.py write`")
        return 1
    tip = head(root)
    if git(root, "merge-base", "--is-ancestor", rev, tip)[0] != 0:
        print(f"STALE recorded revision {str(rev)[:10]} is not an ancestor of HEAD; run `final_reconcile.py write`")
        return 1
    rec = Reconciler(root, rev)
    r = rec.run()
    norm = lambda s: s.replace("\r\n", "\n")  # noqa: E731
    stale = [p for p, want in ((OUT_JSON, render_json(r)), (OUT_MD, render_md(r)))
             if norm((root / p).read_text(encoding="utf-8")) != want]
    later = Reconciler(root, tip)
    later.scan_messages(f"{rev}..{tip}")
    for x in later.errors:
        print(f"ERROR [{x['rule']}] {x['id']}: {x['message']}")
    if stale:
        print(f"STALE {', '.join(stale)} differ(s) from the repository state; run `final_reconcile.py write`")
        return 1
    if later.errors:
        return 1
    print(f"final reconciliation report: OK (result {r['result']}, revision {rev[:10]})")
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
        if name == "verify":
            s.add_argument("--require-complete", action="store_true")
        s.set_defaults(fn=fn)
    a = p.parse_args(argv)
    try:
        return a.fn(Path(a.root).resolve(), a)
    except Fatal as e:
        print(f"final reconciliation: error: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
