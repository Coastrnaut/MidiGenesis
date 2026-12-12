# none-b review: proposals grouped (lead), 2026-12-11

Engineering review lane, static reading only (no build, no run, no provider, no holdout). No ids are allocated and
the ledger is not edited. This is a proposed grouping for the owner, with Codex and research to review it first
(steer.md 11.7.96 Next).

**Inputs** (review/discovery ffe55c45f):
- `read-method-proposals.tsv`, `-p1`, `-p2`, `-p3`, `-gap`: 45 proposal rows. CX012-0251 is withdrawn (11.7.95), so 44
  are grouped.
- `child-b-older-items.tsv`: the 13 b:new rows plus the CX015-0538 residual. R-IDEA-22526 was withdrawn in v1.1.
- `child-b-newer-items-lead.tsv`: used to confirm that no item in MG-994..1224 covers these rows.
- `cluster-drafts/drafts-004.md` (truncated role answers: no overlap with any group here) and `drafts-007.md`
  (DRAFT-669F, DRAFT-671F, AM-1155-DISPATCH, linked from PG-20 and PG-04). drafts-005 and drafts-006 do not exist on
  review/discovery or on main.
- Lead requests of 2026-12-11: the E36 double count (PG-54) and the song_propose control (PG-55), both from controls-001.
- Update 2 (review/discovery 1099eb0d2): `cluster-drafts/drafts-008.md` (wave 025: DRAFT-APV-CLI -> PG-56, DRAFT-APV-GUI
  -> PG-57, the C22 b DRAFT-E15-EMIT -> PG-58) and the G-R8-10 shard2 long-path diagnosis (cand/g-r8-10-fix a9ca8b445:
  PG-59 deep-path archive export, PG-60 same error on both sides).

**Checked against:**
- `.autonomy/ledger.json` at origin/records/g-r8-7 9cfb4d2f1 (1218 items), plus specs/;
- the code on origin/main a0b5a15d6.

The main-code check result is given per group. Update 2 read every group's code path, so there is no unverified or
name-search-only group left:
- verified: the claim holds on main, with the file:line read;
- not-applicable: the claim cannot apply, with the reason;
- refuted: already done on main, with the file:line (none in this update; PG-02 was found covered in update 1 and stays
  an owner question for its residual).

## 1. Grouping rule (Codex 11.7.97)

- Two items go in one group only when their action, preconditions, artifact and acceptance all coincide.
- The subsystem column (`nav_label`) is for navigation only and is never a reason to merge.
- Each behaviour that can fail on its own gets its own AC row.
- Duplicate source keys and dissent are kept in every group.
- These stay separate items, each testable on its own:
  - sampler provenance: PG-04, which is AM-1155-DISPATCH;
  - call duration: R-IDEA-22627, with MG-677;
  - served-model enforcement: R-IDEA-21959, a separate MG-1155 clause.
- Every AC row has a passing fixture and a failing fixture. The failing fixture is a planted wrong behaviour, and the
  test must reject it.

## 2. Summary

60 groups:

| kind | groups | ids |
|---|---|---|
| owner design question | 3 | PG-01 provenance mark in exports; PG-02 CLI caller clearing locks; PG-49 role-scoped band data |
| product (child b) | 51 | PG-03..PG-48, PG-56..PG-60 |
| research-method note (RP-252) | 4 | PG-50..PG-53 |
| test addition / analysis fix | 2 | PG-54 E36 double count; PG-55 song_propose control |

**Main-code check (update 2):**

| status | groups |
|---|---|
| verified (file:line) | 55: all owner, test and product groups except PG-39 |
| not-applicable | 5: PG-39 (density is a whole notes-per-beat count 1..4 by design, catalog.cpp:183) and the 4 research notes (no product code) |
| refuted | 0 |

Update 2 moved the 13 unverified groups to 12 verified and 1 not-applicable (PG-39), and gave the 7 name-search groups
(PG-25, 26, 27, 29, 40, 48, 49) a file:line read; all 7 still hold.

**What changed when the claims were checked against main:**
- **PG-02 is already covered on main.** RP-179 C07-R3 (afc556e49):
  - a CLI caller clears a lock only with `--allow-lock-override`, and is recorded as `user:lock-override`;
  - a lock_change that also edits material is refused (`ws.service.lock_change_content`).
  - The only part left for the owner: a model that passes the flag still cannot be told apart from the person.
- **PG-22 is narrower than proposed.** `RandomStream::gaussian` and the Thomas/Ikeda/circle/standard-map engines
  already use portable_math (RP-179 C20). What is left is contour wave, phrase arc, expression arch, the catalog
  sequences and the math and spectral engines.
- **PG-13/PG-16: the readers missed an existing item.** MG-364 and MG-366 (pass) already implement read-set staleness,
  including harmony reads. But `synchronize` and `evaluateInvalidation` have no caller outside their own files, and
  the parallel-role merge uses footprint overlap only. So the likely fix is wiring, not a new check.
- **PG-10: a nearer item exists.** MG-703 `studio album motif-map` measures bible motifs against chance, but nothing
  measures links between songs of an album that has no bible.
- **PG-01: one source claim is outdated.** smf.cpp now writes a 0x01 text event, but only for an inexact key text
  (v3). There is still no provenance event.

- **PG-14/PG-15 premise conflict: resolved by reading the code.** Both claims hold, on different paths:
  - A direct commit on a moved branch is refused whole-head (service.cpp:527-529). That is PG-15.
  - A draft merge or promote can carry a stale harmonic context to main. MG-745's chord_fit_drop compares only parts
    present in both versions (merge_conflicts.cpp:233-270), so a bass added on the draft is never compared. That is
    PG-14 and PG-16.
  - The MG-745 check was missed in update 1. It narrows PG-16: interference on an existing part is already flagged.
- **Other update-2 findings:**
  - PG-11: studio auto album has no arm option, so arm B vs C is made outside the product. It may be not-applicable if
    the owner keeps arms in the E31 driver.
  - PG-12: the service refuses provider details on every change kind except agent_patch and approval
    (service.cpp:511-512), so an mgl_compile revision cannot hold a model label.
  - PG-34: validate runs only generator-free preview stages (preview.cpp:2).

**Source-key map** (every proposal row and b:new row, and the group it went to):

| source | group |
|---|---|
| CX012-0251 | withdrawn (11.7.95); two outcomes in read-method-row-outcomes.tsv |
| CX015-0484 | PG-03 |
| CX014-0270 | PG-02 |
| CX015-0539, P3-07, R-IDEA-22002 | PG-01 |
| CX015-0491, P3-10 | PG-04 (AM-1155-DISPATCH) |
| CX014-0274, CX014-0276 | PG-05 |
| CX015-0512 | PG-06 |
| CX015-0513 | PG-07, PG-08 |
| P3-01 | PG-09 |
| P3-02 | PG-10, PG-11 |
| P3-03 | PG-12 |
| P3-04 (CX016-0342) | PG-13 |
| P3-04 (CX016-0345) | PG-14 |
| P3-05 / P3-06 | PG-17 / PG-18 |
| P3-08 / P3-09 | PG-22 / PG-23 |
| G-01..G-06 | PG-24..PG-29 |
| G-07, G-08, G-09, G-11, G-12, G-15, G-18 | PG-30, PG-31, PG-32, PG-33, PG-34, PG-35, PG-36 |
| G-10 | PG-02 |
| G-13, G-14, G-16, G-17 | PG-50..PG-53 |
| G-19, G-20 | PG-15 |
| G-21, G-22 | PG-48, PG-49 |
| G-23, G-24 | PG-37, PG-38 |
| R-IDEA-20702 | PG-16 |
| R-IDEA-22537 | PG-19 |
| CX015-0538-residual | PG-20 |
| R-IDEA-22303 | PG-21 |
| R-IDEA-22415, 43202, 44002 | PG-39, PG-40, PG-41 |
| R-IDEA-20712, R-IDEA-22336 (duplicates) | PG-42 |
| R-IDEA-22500 | PG-43, PG-44, PG-45 (three behaviours) |
| R-IDEA-21204, R-IDEA-20707 | PG-46, PG-47 |
| R-IDEA-43600 | PG-48 |
| codex-wave-025:46 (DRAFT-APV-CLI) | PG-56 |
| codex-wave-025:43, :50 (DRAFT-APV-GUI) | PG-57 |
| codex-wave-025:53 (DRAFT-E15-EMIT, C22) | PG-58 |
| G-R8-10 shard2 long-path diagnosis | PG-59, PG-60 |

