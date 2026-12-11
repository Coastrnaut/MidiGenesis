# Second-pass check of the S-6 and MG-1106 goldens

Status: research check, 2026-12-09, research/paper worktree. This is the second pass the Round 8 handoff asks for
before the goldens are pinned. Nothing was built, run or registered. No product or repo code was read or imported.

Files checked:
- [s6-golden-cases.md](s6-golden-cases.md) (G01-G22 and the rulings);
- [mg1106-port-rules-goldens.md](mg1106-port-rules-goldens.md) (73 cases).

## Method

- Two scratch scripts (standard library only, run with `python -I`, kept outside the repo) typed each rule from the
  rule text of the two files. They take only the stated events or note tuples as input.
- S-6: an event-list reader (R-T1, R-T2, R-P1, R-P2), multiset scoring (R-M1), edit cost (R-E1), invalid output
  (R-P3, ruling 3), the three scope checks SC1-SC3, and track-name checks (ruling 1). G14 was decoded from the stated
  bytes, both encodings. G21 used a plain Pearson against the KK profile.
- MG-1106: every metric of sections 2-4, both composites (5.1, 5.2), the key estimate (6, one-pass Pearson as R2
  asks) and the verdict. The energy fit was run in both Pearson forms.
- My values were computed first. The file's values were compared afterwards.
- For each case I also checked that the planted wrong value differs from the right value beyond the agreement
  tolerance, so a parity check would reject it.

## Sample

- S-6: 20 cases. The four required (G01, G08, G10a/b/c, G22) plus G02, G06, G07, G11b, G12b, G14, G15, G16, G18,
  G18b, G19, G20, G21a, G21b.
- MG-1106: 46 cases plus the three gaming cases. All 19 items are covered (14 metrics, 2 extra members, 2
  composites, key estimate and verdict). The required K0, K-flat, K-bass, RS-4, EA-2, W-chord and G-1..G-3 are in.

## S-6 results

| Case | My value | File value | Agree | Planted wrong caught |
|---|---|---|---|---|
| G01 | P 8/8, D_lock 0, SC1-3 fail, R_scope 4, E 4, rt_ok true, acceptable false | same | yes | D_lock 1 ≠ 0: yes |
| G02 | P 7/8, D_lock 2, R_scope 4, E 6 | same | yes | D_lock 1: yes |
| G06 | P 7/8, D_lock 1, E 5 | same | yes | D_lock 2: yes |
| G07 | P 8/8, D_lock 1, E 5 | same | yes | 8/9: yes |
| G08 | P 1/2, D_lock 1 (both FIFO pairings give (Piano, 0, 60, 0, 480, 100)) | same | yes | 1/1: yes |
| G10a | no flag, P 8/8, D_lock 0, E 4 | same | yes | false flag: yes |
| G10b | one flag ppq_not_integral (tick 2305, div 384; 2305 × 480 mod 384 = 96), invalid: P 0/8, D_lock 8, E 16, rt_ok false | same | yes | rounded onset 2881: yes (no tuple may exist) |
| G10c | one flag (5761, 960; remainder 480), P 0/8, D_lock 8, E 16 | same | yes | E 4: yes |
| G11b | track_id_ambiguous, invalid: P 0/8, D_lock 8, E 16 | same | yes | P 8/8: yes |
| G12b | under R-T3 (match by name and program): P 4/8, D_lock 4, E 8 | same | yes | D_lock 0: yes. See ambiguity A1 |
| G14 | both byte strings decode to (64, 0, 200, 100), (64, 100, 200, 90), (67, 480, 480, 100); P 3/3, D_lock 0 | same | yes | LIFO tuple (64, 100, 100, 90): yes |
| G15 | |L| = 8 (onsets in [960, 3840)), P 8/8, D_lock 0. Overlap rule: |L| 10, P 9/10, D_lock 2 | same | yes | P_den 10: yes |
| G16 | P 4/8, D_lock 4, E 8 | same | yes | 1/2: yes, if P is compared as unreduced integers |
| G18 | P 8/8, D_lock 0, SC1-3 pass, R_scope 0, E 0, acceptable true | same | yes | acceptable false: yes |
| G18b | P 7/8, D_lock 2, R_scope 0, E 2 | same | yes | E 6: yes |
| G19 | SC1 fail, SC2 pass, SC3 pass, R_scope 4, E 4 | same | yes | E 1: yes |
| G20 | P 0/8, D_lock 8, E 16, rt_ok false | same | yes | E 12: yes |
| G21a | counts C5 D1 E2 F1 G3 A2 B2; KK: C major 0.930, next A minor 0.691 | same | yes | A minor: yes |
| G21b | counts A5 C2 D1 E3 F2 G#2 B1; KK: A minor 0.903, next A major 0.636 | same | yes | not in mutation log |
| G22 | P 0/0 (undefined), D_lock 0, R_scope 4 (Bass as B0), E 4 | P 0/0, D_lock 0, E = R_scope, "E = 4" proposed | yes | P = 1: yes |

