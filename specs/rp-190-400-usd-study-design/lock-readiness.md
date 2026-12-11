# RP-190 lock-readiness record: 400 USD study design v6.6 (GEN vs P+, F16)

Research, doc-only, 2026-12-10 (EST, written 18:35-19:30). Outcome-blind: no RC1 or lane result, cells file,
MidiGenesis-out folder or rulings-2026-12-10.md read; no holdout path opened or searched; no money, no provider, no
build. Nothing here edits the design, the registration or any frozen file. This record is written by a research agent
that is a writer of this record (not of the design); it gives no ST verdict and no non-writer PASS.

**Text checked**: the git blob of `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.6.md` at 0f22c0c34
(blob id b341cdbdb5666258d26e0c11ea2c6dc4e375eeb4), read with `git show` / `git cat-file blob`, never the working file.
v6.6 supersedes v6.5 (its header); "v6.5" in the ledger title is read as "the current draft" (spec clarification).

**Sources**: dispositions `agents-1210b/b105/part-1-v6.5-dispositions.md` (f8ed5578f); change list
`b105/part-1-v6.6-changes.md` (0f22c0c34); owner literals `agents-1210b/b136-h1-literals.md` (6ea69dd64); steer
`docs/lab/engineering/steer.md` at 844e3741f §8 (lines 236-251); findings backlog `docs/lab/paper/findings-backlog.md` §11
(cb8aa9804, 2026-12-09 20:12 EST); audit `agents-1210b/b73-rev-status.md` §4 row RP-195.

**Verdict key** (spec FR-009): MET = the check ran and holds, with evidence; NOT MET = the check ran and fails (a design
note names the fix); BLOCKED = needs an act by someone else (named) or an input that does not exist yet.

## Verdict summary