## 3. Owner design questions

### PG-01: An opt-in export setting writes an AI-involvement and provenance mark (models used, app version, revision token) into the exported SMF (text or copyright meta event) and MusicXML (identification/miscellaneous), and the export report lists it.

- Sources: CX015-0539; P3-07; codex-wave-010:244; R-IDEA-22002; CX013-0339 (existing child b, linked)
- Label: export
- Nearest: MG-830, MG-101, MG-102, MG-471 (all pass); coverage: new
- Main check (verified): src/midi/smf.cpp:357-400 writes meta 0x03 (title, track names), 0x59 (key), 0x2F and 0x01 only for an inexact key text (:387, v3); no provenance or 0x02 event. src/export/package.cpp:279 identification carries only <software>MidiGenesis VERSION</software>. Note: the source claim "smf.cpp writes no 0x01 event" is outdated (key text since v3).
- Notes and dissent: Owner design/legal question: C19 frames the omission as a design choice, Art. 50(2) applicability is open with no legal view; survival through DAW import untested. P3-07 dissent: extend the existing child CX013-0339 (copyright/credit fields) rather than a second item. AC are drafted only so the owner can see what a yes would mean.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | With the setting on, a song with a Claude-written part exports a .mid whose conductor track holds one text (0x01) or copyright (0x02) event naming AI involvement, provider/model label and revision token. | fixture song with one agent:composer revision carrying model label "claude-x" | planted exporter that writes the mark only into export_report.json |
| AC-2 | With the setting on, score.musicxml carries the same mark under identification/miscellaneous. | same fixture | mark written to MIDI only |
| AC-3 | With the setting off (default) the .mid and .musicxml bytes equal the current golden exports. | existing export goldens | exporter that always writes the mark |
| AC-4 | A song with no model-written revision is marked "no AI involvement" or not marked, per the owner's choice; never marked as AI. | user-only fixture song | exporter that marks every song as AI-made |
| AC-5 | The mark survives an SMF read-back by MidiGenesis's own reader (round trip keeps the event bytes). | export then import | reader that drops 0x01/0x02 events |

### PG-02: A script or model driving the CLI (studio, midigenesis_ws) cannot clear a lock as the person: refused, or recorded with its real actor; a lock_change cannot also edit the unlocked material in the same commit.

- Sources: CX014-0270; G-10; CX014-0269; CX008-0253
- Label: workspace locks
- Nearest: RP-179 C07-R3 chore (afc556e49, no MG id); MG-332, MG-662 (pass) dissent; coverage: covered (chore) + owner residual
- Main check (verified): include/midigenesis/workspace/service.h:38-48 Actor.nonInteractive/lockOverride, kLockOverrideAuthor "user:lock-override"; src/workspace/commands.cpp:233 hostActor(Cli) -> Actor::cli(); src/workspace/service.cpp:564-572 refuses ws.service.lock_override_required without --allow-lock-override, :592 ws.service.lock_change_content refuses a lock_change that edits material; :740 records author user:lock-override. Tests: tests/core_standalone/workspace_service_check.cpp, tests/cli/studio/edit/studio_edit_core_check.cpp.
- Notes and dissent: Both observables of G-10 and CX014-0270 are on main (the "fix planned after the pin", C07 L1144). Residual for the owner only: a caller that passes --allow-lock-override is recorded as "user:lock-override", so a model that passes the flag still cannot be told apart from the person. Dissent (reader batch b2, review-round15-systems.json L224): the CLI caller is the person by the documented MG-332/MG-662 design. Owner question: is the flag-plus-author record enough, or should a person-only confirmation be required? No AC drafted until the owner answers.

### PG-49: Role-scoped calibrated bands (bass, drums, lead) are offered beside whole-piece bands.

- Sources: G-21; G-22; CX008-0042; CX008-0020
- Label: style bands
- Nearest: MG-273, MG-661 (pass); coverage: partial
- Main check (verified): as PG-48: no per-role band set exists (metric_registry.h:185-206 StyleBandSet has bands by style and metric only).
- Notes and dissent: Needs calibration data per role (research/owner: which corpora); kept apart from PG-48 because it is a data decision, not a reporting rule.

## 4. Product groups (child b)

### PG-03: A musician starting a tool-using remote role task can choose a content scope "statistics only"; then song.notes is not offered (or returns no note events) and the privacy summary says so.

- Sources: CX015-0484; CX015-0481; CX015-0482; CX015-0488
- Label: AI privacy
- Nearest: MG-611, MG-660 (pass); coverage: new
- Main check (verified): src/orchestration/roles/role_tools.cpp:43-62 offers S("song.notes") to every role; include/midigenesis/ai/privacy.h:18-28 PrivacyPolicy has shareTitle, shareTrackNames, size limits, secrets, personalTerms, allowRawMedia; no content-scope field.
- Notes and dissent: CX015-0481/0482/0488 point to this proposal unchanged; post-pin C10.json 2021-2200 unverified by the reader.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | With scope statistics-only, the tool list sent to the provider has no song.notes entry. | mock provider records the offered tool list | implementation that hides the tool in the UI only |
| AC-2 | With scope statistics-only, a song.notes call that reaches the tool loop returns a refusal with no note events. | scripted mock calling song.notes | tool returning notes with a redacted title |
| AC-3 | The privacy summary shown before sending states the scope. | summary text golden | summary unchanged |
| AC-4 | Literal-notes scope (default) offers song.notes as today; existing goldens unchanged. | current role tool goldens | scope default flipped |

### PG-04: Per provider call, persist the resolved sampler values actually sent (temperature, top_p, top_k, max tokens, or not_sent) and the local runtime identity (weights sha256 or server-reported hash, runtime name and version, else unavailable).

- Sources: CX015-0491; P3-10; CX013-0338; codex-wave-009:480 (kept b); R-IDEA-20900; R-IDEA-22063
- Label: AI audit
- Nearest: MG-1155 (pending) via AM-1155-DISPATCH (cluster-drafts/drafts-007.md); MG-657, MG-677 (pass); coverage: partial (amendment drafted)
- Main check (verified): src/qt/llm.cpp:459-481 builds the body with temperature and top_p; :560 uses cfg_.temperature/topP; no file under src/ai (audit.cpp included) mentions temperature or top_p, so the audit does not record them.
- Notes and dissent: Not a new draft: same persisted values and stage as AM-1155-DISPATCH, whose AC (read an old attempt back after defaults change, each field checked, missing = unavailable) already covers CX015-0491 and P3-10. Kept apart as separate, individually testable items (Codex 11.7.97): call duration R-IDEA-22627 stays with MG-677 (a(i)); served-model enforcement R-IDEA-21959 stays a separate MG-1155 clause. Dissent: research may hold this as a historical-record concession for the paper.

### PG-05: A scripted notation-reader import of the package score.musicxml (owner tool outside CTest, like MG-865) compares read-back tempo map, keys, chord notes and durations with export_report.json; every difference is a listed drop or a reported reader loss.

- Sources: CX014-0274; CX014-0276
- Label: export
- Nearest: MG-1090, MG-648, MG-774, MG-865 (MG-648/774/865 pass, MG-1090 pending); coverage: new
- Main check (verified): No MusicXML reader exists under src/ (no musicxml import/parse file); MG-774 dropped MusicXML re-import on purpose; package.cpp lists drops (chord_duration :334, duplicate_pitch :349, percussion_track :286, velocities :320).
- Notes and dissent: Dissent: the paper calls reader fidelity future work (C08 L945), which may be a research-method experiment; the DAW lane (MG-1088..1091) may absorb it as a notation-host row.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | The runner reads score.musicxml with a named third-party reader and writes a comparison JSON with one row per tempo, key, chord note and duration. | package exported from a dev fixture with a tempo change and unequal chord durations | runner that compares the export with itself |
| AC-2 | Every difference row is classed listed_drop (matches an export_report drop) or reader_loss; an unclassed difference fails. | same fixture | planted export that silently shifts one note duration |
| AC-3 | The runner is an owner tool outside CTest and never runs in the gate. | CMake script check | runner registered as a CTest test |