G22: the proposed E = 4 is confirmed. It equals G01's R_scope. It can be pinned once the fixture is stated in full
(ambiguity A2).

## MG-1106 results

| Case | My value | File value | Agree | Planted wrong caught |
|---|---|---|---|---|
| LR-a | 0.5 | 0.5 | yes | 1.0: yes |
| LR-c | 0.333333333333 | same | yes | 0.5: yes (but see finding F1) |
| LR-e | 0.0 | 0.0 | yes | 1.0: yes |
| GF-a | 0.0 | 0.0 | yes | 1.0: yes |
| GF-c | 1.0 | 1.0 | yes | 0.0: yes |
| GF-e | unknown | unknown | yes | 0.0: yes |
| CT1 | 0.75 | 0.75 | yes | 0.8125: yes |
| CT1-off | 0.75 | 0.75 | yes | 0.375: yes |
| A2 | 0.8125 | 0.8125 | yes | 0.5: yes |
| A4 | 0.5 | 0.5 | yes | 0.875: yes |
| SA-1 | 0.8 | 0.8 | yes | 0.666666666667: yes |
| SA-min | 0.857142857143 | same | yes | 1.0: yes |
| CS-1 | 0.5 | 0.5 | yes | 1.0: yes |
| CS-gap | 1.0 | 1.0 | yes | 0.5: yes |
| MR-b | 1.0 | 1.0 | yes | 0.0: yes |
| MR-d | 0.333333333333 | same | yes | 0.166666666667: yes |
| ST-1 | 0.75 | 0.75 | yes | 0.6: yes |
| ST-rep | port unknown (0/0) | port unknown | yes | port 0.0: yes |
| MC-2 | 1.0 | 1.0 | yes | 0.5: yes |
| MC-4 | 0.5 | 0.5 | yes | 0.666666666667: yes |
| RS-4 | port 0.375; upper median gives 0.333333333333 | same pair | yes | 0.416666666667: yes |
| RS-6 | port 1.0; role-only reading gives 0.5 | same pair | yes | 0.5: yes |
| EA-1 | 0.990990253031 (both Pearson forms) | same | yes | 0.981980506062: yes (gap 0.009 > 1e-7) |
| EA-2 | port unknown (zero variance in x) | same | yes | 0.5: yes |
| EA-3 | 0.009009746969 | same | yes | 0.990990253031: yes |
| TR-2 | 1.0 | 1.0 | yes | 0.666666666667: yes |
| TR-4 | 0.333333333333 | same | yes | 0.666666666667: yes |
| FR-3 | 1 | 1 | yes | 0: yes |
| FR-4 | port 1 (latest start is C) | port 1 | yes | 0: yes |
| VR-2 | 0.370078740157 | same | yes | 0.0: yes |
| VR-3 | 0.236220472441 | same | yes | 0.157480314961: yes |
| GC-2 | 0.5 | 0.5 | yes | 0.333333333333: yes |
| SCt-1 | 0.534522483825 | same | yes | 0.654653670708: yes |
| F-rep | 0.833333333333 (members 1.0, unknown, 1.0, 0.5) | same | yes | 0.625: yes |
| F-CT1 | 0.5625 (members 0.5, 0.5, 0.75, 0.5) | same | yes | 0.583333333333: yes |
| F-none | undefined (all four unknown) | same | yes | 0.0: yes |
| W-chord | port 8/9 = 0.888888888889, coverage 0.5; with stepwise as a known 0.0: 0.8, coverage 10/18 | same | yes | 0.444444444444: yes |
| W-arp | 0.75, coverage 0.555555555556 | same | yes | 0.416666666667: yes |
| W-none | port undefined, coverage 0 | same | yes | 0.0: yes |
| K1 | C major 0.833782800, runner-up E minor 0.760248203, margin 0.073534597; A minor 0.390330 | same; A minor matches the section 10 correction | yes | E minor: yes |
| K2 | C major 0.756407093, A minor 0.712127265, G major 0.677454385; A minor target fail; D dorian pass | same | yes | A minor: yes |
| K12a | C major 0.906066006, A minor 0.714212918, margin 0.191853087 | same (0.191853088) | yes | margin 0: yes |
| K-tie | C, E, Ab major tied at 0.407178535; key C major, tied true; best minor C# minor 0.362003117; C major target pass | same | yes | tied false: yes |
| K-bass | A minor 0.854901875, C major 0.600627649; at bass weight 1.0 C major 0.790719597 over A minor 0.759683792; C major target fail | same | yes | C major: yes |
| K0 | undefined, empty; verdict not_estimable | same | yes | C major: yes |
| K-flat | undefined, flat_distribution; verdict not_estimable | same | yes | C major: yes |