| # | Ledger acceptance item | Verdict | Section |
|---|---|---|---|
| A1 | Dispositions list every b140 F-id and b141 gap with a section | **MET** (25/25; v6.6 sections found for all) | §1 |
| A2 | Independent arithmetic re-run matches (n_G >= 100 at the U edge, g_max) | **MET** (0 mismatches; W value BLOCKED on MG-1127, formula checked) | §2 |
| A3 | Each steer §8 value in the design with the same value and condition, ticked by ST | **NOT MET** (2 values differ: G2(a) and G3) and **BLOCKED** (ST ticks) | §3, design note DN-1, DN-2 |
| A4 | L2, L3, L6 verbatim from b136 (18:19), 0 blank owner cells | **MET** (3/3 found verbatim; 0 blank cells) | §4 |
| A5 | The 6 pilot-blocking findings-backlog entries placed, each with a commit | **MET pending commit** (6/6 placed; placement commit = the lead's commit of findings-backlog §12) | §5 |
| A6 | §23a byte range rule passes a dry hash | **MET** (0 CR, 1 heading, two tools agree; dry, not H1) | §6 |
| A7 | ST PASS | **BLOCKED** (ST = L2 statistics reviewer session, not yet named; RP-196 50-line PASS also before the lock) | §7 |

H1 cannot lock on this text: A3 needs a ruling (DN-1, DN-2) and A7 needs ST.

## §1 Dispositions coverage (A1)

Method: each marker `b140-Fn` / `b141-n` was searched in the v6.6 blob (not followed by a digit) and mapped to the
section heading it sits under. All 25 ids have a disposition in the v6.5 dispositions file and at least one marker in
v6.6 outside the change table (§24) and the review table (§25).

| Id | Disposition (v6.5 file) | v6.6 sections with the marker (excluding §24/§25) |
|---|---|---|
| b140-F1 | default | 11, 13, 13.1 |
| b140-F2 | default | 11, 13 (v6.6 F2 PARTIAL fix: §21 item 3, §25 Money per change list) |
| b140-F3 | default | 12, 13, 13.3, 21 |
| b140-F4 | fixed | 14.1, 21 |
| b140-F5 | fixed | 13.2, 21 |
| b140-F6 | default | 3.1, 21 |
| b140-F7 | fixed | 13.2, 23, 23a, Appendix Z |
| b140-F8 | fixed (owner 18:03) | 23 |
| b140-F9 | default | 11 |
| b140-F10 | fixed | 10, 11 |
| b140-F11 | default | 11, 18 |
| b140-F12 | default | 1, 11, 12, 16, 21, 23 |
| b140-F13 | fixed | 25 only (its disposition section is §25 Money: GM and ZM checks) |
| b140-F14 | fixed | 4 |
| b140-F15 | fixed | 6, 11, 17 |
| b140-F16 | fixed | 12, Appendix Z |
| b140-F17 | fixed | 21 |
| b140-F18 | fixed | 12 |
| b140-F19 | default | 13, 23 |
| b140-F20 | default | 11 |
| b141-1 | fixed | 14 |
| b141-2 | fixed | 11 |
| b141-3 | fixed | 4 |
| b141-4 | fixed | 11, 13 (v6.6 P4: header, 13, 13.2) |
| b141-5 | default | 23a, 23b |

Count without a section: **0 of 25**. Observations (not defects): the v6.5 file lists §23a for F2, F9, F20 and §6.1 for
F14; in v6.6 those sections carry the rule without repeating the marker (the §24 change table maps them). No v6.6 change
of value was found against the dispositions.

## §2 Independent arithmetic re-run (A2)

Written from the formulas only (§13 U and rho, §13.2 F8 D, §13.3 V, §14 n_G, §23a F6 E_avail and g_max, §9 rows 9-11),
inputs X 60,000,000, s 8, r 2, P 150 (owner option d, b136 17:50), kappa 1, grid C_k = k x 50,000. Exact integers and
`fractions`. Run from a scratch folder with `python -I` (no file added to the repository).

```python
from fractions import Fraction as Fr
X, s, r, P = 60_000_000, 8, 2, 150          # owner option d (b136 17:50); P = 150
POT, PILOT, V = 400_000_000, 40_000_000, 5_000_000
def rho(N): return 16 * 3 * N               # one micro-USD per admissible request
def U(C, kappa=1, N=3): return -(-kappa * C // 1) + rho(N)   # ceil(kappa*C) + rho (integer kappa here)
def D(Udev): return 2 * s * r * Udev        # F8
def Eavail(Dv): return POT - PILOT - X - Dv  # F6
def nG(Eav, u): return min(P, 10 * (Eav // (20 * u)))
def gmax(u, Udev, Upilot): return 1 + Fr(X, max(20 * u, 2 * s * Udev, 16 * Upilot, V))
for N in (3, 4):
    print(f"N={N}: rho={rho(N)} requests/song={16*3*N} F4 output={16*3*N*3000}")
edge = (POT - PILOT - X) // (200 + 2 * s * r)      # largest U_dev with n_G >= 100
print("edge", edge, "nG", nG(Eavail(D(edge)), edge), "nG(+1)", nG(Eavail(D(edge + 1)), edge + 1))
print("D", D(edge), "E_avail", Eavail(D(edge)))
e120 = (POT - PILOT - X) // (240 + 2 * s * r)
print("120 edge at U=U_dev", e120, nG(Eavail(D(e120)), e120), nG(Eavail(D(e120 + 1)), e120 + 1))
pil = (PILOT - V) // 16
print("pilot bound U<=", pil, "idle at edge", PILOT - 16 * edge - V)
g = gmax(edge, edge, edge); print("g_max edge", float(g), "trunc2", int(g * 100) / 100)
thr = (2 * s * edge) // 20 if (2 * s * edge) % 20 else (2 * s * edge) // 20 - 1
print("2sU_dev", 2 * s * edge, "largest U_k with 20U_k < 2sU_dev", thr)
g2 = gmax(thr, edge, thr); print("g_max case2", float(g2), "trunc2", int(g2 * 100) / 100)
for u in (1_000_000, 1_100_000, 1_250_000, 1_500_000):
    print("table U", u, [nG(Eavail(2 * s * rr * u), u) for rr in (0, 1, 2, 3)])
Cdev = 1_250_000; Udev = U(Cdev); Dd = D(Udev); Ea = Eavail(Dd); bnd = Ea // 240
Ck = max(k * 50_000 for k in range(1, 100) if U(k * 50_000) <= bnd)
print("b149-ST Udev", Udev, "D", Dd, "E_avail", Ea, "bound", bnd, "C_k", Ck, "U_k", U(Ck), "nG", nG(Ea, U(Ck)))
print("check Udev<=edge", Udev <= edge, "nG at Udev", nG(Ea, Udev))
```

Output (2026-12-10 ~19:00 EST):

```text
N=3: rho=144 requests/song=144 F4 output=432000
N=4: rho=192 requests/song=192 F4 output=576000
edge 1293103 nG 100 nG(+1) 90
D 41379296 E_avail 258620704
120 edge at U=U_dev 1102941 120 110
pilot bound U<= 2187500 idle at edge 14310352
g_max edge 3.3200008042669453 trunc2 3.32
2sU_dev 20689648 largest U_k with 20U_k < 2sU_dev 1034482
g_max case2 3.900001005333682 trunc2 3.9
table U 1000000 [150, 140, 130, 120]
table U 1100000 [130, 120, 120, 110]
table U 1250000 [120, 110, 100, 90]
table U 1500000 [100, 90, 80, 70]
b149-ST Udev 1250144 D 40004608 E_avail 259995392 bound 1083314 C_k 1050000 U_k 1050144 nG 120
check Udev<=edge True nG at Udev 100
```

| Value | Computed | Stated in v6.6 (line) | Equal |
|---|---|---|---|
| rho, requests per song (N = 3) | 144, 144 | 144 (291, 149) | yes |
| F4 output cap (N = 3) | 432,000 | 432,000 (148) | yes |
| rho, F4 output (N = 4, Appendix Z) | 192, 576,000 | 192, 576,000 (840-841) | yes |
| Floor edge U_dev (n_G 100) / n_G one above | 1,293,103 / 90 | 1,293,103 / 90 (415, 397) | yes |
| D, E_avail at the edge | 41,379,296 / 258,620,704 | same (397) | yes |
| 120-pair edge at U = U_dev | 1,102,941 | 1,102,941 (416) | yes |
| Pilot bound 16U + V <= 40,000,000 | U <= 2,187,500 | U <= 2,187,500 (254) | yes |
| Idle pilot remainder at the edge | 14,310,352 | 14,310,352 (256) | yes |
| g_max at the edge | 3.32 (truncated) | 3.32 (338) | yes |
| g_max case U_k <= 1,034,482 | 1,034,482; 3.90 | 1,034,482; 3.90 (339-340) | yes |
| n_G table, U 1.00/1.10/1.25/1.50, r 0..3 | 150/140/130/120; 130/120/120/110; 120/110/100/90; 100/90/80/70 | same (411-412) | yes |
| b149-ST worked example | U_dev 1,250,144; D 40,004,608; E_avail 259,995,392; bound 1,083,314; C_k 1,050,000; U_k 1,050,144; n_G 120 | same (422-423) | yes |
| W | formula only: sum of w_ue over every admissible request at maximum size; disclosure only, never reserved (292) | value needs the proven per-request input bound (MG-1127, final binary) | **BLOCKED** (value) |

Mismatches: **0**. The fixture domain at N = 3 (144 dispatches) is consistent: every "144" above is 16 x 3N at N = 3,
and Appendix Z states the N = 4 consequences (192) as not applicable (owner N = 3, 17:50).

## §3 Steer §8 value table (A3), for ST

Steer at 844e3741f, §8 "Pilot rules" and "G3" (lines 244-251). Research's match note is research's reading; the ST column
is left empty for the L2 statistics reviewer (research never fills it).

| # | Steer §8 value and condition | v6.6 line(s) | v6.6 value and condition | Research match note | ST |
|---|---|---|---|---|---|
| S1 | G2: no-go at **>= 2 of 8** ceiling stops in either arm | §12 l.260-262; §23a G2 l.712 | no-go at **3 or more of 8** terminal non-answer stops (ceiling, deadline, F2 timeout) in either arm | **Differs**: the design threshold is 3+, not 2+ (v6.1 RT-9 choice with OC reasons, l.267-268). A pilot with exactly 2 of 8 stops is GO in the design and no-go in steer. Stop classes are wider in the design (adds deadline and F2). See DN-1 | |
| S2 | G2: any instrument failure = no-go | §12 l.262-263; §23a l.712 | any instrument failure = no-go | same | |
| S3 | G2: pooled band **2..14 of 16** | §12 l.263; §23a l.712; §23 V4-1 l.625 | pooled qualified count outside 2..14 of 16 = no-go | same | |
| S4 | a no-go ends the design; **no automatic second pilot** | §12 l.277-279 | a no-go ends this design; no second pilot inside this design | same (design is stricter: no second pilot at all) | |
| S5 | one identical 16-cell block at the main C, U and N, with **16U <= 40,000,000** | §12 l.250-254; §13.3 l.387-388 | one 16-cell block at the main C, U, N, ...; **16U + V <= 40,000,000** (U <= 2,187,500) | stricter form (V = 5,000,000 inside the pilot pot); steer's condition holds whenever the design's does | |
| S6 | G3 estimand: the at-cap assigned workflow | §1 l.18-21; §16 l.474-482 | estimand delta_Q of the complete assigned workflow, every stop Q = 0, at-cap d\* | same | |
| S7 | G3: above **20%** cap-stops in either arm, or a gap over **10 points**: caveat and no categorical claim | §16 l.476-479; §23a G3 l.713 | G3 fires if t_a > **0.10** in either arm, or t_GEN and t_P+ differ by more than **5 points**, or provider-side shares differ by more than 5 points; then caveat and no categorical claim | **Differs**: thresholds 10% and 5 points, not 20% and 10 points (stricter: fires whenever steer's rule fires, and more often); t_a also counts deadline and F2 stops; an extra provider-side clause. See DN-2 | |
| S8 | saturation flag below **0.10** or above **0.90** | §16 l.483-485; §23a l.714 | both arms < 0.10 or both > 0.90: counts and interval only | same values; design states "both arms" (steer silent on one vs both; design reports a one-arm floor or ceiling separately) | |

Result: 6 of 8 rows same value and condition (S5 in a stricter form); **S1 and S7 differ**. Verdict NOT MET until a
ruling: either the design text adopts steer's values, or the PM/owner records that steer §8 is amended to the design's
values (research's recommendation in DN-1/DN-2). ST ticks are BLOCKED on the ST session.

## §4 Owner literals L2, L3, L6 (A4)

Comparison: for each b136 line "Lk = ...", the text after "Lk = " searched in the v6.6 blob after joining wrapped lines
(whitespace runs read as one space; table pipes and `**` removed), per spec SC-004.

| Literal | b136 (6ea69dd64, "Added 2026-12-10 18:19 EST") | Found in v6.6 | Where |
|---|---|---|---|
| L2 | "Accept as proposed (Rec.)": label Exploratory; statistics reviewer = a fresh independent Claude review session with no access to the design's writers, named before the freeze; its hash published before the first paid pilot send; recorded 2026-12-10 18:19 EST | yes, 1 occurrence, 0 differences | §23 table row "L2 label and statistics reviewer" (l.639) |
| L3 | "Accept as proposed (Rec.)": custodian = a fresh PM-started session, owner fallback; PM holds the salt; recorded 2026-12-10 18:19 EST | yes, 1, 0 differences | §23 l.640 |
| L6 | "Newest Opus, effort medium": exact model id pinned at the freeze; effort medium; recorded 2026-12-10 18:19 EST | yes, 1, 0 differences; the 18:23 confirmation follows it | §23 l.641 |

Blank owner cells in §23 and §23a: **0** (no table row with an empty cell; 0 occurrences of "OWED" or "TBD"). The §23a
lock-block rows (l.739-741) restate the literals in the design's stricter reading (b145-A1: "the freeze" = H1; "its hash"
= H1 and H2 hashes, publication approved separately); the verbatim literals stand in §23 and the reading is disclosed in
§23 notes (l.648). The ⟨LOCK⟩ fields (30 occurrences above Appendix Z) are lock-time values, not owner cells.

## §5 Pilot-blocking findings-backlog entries (A5)

The six "Yes" entries of findings-backlog §11 ("Blocks the 400 USD study: 6 Yes", cb8aa9804), the subject b73 §4 gave
the audit's RP-195 and the allocation folded into RP-190. They were raised against the option-3 design (arms S, W,
S-nolock, D) and its funding-trigger rule T1-T6; the study is now GEN vs P+ (F16). Each is placed against v6.6:

| FB | Subject | v6.6 section | Placement (holding row) | Commit |
|---|---|---|---|---|
| FB-071 | No paid scoped route; one S/W/S-nolock builder | none: GEN and P+ are whole-song F16 workflows (§2, §5); no scoped request | **Not applicable to GEN vs P+**; MG-1109 keeps it for the legacy option-3 arms only; not a pilot blocker of this design | cb8aa9804 (entry, MG-1109); this placement: lead's commit of findings-backlog §12 |
| FB-072 | Study cap hard-coded to the RC1 window | §13, §13.1 (400 cap, pots, provider limit), §20 (MG-1079 journal) | **Applies**: amendment to MG-1079 (study cap configurable over every key and process, no opening balance outside, study end date); a §21 GO receipt depends on it; see DN-3 | cb8aa9804; this placement commit |
| FB-073 | MG-1109 dependencies and paid-path hours | none for MG-1109 (not used); the paid guards are §20/§21 (MG-1079, MG-1096 recorded pass at GO) | **Not applicable as written** (MG-1109 is not on the GEN vs P+ path); the paid-guard dependency it names is covered by §20 and the GO receipts | cb8aa9804; this placement commit |
| FB-075 | Track-name events on export and REGISTER bounds | §4 (F16 hard-requirement table: role -> track, channel, pitch range), §6.1 Q8 (role range table) | **Applies**: clarify items at MG-1059 and MG-1050 specify (track-name event per track; notes within the role range); see DN-4 | cb8aa9804; this placement commit |
| FB-076 | Home of the brief overlap-audit tool | §3.1 (copying check before sealing), §8 9c (overlap alarm against a frozen reference list) | **Applies**: MG-1110 (owner 2026-12-09, "Add MG-1110 (Recommended)"); see DN-5 | 88ef63c85 (MG-1110 recorded in the entry); this placement commit |
| FB-078 | Engineering inputs of the sealed trigger rule T1-T6 | none: funding for GEN vs P+ is the owner floor (decision 1, §14) and B1, not T1-T6 | **Not applicable to GEN vs P+** (the trigger rule belongs to the legacy design, kept unactivated; RP-191 record); MG-1102 blind mode stays a legacy item | cb8aa9804; this placement commit |

6 of 6 placed (3 apply, 3 not applicable with a reason). The same rows are appended as findings-backlog §12; the lead's
commit of that section is the placement commit (task T015).

## §6 Dry hash of the §23a byte rule (A6)

Rule (§23a l.678-686): git blob at the commit, read with `git cat-file blob`; 0 CR bytes; exactly one line equal to
`## Appendix Z (not hashed)`; bytes from 0 up to and excluding the first byte of that line.

```text
git cat-file blob 0f22c0c34:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.6.md > blob.bin
python -I dry.py      # counts and sha256 of bytes [0, offset)
head -c 103753 blob.bin | sha256sum
```

| Check | Result |
|---|---|
| blob id | b341cdbdb5666258d26e0c11ea2c6dc4e375eeb4 |
| blob bytes | 109,054 |
| CR bytes (0x0D) | 0 |
| lines equal to `## Appendix Z (not hashed)` | 1 |
| start of that line (byte offset = hashed length) | 103,753; the two bytes before it are LF LF (blank line inside the hash, as the rule says) |
| sha256 of bytes [0, 103,753) — Python hashlib | d0a83094582b8da202c31c8da28f047f0e6e10963bb7db1d3a055d675a59d77b |
| same — `head -c` + `sha256sum` | d0a83094582b8da202c31c8da28f047f0e6e10963bb7db1d3a055d675a59d77b |
| ⟨LOCK⟩ fields above Appendix Z | 30 (unfilled) |

**Dry, not H1**: the ⟨LOCK⟩ values are unfilled, the commit is a draft commit, and no H1 log line is written. The rule is
unambiguous on this blob (one reading only). The dry hash also shows the rule needs no file other than the blob.

## §7 Reviews (A7)

- **ST PASS: BLOCKED.** Actor: the L2 statistics reviewer, "a fresh independent Claude review session with no access to
  the design's writers, named before the freeze" (§22, §23); its session id is a ⟨LOCK⟩ field. It ticks §3 and gives
  the PASS. Research does not fill either.
- **RP-196 50-line PASS: BLOCKED** (before the lock only; b147). Actor: non-writer reviewers of v6-v6.6.
- The non-writer review of v6.6 and registration v3 running now (lead's note) is not ST and not RP-196 unless the PM
  says so; its result may add design notes.
- H1 itself, registration, pricing and any send stay out of scope.