### PG-06: The chebyshev and sweep rankers never place a candidate above another candidate that weakly dominates it.

- Sources: CX015-0512
- Label: ranking
- Nearest: MG-647 (pass); E11 run MG-782; coverage: new
- Main check (verified): src/analysis/ranking.cpp:398-408 chebyshevScore = max over k of w_k/sum(w) * (1 - resolved_k), no augmentation term; :438-448 chebyshevOrder ties break by resolved-objective count then id. Hand check: A=(0.5,0.9), B=(0.5,0.5), equal weights -> both 0.25, same count, B<A by id -> B first although A weakly dominates B.
- Notes and dissent: Dissent: spec and code read only, not run; effect on real pools unknown (ties rare with continuous metrics, common with banded objectives scoring exactly 1). Could be an E11 (MG-782) note instead of a new item.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Pool A=(0.5,0.9), B=(0.5,0.5), equal weights, ids B<A: --ranker chebyshev ranks A first. | two-candidate planted pool | current tie-break (count, then id) |
| AC-2 | Same pool: every sweep weight vector orders A ahead of B, and the sweep winner is A. | same pool, sweep-steps 4 | sweep using the current chebyshevOrder |
| AC-3 | A pool with no dominance relation keeps its current order (goldens of MG-647 unchanged). | MG-647 fixtures | augmentation weight large enough to reorder non-dominated candidates |

### PG-07: The ranking diversity archive is tested on a planted set of near-copies (transposition, jitter, re-voicing) and musically distinct candidates with nearly equal objective vectors, with per-class keep/drop rates, and its explanation states when two candidates were merged only because their objective vectors are close.

- Sources: CX015-0513
- Label: ranking
- Nearest: MG-274 (pass); coverage: new
- Main check (verified): src/analysis/ranking.cpp:222-236: the archive admits a candidate when its objective-vector distance to every archived one is >= archiveMinDistance; no musical similarity enters.
- Notes and dissent: Split from PG-08 (Codex 11.7.97: different action and artifact). Dissent: "musically distinct" is defined by construction, not by listening; may be read as research validation rather than a product change. MG-274 US4 scenario 2 already says equal objective vectors keep at most one.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A melody and its inversion with equal objective vectors are both reported, and the explanation names objective-vector closeness as the merge reason when one is dropped. | planted pair | archive explanation that omits the reason |
| AC-2 | A transposed copy with an equal objective vector is reported as a near-copy drop. | planted pair | filter that keeps both silently |

### PG-08: The discovery-lab semantic near-duplicate filter (shortlist) is tested on the same planted classes and reports per-class keep/drop rates.

- Sources: CX015-0513
- Label: discovery lab
- Nearest: MG-253, MG-255 (pass); MG-792 calibrates only the album detector; coverage: new
- Main check (verified): src/generators/discovery_lab.cpp:399-411 skips a shortlist candidate when semanticDistance to a chosen one is < kNearDuplicateDistance 0.20 (include/midigenesis/generators/semantic_diversity.h:21); the distance is a shingle Jaccard (src/generators/semantic_diversity.cpp:78-88); no planted-class report exists.
- Notes and dissent: Same source row as PG-07; kept apart because the action (lab shortlist) and artifact differ.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | On the planted set, the shortlist report gives keep/drop counts per class (near-copy, distinct). | planted set shared with PG-07 | report with one total only |
| AC-2 | Near-copies by transposition are dropped and the inversion pair is kept, or the report states the failure. | same set | threshold that drops everything |

### PG-09: Every MG-264 cross-track groove descriptor is reported with a seeded shuffled-pairing baseline and a style reference value where one exists.

- Sources: P3-01; CX015-0522
- Label: analysis metrics
- Nearest: MG-264 (pass); coverage: partial
- Main check (verified): src/analysis/metric_groove.cpp:29 sets baseline=false; :52 groove.kick_bass_alignment has no shuffled baseline; style ranges exist in metric_style.cpp:45-47 but are not reported beside the value.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | analyze --json gives value, shuffled_baseline and reference fields for groove.kick_bass_alignment. | dev fixture with kick and bass | value only |
| AC-2 | The shuffled baseline is reproducible for a fixed seed and differs from the value on a locked-groove fixture. | four-on-the-floor fixture | baseline equal to the value by construction |

### PG-10: A studio command reports the held-out cross-track motif link rate of an album over all-voice fingerprints with its chance baseline, for albums with or without a bible.

- Sources: P3-02; CX015-0531; codex-wave-010:236
- Label: album
- Nearest: MG-788 (E31); MG-703 album motif-map (pass, bible motifs only); coverage: partial
- Main check (verified): src/cli/studio has album arc, duplicates, export, motifs (MG-703 motif-map: bible motifs only, with chance), relations, sequence; no links command, so an independent-songs album without a bible has no link measure.
- Notes and dissent: Split from PG-11 (two behaviours in P3-02). MG-703 found by this pass as a nearer item than MG-788.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | On a planted 3-song album sharing one motif in an inner voice, the command reports a link rate above its chance baseline. | planted album | command reading the top line only |
| AC-2 | On a planted album with no shared material the rate is within the chance interval. | planted unrelated songs | rate computed against the bible only |

### PG-11: auto album's shared-bible arm passes the bible to each independently realised song, so arm B and arm C outputs differ.

- Sources: P3-02; CX015-0531; codex-wave-010:236
- Label: album
- Nearest: MG-788 (E31); MG-1136..1138 fix only the E31 log and summary; coverage: partial
- Main check (verified): studio auto album has no arm option (src/cli/studio/studio_auto.cpp:6 usage; the arm enum at :700 belongs to auto run); the bible is read only by the album guard (src/composer/autonomous_album.cpp:237). A shared-bible-independent-songs arm exists in no product command, so arm B vs C is produced outside the product (E31 driver). Possible not-applicable if the owner keeps arms in the experiment driver.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | With the same seeds, arm B and arm C song hashes differ on a planted brief. | planted brief, 2 songs | arm B ignoring the bible |
| AC-2 | Arm B's per-song request records name the bible id. | mock provider log | bible passed only to the first song |

### PG-12: A revision compiled from a plan whose audit row names a model stores that model label and the plan's audit id.

- Sources: P3-03; CX015-0537; codex-wave-010:242
- Label: workspace history
- Nearest: MG-471 (pass); MG-378 provider/model label on agent actors; coverage: partial
- Main check (verified): src/workspace/service.cpp:511-512 refuses provider details for any change kind other than agent_patch and approval; MglCompile commits (src/workspace/plan_bridge.cpp:99-105) carry none, so a compile from a model-written plan cannot hold the model label.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Compiling a mock-Claude-written MGL plan yields a revision whose history JSON shows the model label and audit id. | mock provider plan + compile | revision with actor and change kind only |
| AC-2 | A plan typed by the person compiles to a revision with no model label. | user plan | label copied from the last provider used |

### PG-13: When parallel role results are merged, a result whose harmonic context (chord bars, key, form) changed since its base is reported as a context-stale conflict naming the changed bars.

- Sources: P3-04; CX016-0342; CX011-0582
- Label: parallel roles
- Nearest: MG-373 (pass); MG-364/MG-366 read-set invalidation library (pass); coverage: partial
- Main check (verified): src/orchestration/parallel_roles.cpp:167-289 conflicts only on footprint overlap (cells). MG-364 (src/orchestration/dependency_invalidation.cpp:105-135, harmony in the default read set of bass/rhythm/motif tasks) and MG-366 edit_sync.cpp implement read-set staleness, but synchronize/evaluateInvalidation have no caller outside their own files.
- Notes and dissent: Readers p3d, p3g; one proposal answered two asks (redteam-C04:983, redteam-C07:186); split into PG-13 and PG-14 by artifact. This pass found MG-364 the readers did not cite: the likely change is wiring, not a new check.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Two parallel tasks: one rewrites chords in bars 5-8, the other writes a melody for bars 5-8 against the old chords: the run report lists a context-stale conflict naming bars 5-8. | planted two-task run with a mock provider | footprint-only merge (today) |
| AC-2 | Two parallel tasks on disjoint bars and unrelated harmony merge with no conflict. | planted disjoint run | flagging every pair |