Gaming cases:

| Case | My value | File value | Agree |
|---|---|---|---|
| G-1 | F-rep 0.833333 > F-CT1 0.5625 | same | yes |
| G-2 | W-chord > W-arp: port 0.888889 vs 0.75; with stepwise known 0.0, 0.8 vs 0.75 | same | yes |
| G-3 | one track 1.0; two pitched tracks a major third apart 4/24 = 0.166666666667 | same | yes |

K12a margin: my value 0.1918530874, the file rounds it to 0.191853088. Same value at 9 places.

## Disagreements

None. All 66 checked cases (20 S-6, 46 MG-1106) and the 3 gaming cases agree with the files. Every planted wrong value differs from the
right value and would be caught.

One label is wrong (no value changes):
- **F1, MG-1106 LR-c.** The planted value 0.5 is labelled "only the first two leaps counted". The first two leaps
  (+9, +5) are both unrecovered, which gives 0/2 = 0.0. The value 0.5 comes from the last two leaps (+5, -12: 1/2).
  The mutation log row says "leaps undercounted", which fits. Fix the case-table label to "only the last two leaps
  counted", or plant 0.0. The planted value is still caught either way.

## Rule text that allows two readings

- **A1, S-6 G12b (R-T3 against ruling 2).** R-T3 matches a locked track by (track id, program). Then the Piano
  track with program 1 is missing, its notes are not in O, and D_lock = 4, E = 8. Ruling 2 matches by name only and
  says every note of the track "counts as not preserved". If the matched track's notes are in O, their tuples carry
  program 1 and are not in L. Then |O \ L| = 4, D_lock = 8, E = 12, with P still 4/8. The file keeps D_lock = 4.
  Ruling 2 should say that the notes of a `locked_program_changed` track are left out of O (or are counted on the
  L side only). Otherwise a port author can reach D_lock 8.
- **A2, S-6 G22.** The fixture is "a song with no locked notes". It does not say whether the lock set is empty, or a
  lock range holds no base notes. With a range and an output note inside it, |O \ L| > 0 and D_lock > 0. State the
  lock set (for example: B0, lock set empty, output = B0). With that fixture my values match the proposal.
- **A3, MG-1106 key runner-up under a tie.** Section 6 does not define "runner-up" when keys tie. The file takes the
  next tied key (E major, margin 0). A port could instead take the best key outside the tie set (C# minor, margin
  0.045175). State the rule, since margin is compared.
- **A4, MG-1106 groove_consistency bar range.** The card says "consecutive bar pairs". It does not say whether bars
  run to the last onset or to the song's end. A trailing empty bar after a full bar gives a pair with Jaccard 0,
  which is not skipped. GC-1 and GC-2 give the stated values only if bars stop at the bar of the last onset (the view
  has no song-length field). State this.
- **A5, MG-1106 tick-in-bar against absolute tick.** chord_tone_ratio uses the absolute tick ("start % beat"); accent,
  meter and groove use tick-in-bar. The text is explicit, so this is not a second reading, but the two only differ
  in metres whose bar is not a whole number of beats. No golden tests that difference.

## Not verified

- G21 Temperley cross-check values (0.884, 0.600; 0.884, 0.552). They depend on the profile table typed in the repo
  script, which this pass did not read. A recalled Kostka-Payne table gave other numbers (C major 0.878, A minor
  0.869) but the same labels. The labels are the expected values and they agree. The cross-check is labelled a
  computation aid, not the oracle. The identical 0.884 for G21a and G21b is worth a second look by whoever owns
  that table.
- G17 (byte files by sha256) was not rechecked; the expected values equal G20's, which agree.

## Research lead rulings on the second pass (2026-12-09, about 19:50 EST)

These are a specify amendment to the MG-1106 and S-6 inputs. They do not edit 3c4062bd6 or s6-golden-cases.md in
place.

- **F1, LR-c.** Relabel the planted value 0.5 as "only the last two leaps counted". The value is unchanged and is still
  caught.
- **A1, G12b.** Under ruling 2, a locked track whose program changed contributes no tuples to O. Its locked notes all
  count as not preserved, so D_lock = 4. This agrees with R-T3. Ruling 2 gains the sentence: "notes of a locked track
  with a changed program are left out of O".
- **A2, G22.** The fixture is: base B0, an empty lock set, output equal to B0. So P = 0/0 (undefined, never 1),
  D_lock = 0, and E = 4, equal to G01's R_scope (confirmed by both passes).
- **A3, key ties.** The runner-up is the next key in the D7 order (lowest tonic first, then major before minor). When
  keys tie, the margin is 0 and `tied = true`. The best key outside the tie is not used. This keeps the file's values.
- **A4, groove_consistency.** Bars run from bar 0 to the bar that holds the last onset. Trailing empty bars are not
  counted. This keeps GC-1 and GC-2.
- **A5, chord_tone_ratio.** The rule stays as written: absolute tick. MG-1106 adds one golden in 6/8 where absolute
  tick and tick-in-bar give different chord lookups. Research supplies its values with the amendment.
- **Still open before pinning.** The G21 Temperley cross-check values (0.884 for both G21a and G21b) will be rechecked
  against the profile table in tests/oracles/theory, and the G17 byte files re-hashed.

## G17 and G21 recheck

Done 2026-12-09 with scratch `python -I` (standard library only, no repo modules imported). Both items agree; no value
in s6-golden-cases.md changes. This closes the "Still open before pinning" item above.

**G21 (Temperley cross-check).** tests/oracles has no theory profile table, so the profile and match method come from
the independent reference `scripts/experiments/theory_reference/theory_reference.py`: `PROFILES` (lines 35-41;
Temperley at lines 38-39), `MATCH["temperley"] = "pearson"`, `key_scores` and `rank` (lines 619-651), with a
duration-weighted pitch-class vector. Every note lasts 480 ticks, so the vector is 480 times the counts and Pearson r
equals the r of the counts. The counts in the file are right for both note sets.

| Case | Profile | Top | r | Runner-up | r |
|---|---|---|---|---|---|
| G21a | KK | C major | 0.929823 | A minor | 0.691336 |
| G21a | Temperley | C major | 0.883782 | G major | 0.599709 |
| G21b | KK | A minor | 0.903335 | A major | 0.635961 |
| G21b | Temperley | A minor | 0.883782 | F major | 0.552364 |

All eight values agree with the file to three decimals (0.930, 0.691, 0.884, 0.600, 0.903, 0.636, 0.884, 0.552).
The identical 0.884 is correct, not a copy error; the two Temperley scores are bit-for-bit equal
(0.8837822038323185). Reason: the Temperley minor profile is the major profile with the entries at semitones 3/4 and 8/9 above the tonic swapped
(major ... 2.0, 4.5 ... 2.0, 3.5; minor ... 4.5, 2.0 ... 3.5, 2.0; every other entry equal). Counted from the tonic,
G21a is C: [5,0,1,0,2,1,0,3,0,2,0,2] and G21b is A: [5,0,1,2,0,1,0,3,2,0,0,2], the same vector with the same two
swaps. Pearson r does not change when both vectors are permuted the same way, so r(G21a, C major) = r(G21b, A minor).
The KK profiles lack that symmetry, which is why the KK values differ (0.930 and 0.903).

One wording slip, left for the file's owner: the cross-check cites `theory_reference.py:34-37`, which covers the
section comment and the KK rows only. The Temperley rows are at lines 38-39 (34-41 covers all profiles).

**G17 (corrupt output files).** The file gives no hex or base64 byte strings for G17; it names the nine
`tests/oracles/fileformat/planted/corrupt_*.mid` files and their sha256. Each file was hashed twice: the working-tree
bytes at HEAD 2150399d7 (with `hashlib.sha256`) and the blob at the stated revision 55b47fcd7 (`git show | sha256sum`).
All 18 hashes equal the stated values, and the files are unchanged between 55b47fcd7 and HEAD. Sizes in bytes:
bad_magic 114, data_after_eot 30, five_byte_vlq 34, missing_data_byte 25, no_end_of_track 26, no_running_status 29,
smpte 26, track_count 26, truncated_chunk 111. The files have the `binary` attribute, so line-ending conversion does
not affect them.