### PG-14: A proposal records the base revision of the context it read (chord track, key, form); at commit a context-stale proposal is flagged or refused with the changed bars named.

- Sources: P3-04; CX016-0345
- Label: workspace commit
- Nearest: MG-816 (pass, E60 textual overlap only); MG-364 (pass); MG-745 semantic merge check (pass); coverage: partial
- Main check (verified): Premise resolved: a direct commit on a moved branch is refused whole-head (src/workspace/service.cpp:527-529 ws.service.stale; CLI studio_core.cpp:1003-1006, studio_proposals.cpp:96). A stale-context proposal reaches main silently only through a draft merge or promote, where the MG-745 semantic check (src/workspace/merge_conflicts.cpp:233-270, run at merge_action.cpp:46) compares chord-tone share only for parts present by name in both versions, so a newly added bass written against old chords is not compared. Nearest adds MG-745.
- Notes and dissent: Premise conflict with PG-15 resolved by reading the code: both hold, on different paths (direct commit refused whole-head; draft merge/promote admits the stale context unless MG-745 chord_fit_drop fires).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Bass proposal based on rev 3, chords rewritten in rev 4: the commit carries a context-stale finding naming the changed bars (or is refused). | planted workspace | silent commit |
| AC-2 | Bass proposal based on rev 3, rev 4 renamed another track only: commit has no finding. | planted workspace | flag on any head move |

### PG-15: A proposal whose base revision is stale is accepted only if its declared scope and read set are disjoint from the intervening changes and the MG-745 semantic check passes on the new head; otherwise refused with the conflicting bars/tracks named (option beside whole-head refusal).

- Sources: G-19; G-20; CX008-0253; CX014-0268; CX008-0097
- Label: workspace commit
- Nearest: MG-508, MG-655, MG-654, MG-1059, MG-745, MG-364; coverage: partial
- Main check (verified): Whole-head refusal confirmed: src/workspace/service.cpp:527-529 refuses any change whose base token is not the branch head; no dependency-scoped option exists. MG-364 read sets (src/orchestration/dependency_invalidation.cpp:105-135) are not consulted there.
- Notes and dissent: G-19 and G-20 ask the same behaviour (same action, artifact and acceptance); G-20 adds the semantic check as its own AC row.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Bass bars 9-16 based on rev 3, rev 4 changed only drums bars 1-8: accepted with a semantic_check field. | planted workspace | whole-head refusal (false refusal) |
| AC-2 | Same base, rev 4 changed chords under bars 9-16: refused with the chord bars named. | planted workspace | scope-only check (silent semantic clash) |
| AC-3 | Disjoint scope but the MG-745 check finds a register collision on the new head: refused with that finding. | planted collision | semantic check skipped |

### PG-16: Promoting a draft branch onto a main the person edited meanwhile flags harmonic interference (bass written against chords that changed on main) for review.

- Sources: R-IDEA-20702
- Label: drafts
- Nearest: MG-654, MG-834 (pass); MG-364; MG-745 semantic merge check (pass); coverage: new (b:new, child-b-older)
- Main check (verified): Narrowed: promote runs the MG-745 semantic check (src/workspace/merge_action.cpp:46; merge_conflicts.cpp:233-270): chord_fit_drop fires when a part present in both versions loses more than 0.10 chord-tone share, so interference on an existing bass is flagged (accept_semantic required). Residual: a part added on the draft (absent from main) is never compared (merge_conflicts.cpp:245-250 matches parts by name in both), and MG-364 staleness is not called.
- Notes and dissent: Dissent (child-b-older): MG-834 covers item-level survival, not harmonic interference.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Draft writes bass against chords C-F; main changes those bars to Am-Dm; promote reports harmonic interference on those bars. | planted draft and main | promotion that merges because items are disjoint |
| AC-2 | Draft bass on bars whose chords did not change on main promotes with no finding. | planted | flag every promotion |

### PG-17: studio screen gains an all-voice, rhythm-invariant mode built from the MG-687/MG-743 detector library, reported per representation.

- Sources: P3-05; CX015-0537
- Label: reference screen
- Nearest: MG-669, MG-687, MG-743 (pass); coverage: partial
- Main check (verified): src/analysis/originality_screen.cpp:22-31 screens the top line only; :111 overlap = shared n-grams / n-grams of the reference line.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A reference melody placed in a pad's middle voice is flagged in the new mode. | MG-675 inner-voice transform of a dev reference | top-line screen (clear today) |
| AC-2 | A re-rhythmed copy is flagged in the rhythm-invariant representation and the report names that representation. | MG-675 re-rhythm transform | one combined score with no representation |
| AC-3 | An unrelated reference stays clear in every representation. | unrelated dev reference | mode that flags everything |

### PG-18: The screen report adds an optional commonness-weighted overlap (n-gram weights from a declared background corpus) beside the unweighted share.

- Sources: P3-06; CX015-0537
- Label: reference screen
- Nearest: MG-669 (pass); coverage: new
- Main check (verified): src/analysis/originality_screen.cpp:111 rule is unweighted.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A commonplace scale run scores lower weighted than unweighted. | declared synthetic background corpus | weights all 1 |
| AC-2 | A short distinctive quote scores higher weighted than unweighted. | same corpus | weights inverted |
| AC-3 | With no background corpus declared the weighted field is absent and the report says why. | no corpus | weighted value silently equal to unweighted |

### PG-19: A short exact quote from a long reference is flagged by an absolute shared-run rule, not only by the share of the reference's n-grams.

- Sources: R-IDEA-22537
- Label: reference screen
- Nearest: MG-669, MG-743 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): originality_screen.cpp:111 normalises by the reference line, so two bars of a long tune stay under 0.35; MG-743 containment is not called by the screen.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Two exact bars of a 64-bar reference are flagged with the shared-run length. | synthetic long reference | share-only rule (unflagged today) |
| AC-2 | A shared run below the rule's length is not flagged. | one-beat overlap | flag any shared n-gram |

### PG-20: For each match the screen report locates the shared passage (bars or n-gram span) in the candidate and the reference.

- Sources: CX015-0538-residual
- Label: reference screen
- Nearest: MG-669, MG-743, MG-746 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): originality_screen.cpp reports per-source track-level overlap only; no span field.
- Notes and dissent: Linked to DRAFT-669F (drafts-007) which covers the label swap; this group covers location only.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A candidate quoting reference bars 9-10 at its bars 17-18 reports both spans. | planted quote | track-level overlap only |
| AC-2 | Two sources with equal scores are attributed to the right spans (swapped-label control, see DRAFT-669F). | two planted sources | span copied from the first source |

### PG-21: The diversity search screens candidates against the project's approved reference set and flags or excludes near-copies.

- Sources: R-IDEA-22303; C19.json:591-1080 L1010 (p3 partial)
- Label: diversity search
- Nearest: MG-279, MG-669 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): src/evolution/diversity_search.cpp:219 calls analysis::analyzeBatchDiversity(batch, {}) with an empty reference list.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | With one approved reference in the project, a candidate that near-copies it is flagged in the search result. | dev reference + planted copy candidate | empty reference list (today) |
| AC-2 | With no approved references, results equal the current goldens. | existing fixtures | search refusing to run without references |

### PG-22: Remaining generator trig/log/sqrt calls (contour wave, phrase arc, expression arch, catalog sequences, math and spectral engines) go through core/portable_math so cross-platform census hashes stay identical.

- Sources: P3-08; CX015-0544; codex-wave-010:249
- Label: determinism
- Nearest: MG-985 (pass); RP-179 C20 portable_math (chore); coverage: partial (scope narrowed)
- Main check (verified): Already portable on main: RandomStream::gaussian (src/core/random.cpp:65-70 pmath::boxMuller) and the Thomas/Ikeda/circle/standard-map engines (src/generators/engines/dynamical_systems.cpp:49-79 pmath). Still std::: src/generators/melody.cpp:47 (contour wave), rhythm_arrangement.cpp:677 (phrase arc), orchestration/specialists/expression_specialist.cpp:168, generators/catalog.cpp:157,847,852, engines/math_engines.cpp:397-398, engines/spectral_mappings.cpp:27,48.
- Notes and dissent: The source proposal named gaussian and the chaotic maps, which are already fixed; the residual is the list above.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | No std::sin/cos/log/sqrt call remains in src/generators and src/orchestration/specialists (a repo check lists any). | grep-based governance check | one remaining std::sin |
| AC-2 | X1 census hashes and an X8 contour_wave census are identical on Windows, Linux and macOS CI. | CI census job | platform-dependent last-ulp difference |

### PG-23: mg_evidence release check requires a licence class on every release-manifest entry (code/MIT, model output/provider terms, SoundFont render/SoundFont licence) and the README lists the classes.

- Sources: P3-09; CX015-0543; codex-wave-010:247
- Label: release
- Nearest: MG-955 (pass); MG-299, MG-353; coverage: partial
- Main check (verified): tools/evidence/release.cpp (989 lines) has no licence field; "classes" there are exit classes only.
- Notes and dissent: Archival deposit (same source row) is a publication decision left to the owner.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | release check names the class per file. | dev manifest with three entry kinds | manifest without a class column |
| AC-2 | An entry with no class is refused with a named code. | planted entry | check that warns only |
| AC-3 | The README section lists every class. | README fixture | README missing one class |

### PG-24: evaluate_metrics reports onset-count melody chord-tone ratio (all melody notes, chord sounding at onset).

- Sources: G-01; CX015-0218
- Label: analysis metrics
- Nearest: MG-260 (pass); coverage: partial
- Main check (verified): registry has harmony.chord_tone_ratio (on-beat, all tracks), song.melody_chord_tone_time (duration), song.melody_strong_beat_chord_tones; no onset-count melody variant.
- Notes and dissent: Gap reader: record-type source (README rule 11.7.90); the owner decides whether a literature metric gap is an ask.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | metrics_catalog lists the metric with its definition and the literature source. | catalog golden | metric missing |
| AC-2 | evaluate_metrics gives the expected value on a planted fixture. | melody with 3 of 4 onsets on chord tones -> 0.75 | duration-weighted value |

### PG-25: evaluate_metrics reports melodic anchoring index (share of structural melody notes on chord tones).

- Sources: G-02; CX015-0218
- Label: analysis metrics
- Nearest: none; coverage: new
- Main check (verified): harmonic family registers chord_tone_duration, accented_nct_resolution, change_rate, common_tone_retention, progression_entropy, cadence_coverage (src/analysis/metric_harmonic.cpp:100-120); built-in harmony.chord_tone_ratio (src/analysis/analysis.cpp:173); song.melody_chord_tone_time and song.melody_strong_beat_chord_tones (metric_relations_data.cpp:274-275); none is a structural-note anchoring index.
- Notes and dissent: Gap reader: record-type source (README rule 11.7.90); the owner decides whether a literature metric gap is an ask.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | metrics_catalog lists the metric with its definition and the literature source. | catalog golden | metric missing |
| AC-2 | evaluate_metrics gives the expected value on a planted fixture. | planted melody with known structural notes | all-note ratio |

### PG-26: evaluate_metrics reports structureness indicator SI (short/mid/long) over the self-similarity matrix.

- Sources: G-03; CX015-0218
- Label: analysis metrics
- Nearest: MG-266 (pass); coverage: partial
- Main check (verified): form family registers self_similarity_mean, repeated_block_coverage, section_contrast, motif_recurrence, boundary_novelty, phrase_length_entropy (src/analysis/metric_form.cpp:114-132); no scape-plot structureness indicator.
- Notes and dissent: Gap reader: record-type source (README rule 11.7.90); the owner decides whether a literature metric gap is an ask.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | metrics_catalog lists the metric with its definition and the literature source. | catalog golden | metric missing |
| AC-2 | evaluate_metrics gives the expected value on a planted fixture. | AABA planted form vs shuffled bars: SI higher for AABA | repeated block coverage reused |

### PG-27: evaluate_metrics reports symbolic cross-track beat synchronisation and dispersion (CBS/CBD).

- Sources: G-04; CX015-0218
- Label: analysis metrics
- Nearest: MG-264 (pass); coverage: partial
- Main check (verified): groove family registers kick_bass_alignment, complementary_coverage, accent_agreement, onset_collision_density, timing_deviation (src/analysis/metric_groove.cpp:52-68); no beat-synchronisation or dispersion metric.
- Notes and dissent: Gap reader: record-type source (README rule 11.7.90); the owner decides whether a literature metric gap is an ask.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | metrics_catalog lists the metric with its definition and the literature source. | catalog golden | metric missing |
| AC-2 | evaluate_metrics gives the expected value on a planted fixture. | two tracks on the same beats -> CBS 1 | kick-bass alignment reused |

### PG-28: evaluate_metrics reports measured swing ratio (long/short eighth duration ratio) of notes.

- Sources: G-05; CX015-0218
- Label: analysis metrics
- Nearest: MG-039, MG-232 (pass); coverage: partial
- Main check (verified): src/analysis/metric_rhythm.cpp:21 reads the declared metadata "analysis.swing"; nothing measures the notes.
- Notes and dissent: Gap reader: record-type source (README rule 11.7.90); the owner decides whether a literature metric gap is an ask.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | metrics_catalog lists the metric with its definition and the literature source. | catalog golden | metric missing |
| AC-2 | evaluate_metrics gives the expected value on a planted fixture. | export swung at 0.66 -> measured ratio near 2:1 within tolerance | value read from metadata |

### PG-29: evaluate_metrics reports share of sections exactly repeating the previous section.

- Sources: G-06; CX015-0218
- Label: analysis metrics
- Nearest: MG-266 (pass); coverage: partial
- Main check (verified): form family (src/analysis/metric_form.cpp:114-132) has repeated_block_coverage and section_contrast but no share of sections repeating the previous one.
- Notes and dissent: Gap reader: record-type source (README rule 11.7.90); the owner decides whether a literature metric gap is an ask.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | metrics_catalog lists the metric with its definition and the literature source. | catalog golden | metric missing |
| AC-2 | evaluate_metrics gives the expected value on a planted fixture. | AAB form -> 0.5 of transitions | any-earlier-section repeat counted |

### PG-30: Optional grammar-constrained decoding of MGL for the local model where the backend supports it (grammar generated from MG-724), announced and off by default; the run record states on/off.

- Sources: G-07; CX012-0255
- Label: local model
- Nearest: MG-173, MG-724 (pass); coverage: partial
- Main check (verified): src/qt/llm.cpp:497-498 sends response_format json_schema only; no grammar field.
- Notes and dissent: Gap reader dissent as PG-24.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | With the option on and a mock backend that advertises grammar support, the request carries the generated MGL grammar and the run record says constrained=on. | mock backend | grammar sent without the record |
| AC-2 | With the option off (default) request bytes equal current goldens. | existing payload goldens | grammar always sent |
| AC-3 | A backend without support gets no grammar and the run announces it (no silent switch). | mock without support | silent drop |

### PG-31: The redacted run/cell record keeps the full diagnostic list of every turn (first and each repair).

- Sources: G-08
- Label: run records
- Nearest: MG-739 (pass); coverage: partial
- Main check (verified): In the full-song workflow the repair loop overwrites the issue list each turn (src/orchestration/full_song_workflow.cpp:385-416: issues cleared at :414 and refilled from the last check) and the report keeps only the repair_turns count (:230, :500).
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | An X8-style cell that needed one repair turn records diagnostics for turn 1 and turn 2. | mock provider: invalid then valid plan | final-turn errors only |

### PG-32: The revision gate and ranking may use an optional novelty/surprise guard, reported beside band deviation for each kept candidate.

- Sources: G-09
- Label: autonomy loop
- Nearest: MG-764 (pass); development.novelty_ratio metric exists; coverage: partial
- Main check (verified): The loop keeps candidates by betterLexicographic (src/orchestration/autonomy/autonomy_loop.cpp:311-314: satisfied hard constraints, then failed distance); no novelty term anywhere in src/orchestration/autonomy or studio_auto.cpp.
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | studio auto result lists a novelty value per kept candidate and whether it decided selection. | planted pool with one novel candidate of equal constraint satisfaction | band-centred selection with no novelty value |

### PG-33: The anytime record counts per iteration the candidates refused for regressing a previously satisfied constraint.

- Sources: G-11
- Label: autonomy loop
- Nearest: MG-761, MG-758 (pass); coverage: partial
- Main check (verified): no "regress" in src/analysis/auto_trace.cpp or src/orchestration/autonomy/*.cpp
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | studio auto curve shows regressions_refused for the iteration where the MG-758 re-check refused a regressing repair. | mock provider returning one regressing repair | curve without the count |

### PG-34: mgl validate and plan lint run engine preconditions (and patch-overlap checks), so ok:true implies compile succeeds.

- Sources: G-12
- Label: MGL validation
- Nearest: MG-831 (pass); coverage: partial
- Main check (verified): mgl validate returns checkPlan (src/cli/studio/studio_mgl.cpp:253), which runs previewCompile (src/mgl/editor.cpp:331-341); the preview runs only generator-free compiler stages (src/mgl/preview.cpp:2), so engine failures (src/mgl/compiler.cpp:421 mgl.compile.engine_failed) appear only at compile.
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | The X8 P019-style plan that validates today and fails at compile is refused by validate with the same code. | P019-style dev plan | validate ok:true |
| AC-2 | A valid plan stays ok:true and compiles. | dev plan | precondition false positive |

### PG-35: A role-task schedule assigns each concurrent role a declared track/bar scope and merge order before work starts and refuses overlapping assignments before any provider call.

- Sources: G-15
- Label: role tasks
- Nearest: MG-655 (pass); coverage: partial
- Main check (verified): Before work, parallel roles refuse only duplicate keys and plan-dependent tasks (src/orchestration/parallel_roles.cpp:183-193; TaskGraph::independent is graph reachability, task_dag.cpp:243-247); scope overlap is found only after the provider work returns (parallel_roles.cpp:264-282).
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Two roles assigned the chorus melody bars are refused before any provider call. | mock provider counting calls (0 expected) | refusal after the paid call |
| AC-2 | Disjoint assignments run and the plan card lists scope and merge position. | two disjoint roles | no merge order shown |

### PG-36: studio budget show lists billed tokens/cost of proposals refused as stale or locked, per session.

- Sources: G-18
- Label: spend
- Nearest: MG-833 (pass); coverage: partial
- Main check (verified): Spend accounting counts cap hits and sends refused before sending (include/midigenesis/ai/budget.h:177-196); no field links a billed request to the later workspace refusal of its proposal, and there is no studio budget show command.
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A mock-billed proposal refused as ws.service.stale appears as a refused-proposal cost line. | mock provider with usage | cost merged into the session total only |

### PG-37: The lab/candidate output flags a sampled parameter value that yields the same fingerprint as the default.

- Sources: G-23
- Label: discovery lab
- Nearest: MG-653 (pass); coverage: partial
- Main check (verified): The lab stores one fingerprint per candidate (src/generators/discovery_lab.cpp:352, :480) and compares it only with its own re-run (:356); no comparison with the default-parameter fingerprint.
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | ambient_pulse energy 0.6998 vs 0.7 sharing fingerprint f9413db5 is flagged no_effect. | c03 replay fixture | no flag |

### PG-38: generator describe and the lab report mark strategies whose output ignores the seed (seed_sensitive=false).

- Sources: G-24
- Label: generator catalog
- Nearest: MG-253 (pass); coverage: partial
- Main check (verified): seed_sensitive exists only in the auto census (src/analysis/auto_trace.cpp:163); the generator_describe schema (src/mcp/tools/generator_tools.cpp:55) has no such field.
- Notes and dissent: Gap reader dissent as PG-24 (record-type source).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | catalan_contour shows seed_sensitive=false; a seeded strategy shows true. | two strategies, seeds 1 and 2 | field always true |

### PG-39: Generator density 0.4 and 0.6 on the same song and seed give outputs that differ in note count in the direction of the setting.

- Sources: R-IDEA-22415
- Label: generator parameters
- Nearest: MG-653 (pass; warns instead of truncating); coverage: new (b:new, child-b-older)
- Main check (not-applicable): density on the catalog strategies is a whole notes-per-beat count, range 1..4, fraction rounded down by design (src/generators/catalog.cpp:183, used as int at :248); 0.4 and 0.6 are below the range, so "outputs differ" is not a valid acceptance. MG-653 warns. Dissent kept: if another fractional density exists, reopen.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Note count at 0.6 exceeds note count at 0.4 for each density-taking strategy. | dev song, fixed seed | byte-identical outputs (X3 truncation) |

### PG-40: analyze/critique on a lead reports bar-copy share, longest exact repeat in bars and max consecutive bar copies, with a looping finding.

- Sources: R-IDEA-43202
- Label: analysis
- Nearest: MG-082, MG-671 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): interval.longest_repeat (src/analysis/metric_interval.cpp:148) counts repeated interval figures, not bars; the form family (metric_form.cpp:114-132) has no bar-copy share or consecutive bar copies.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | An 8-bar lead where every bar copies the previous reports bar-copy share 7/8 and a looping finding. | planted lead | interval repeat only |
| AC-2 | A through-composed lead reports no looping finding. | planted lead | finding on any repeat |

### PG-41: A lab cycle with a semitone range band prints raw semitones beside the normalised band and values.

- Sources: R-IDEA-44002
- Label: discovery lab
- Nearest: MG-255 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): The lab report prints bands on the normalized scale only (src/generators/discovery_lab.cpp:514-516); pitch.range_semitones is normalized as raw/60 (src/analysis/metric_pitch.cpp:95), and the raw value is not printed.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | c04-style report shows "18 semitones" beside 0.375. | replayed c04 report | normalised values only |

### PG-42: MusicXML export writes dynamics marks derived from note velocities.

- Sources: R-IDEA-20712; R-IDEA-22336
- Label: export
- Nearest: MG-102, MG-648 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): src/export/package.cpp:319-320 records the velocity drop ("no dynamics markings exported").

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A song with pp..ff velocities exports <dynamics> elements at the changes. | planted velocity ramp | drop report only |
| AC-2 | Constant velocity exports one dynamics mark or none, per the documented rule. | flat fixture | mark on every note |

### PG-43: MusicXML export keeps each chord member's own duration (voices) instead of notating the onset group at its longest length.

- Sources: R-IDEA-22500 (durations)
- Label: export
- Nearest: MG-648, MG-102 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): package.cpp:334 drop("chord_duration", "changed", ...).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A chord with a half and a quarter note exports two voices with their own durations and no chord_duration drop. | planted chord | longest-length notation |

### PG-44: MusicXML export keeps doubled pitches (two parts or voices) instead of dropping the second note.

- Sources: R-IDEA-22500 (duplicate pitches)
- Label: export
- Nearest: MG-648 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): package.cpp:349 drop("duplicate_pitch", "dropped", ...).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Two tracks doubling C4 export both notes. | planted doubling | duplicate dropped |

### PG-45: MusicXML export writes a percussion part for drum and percussion tracks.

- Sources: R-IDEA-22500 (percussion)
- Label: export
- Nearest: MG-648, MG-102 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): package.cpp:284-286 drop("percussion_track", "dropped", ...).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A drum track exports an unpitched percussion part that validates against the MusicXML 4.0 XSD. | planted kick/snare track | percussion_track drop |

### PG-46: The within-song theme check verifies that notes tagged with the theme realise its intervals, and flags sections whose tagged notes do not.

- Sources: R-IDEA-21204
- Label: analysis
- Nearest: MG-615, MG-617 (pass); coverage: new (b:new, child-b-older)
- Main check (verified): src/analysis/analysis.cpp:476-494 longform.theme_recurrence counts sections with any note tagged by the motif; intervals are not compared.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A section whose tagged notes were re-pitched off the theme intervals is flagged and recurrence falls. | planted song | tag-presence count unchanged |

### PG-47: Renaming one track or section in an MGL plan (no other change) and recompiling with the same seed leaves every realised note unchanged.

- Sources: R-IDEA-20707
- Label: MGL compiler
- Nearest: MG-157 (pass); MG-318/409 ids only; coverage: new (b:new, child-b-older)
- Main check (verified): src/mgl/compiler.cpp:415,458,462 substreams are keyed by track and section names ("mgl/" + at.name + "/" + sec.name).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Rename track "lead" to "melody": canonical MIDI bytes of all cells identical. | dev plan, fixed seed | name-keyed substreams (today) |
| AC-2 | A real edit of one cell changes only that cell. | dev plan | global reseed |

### PG-48: When a whole-piece calibrated band is applied to a single-role target (bass, drums or lead), the lab and diagnose output state the band's scope and warn.

- Sources: G-21; G-22; R-IDEA-43600; CX008-0042; CX008-0020
- Label: style bands
- Nearest: MG-273, MG-661, MG-627 (pass); coverage: partial
- Main check (verified): StyleBand holds style and metric only, no role or scope field (include/midigenesis/analysis/metric_registry.h:190-195); the lab applies "calibrated:<style>" bands (src/generators/discovery_lab.cpp:150) to a one-track role candidate (:509) with no scope warning.
- Notes and dissent: Three source rows ask the same action and acceptance for different roles, so one group with one AC row per role (11.7.97).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A bass-only brief with calibrated:common_practice chord_tone_ratio prints scope=whole_piece and a warning. | c02-style replay | silent run |
| AC-2 | A drums-only brief with calibrated:electronic syncopation prints the same scope warning. | c03-style replay | warning for bass only |
| AC-3 | A lead brief with calibrated:pop_rock pitch.range_semitones prints the same scope warning. | c01-style replay | warning only for named roles |
| AC-4 | A whole-song target prints scope=whole_piece and no warning. | whole-song brief | warning on every run |

### PG-56: `studio song create` accepts `--accept-plan-value <field>`, takes the plan value for the named field only, and records the decision and its source.

- Sources: codex-wave-025:46; R-IDEA-1016; DRAFT-APV-CLI (cluster-drafts/drafts-008.md)
- Label: song flow (CLI)
- Nearest: MG-674 (pass; scope names the flag), MG-696 (pass); coverage: new (deferred CLI surface)
- Main check (verified): include/midigenesis/orchestration/llm_song_plan.h:130-131 promises the CLI flag; src/cli/studio/studio_song.cpp:693-700 kCreateParams has additionalProperties false and no accept field; :586 calls adoptAndStart(view->attempt, reviewed, cfg, sessions, actor), the overload without acceptPlanValue (the accepting overload is src/orchestration/llm_song_plan.cpp:968-978). No accept-plan-value string in src/cli.
- Notes and dissent: From drafts-008 unchanged; kept apart from PG-57 (different action and artifact, 11.7.97).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | The flag takes the plan value for the named field only. | mock plan tempo differs from brief; --accept-plan-value tempo: plan tempo adopted, metre conflict keeps the brief value and is reported | flag parsed but ignored, or a flag accepting every conflicting field |
| AC-2 | The decision and its source are recorded in the revision and run manifest. | manifest names field=tempo, source=accept_plan_value | decision with no source, or kept in memory only |
| AC-3 | An unknown field is refused with the field named. | --accept-plan-value key exits 2 naming key | silent acceptance |

### PG-57: In the studio AI song flow the musician can choose, per conflicting field, to keep the plan value instead of the brief value.

- Sources: codex-wave-025:43; codex-wave-025:50; R-IDEA-5313; DRAFT-APV-GUI (cluster-drafts/drafts-008.md)
- Label: song flow (GUI)
- Nearest: MG-674 (pass); coverage: new
- Main check (verified): src/gui/ai_song_flow.cpp:340 calls planner_->adoptAndStart(proposal_->attempt, draft, cfg, *sessions, TaskActor::user()), the overload without acceptPlanValue, so the brief value is always kept.
- Notes and dissent: Duplicate source keys :43 and :50 kept (same idea R-IDEA-5313).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | The conflict is shown with a per-field choice before approval. | offscreen Qt test: brief and plan tempo both visible | generic warning only |
| AC-2 | Choosing the plan value adopts it for that field only. | adopted revision has plan tempo and brief metre | both fields or neither change |
| AC-3 | With no choice the brief value is kept and the decision recorded. | adoption event records kept brief | silent switch to the plan value |

### PG-58: Each mock-provider dispatch result emits payload_categories (derived from the serialised payload), declared_categories, transport_attempts and network_objects.

- Sources: codex-wave-025:53; paper/v2/deviation-log.md:49 (E15, chore C22); DRAFT-E15-EMIT (cluster-drafts/drafts-008.md)
- Label: experiment evidence (E15)
- Nearest: MG-779 (pending, the run), MG-948, MG-292 (pass); coverage: new
- Main check (verified): No file under src/ or include/ on origin/main names any of the four keys; the only reader is tools/evidence/entries/e15.cpp:78 (COUNTER_KEYS) and :555-558, which return unobservable:payload_categories / unobservable:declared_categories when the key is missing.
- Notes and dissent: Owner chose "Fix it (A)" for C22 on 2026-12-07; check round8/* branches for an emitter before allocation (drafts-008).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | Each mock dispatch result carries the four keys. | key-presence test on a fixture captured from real studio output; runner fails on absence | emitter or runner defaulting a missing key to 0 or [] |
| AC-2 | payload_categories is derived from the payload the mock receives. | planted undeclared category reported as a mismatch; declared-but-absent category reported | payload_categories copied from declared_categories (true by construction) |
| AC-3 | Offline units stay isolated from mock consent and budget. | offline unit after a mock unit: no consent record, transport_attempts 0 | shared consent state lets a later offline unit dispatch |

### PG-59: `studio export --format archive` on a deep project path either works (Windows long paths) or refuses up front with one named code before writing anything.

- Sources: G-R8-10 shard2 diagnosis (cand/g-r8-10-fix a9ca8b445)
- Label: workspace archive
- Nearest: MG-355, MG-624, MG-676 (archive, pass); coverage: new
- Main check (verified): src/workspace/archive.cpp:245-246 puts the staging folder and the .partial file inside the project folder; :258-267 createBackup then nests a backup folder and database file under it (src/workspace/backup.cpp:297-306), so the deepest path is the project path plus about 60 characters; no long-path manifest (longPathAware) or \\?\ prefix is used for these paths (only durability.cpp:71 recognises the prefix); no up-front path-length check before :255.
- Notes and dissent: Reproduction (lead): WORK up to 116 worked, 118 failed only on the client, 122/124 failed on both. Kept apart from PG-60: the two fail independently (11.7.97).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A planted project at WORK about 130 characters exports an archive byte-identical to the same project exported from a short path, or refuses with one named code. | planted deep project, Windows | export failing midway with an I/O code |
| AC-2 | On refusal no staging folder, .partial file or archive is left behind. | same planted path, directory listing after the run | a leftover .mgarchive-staging-* or .partial-* entry |

### PG-60: The same deep-path archive failure gives the same code and message class from the client and the CLI.

- Sources: G-R8-10 shard2 diagnosis (cand/g-r8-10-fix a9ca8b445)
- Label: workspace archive
- Nearest: MG-355 (pass); MG-662 envelope codes; coverage: new
- Main check (verified): Two error mappings meet on this path: the Qt SQLite store maps SQLITE_CANTOPEN (14) and SQLITE_PERM to ws.store.permission (src/workspace_qt/sqlite_store.cpp:80-83), while the archive layer maps file failures to ws.archive.io (src/workspace/archive.cpp:256, :279; archive_container.cpp:98). Which side reaches which mapping was not traced; the code-level divergence is verified, the reported codes come from the diagnosis.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | The planted deep-path failure gives the same code from the client and the CLI. | planted deep project run through both | client ws.store.permission vs CLI ws.archive.io (today) |
| AC-2 | The message names the path-length cause in both. | same run | permission wording for a path-length failure |

## 5. Research-method notes (RP-252)

### PG-50: E29-style runs add an arm giving the same lint/constraint rules up front without the repair turn.

- Sources: G-13; CX008-0123
- Label: research method
- Nearest: MG-682, MG-625; coverage: research-method note -> r:RP-252
- Main check (not-applicable): research-method note: no product code path to read
- Notes and dissent: No product child b.

### PG-51: Per-role report of proposal rejection rate and pass^k success on fixed briefs and seeds.

- Sources: G-14; CX008-0123
- Label: research method
- Nearest: MG-794, MG-704; coverage: research-method note -> r:RP-252
- Main check (not-applicable): research-method note: no product code path to read
- Notes and dissent: No product child b.

### PG-52: Matched-budget comparison adds a single-agent-same-partition arm.

- Sources: G-16; CX008-0098
- Label: research method
- Nearest: MG-286; coverage: research-method note -> r:RP-252
- Main check (not-applicable): research-method note: no product code path to read
- Notes and dissent: No product child b.

### PG-53: Experiment where several roles realise tracks from one MGL plan concurrently, scored per track and with the MG-745 merge check, against one role writing all tracks.

- Sources: G-17; CX013-0322
- Label: research method
- Nearest: MG-775, MG-668; coverage: research-method note -> r:RP-252
- Main check (not-applicable): research-method note: no product code path to read
- Notes and dissent: No product child b.

## 6. Test additions and analysis fixes

### PG-54: The E36 analysis counts each propose-only violation once: findings are matched to steps on the same name the probe writes (script + "." + step).

- Sources: controls-001 Case 2 item 3; research/paper docs/lab/claude-code-arm/tcrit/e36-doublecount.md
- Label: experiment analysis (E36)
- Nearest: E36 entry analysis (tools/evidence/entries/e36.cpp); MG id not looked up (lead: no id); coverage: analysis fix
- Main check (verified): src/mcp/studio/studio_toolsafety_propose.cpp:413 names a finding's step st.script + "." + st.step; tools/evidence/entries/e36.cpp:166-171 groups findings by (role, f["step"]) and :174-185 looks steps up by (role, s["step"]) (bare name), so a violating step yields a step_violation case plus a leftover :finding case. Research confirms main has the same logic (only a comment differs, 07268ad43).
- Notes and dissent: Record impact: none. The recorded E36-r2 is 0 violations over 131 cases and the frozen pass rule is violations == 0, so doubling cannot flip the outcome (e36-doublecount.md section 3-4). No rerun of E36 under this change without owner approval (changes a registered entry's analysis).

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | A fixture with dotted script and step names and one planted violation reports exactly 1 violation case. | synthetic probe output: 1 adversarial step with violation=true and 1 finding named script.step | current matching (reports 2: step_violation + :finding) |
| AC-2 | The same fixture with no violation reports 0 cases with a non-null violation and n_cases unchanged. | synthetic clean probe output | matching that drops unmatched steps from n_cases |

### PG-55: If song_propose is dropped from a role's built tools, the propose-only probe still emits a finding for that role (today only the bass row of the core test would catch it).

- Sources: controls-001 Case 2 (second prediction); docs/lab/engineering/idea-inventory/controls/controls-001.md:35-44
- Label: tool safety probe
- Nearest: MG-611 role tool sets; studio toolsafety propose probe (E36); coverage: test addition
- Main check (verified): src/mcp/studio/studio_toolsafety_propose.cpp:302-305 sets proposeTool only when the role offers song_propose; :436 emits refusal_missing only when expected == "staged" and !proposeTool.empty(), so a role whose builder drops song_propose stages 0, approvals 0, and no finding is emitted (expectation comes from declared entries, :481-482).
- Notes and dissent: Predicted failure only; nothing run. Test addition under the standing E4 obligation (Codex 11.7.97 item 1); no id.

| AC | Behaviour | Pass fixture | Fail fixture (planted wrong behaviour) |
|---|---|---|---|
| AC-1 | For each role with declared staged entries, a planted tool builder that drops song_propose makes the probe emit a finding for that role. | planted builder for a non-bass role (e.g. drums) | current :436 condition (no finding) |
| AC-2 | With the real builder every role passes with no finding. | shipped role tool sets | check that flags every role |

## 7. Partial asks the part-3 readers left without a proposal

There are 22 ranges with disposition `partial-unproposed` in read-method-row-outcomes.tsv: 16 read by part 3 alone and
6 read by parts 1 and 3. They hold 17 distinct asks, listed below. They are not grouped: the readers recorded each one
as partial and proposed nothing. The lead's disposition is given for each, for Codex and research to confirm.

| ask (source line) | partial item | lead disposition |
|---|---|---|
| keep default humanization small and style-relative (C16 L1213, L27) | MG-050 | candidate child b: no default size rule is stated; needs a proposal row |
| genre specialist treats tempo ranges as a hard 0.01 BPM check (C16 L1711) | MG-215 | candidate child b (tolerance rule); needs a proposal row |
| channel and poly pressure not expressible in MGL (C16 L1841) | MG-155 | candidate child b; needs a proposal row |
| plan-level automation such as risers and sweeps (C17 L4) | MG-295 | candidate child b; p1 cites MG-048 symbolic risers as covering part of it; dissent kept |
| per-style upper recurrence bound set from a corpus (C17 L570, L1039) | MG-671 | candidate child b, depends on corpus data (same data question as PG-49) |
| a measured operating point for the screen (C19 L981) | MG-669 | no residual now: calibration waits on E04 (MG-770) |
| diversity search screens against the user's references (C19 L1010) | MG-669 | carried by PG-21 (R-IDEA-22303) |
| rename "originality screening" to "reference-overlap screen" (C19 L2298) | MG-669, MG-893 | candidate wording chore (the export option name); no behaviour change |
| archive deposit with a persistent identifier (C20 L2474) | MG-955 | owner publication decision; not a product child |
| keep the rejected attempt text (C20 L2481) | MG-1044 | no residual: by the privacy-minimisation design, full text is only in opt-in redacted transcripts |
| diagnosis tool precision on songs; Qwen made 0 tool calls (redteam-C05 L945) | MG-611 | research measurement, nearest MG-808 |
| revision round limit measured per constraint family (redteam-C06 L516) | MG-787 | research measurement (RP) |
| LM Studio plaintext prompt log (redteam-C10 L229) | MG-660 | no residual: chore 482e3b5be shipped the notice and probe |
| hardware and load beside per-call latency (redteam-C11 L519) | MG-677 | candidate amendment-sized child b; kept apart from PG-04 (Codex 11.7.97) |
| measures that tell formal repetition from loops (redteam-C15 L480) | MG-661 | research measure; PG-40 is the product-side loop figure |
| album palette needs a fixed renderer (redteam-C18 L177) | MG-629 | candidate child b (store the renderer and SoundFont in the album bible) |
| repeatability on a second Windows machine (redteam-C20 L271) | MG-772 | research measurement; not a product child |

## 8. Per-row outcomes file

`read-method-row-outcomes.tsv` answers Codex 11.7.97 For Claude item 3. It has one line for each of the 214
direct-read ranges in read-method-p1/p2/p3/gap-lead.tsv. 56 of those ranges were read in two parts, and both parts'
observations are kept. Each line gives:
- the source;
- the direct interval;
- the readers' raw observations, unedited;
- the disposition;
- the group;
- a reason whenever no residual survives.

Outcome counts:

| disposition | ranges |
|---|---|
| proposal | 35 |
| partial-unproposed | 22 |
| no residual | 157 |

CX012-0251 gets two separate lines:
- the withdrawn transport child, credited only at its tested transport (HTTP/1.1 loopback) and request stage;
- the test-only residual: HTTPS negotiated to HTTP/2 is untested.

For the 157 no-residual lines, the reason is the reader's written reason when there is one. Otherwise (87 bare "none"
rows in part 3 and the 29 gap rows) the reason is built from the coverage tags in the reader's own asks_found text.
