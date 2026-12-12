# F11 planning note: independent SMF contract and producer export pack

Static planning only (no MG ids yet, no Spec Kit, no build). Branch `round8/plan-f07-f08`, cut from round8/integ
e2e2415c6. Line numbers are at that commit.

## 1. Scope

Plan handle R8F11 (master plan §6), phase 2B/2C, entry F07, F08, F06. Owner/reviewer: MIDI/export engineer and
independent QA. Plan text §3.2 (export row), §3.3 POP-05, §3.5 (pack rules). The legacy F12 acceptance cases are
F11's (they are listed under the F11 heading in §6.2).

Acceptance references (§6.2):
- **R8F11-AC01** header/chunks: hand-built format 1 (tempo track + two note tracks); truncated/oversize chunk refused
  before allocation.
- **R8F11-AC02** velocity zero: note-on vel 0 ends the note; missing off reported or refused per policy.
- **R8F11-AC03** same-pitch overlap: deterministic pairing/export rule, no silent loss; unmatched off and ambiguous
  conversion tested.
- **R8F11-AC04** tempo/meter: tempo changes and 7/8 to 4/4; hand-calculated positions; wrong metadata alone fails.
- **R8F11-AC05** malformed VLQ: long continuation, overflow, running status after meta: bounded refusal with offset
  and status.
- **R8F11-AC06** channel/control: percussion channel, programs, sustain and bend preserved under declared support;
  no accidental program change or cross-track desync.
- **R8F12-AC01** aligned tracks (initial silence, different lengths; common start kept).
- **R8F12-AC02** section clip (8 bars with pickup and sustain across the boundary; trim/carry policy; invalid range
  refused).
- **R8F12-AC03** tempo map in the pack.
- **R8F12-AC04** file safety (collisions, reserved names, Unicode, permission failure; no overwrite without consent;
  traversal refused).
- **R8F12-AC05** reproducibility (same project/build/seed gives identical bytes where guaranteed).
- **R8F12-AC06** user task: executed in F22/F41 with real people, never simulated here.

Exit: no unexplained note loss/hang/desync; exact independent events; malformed and overflow negatives;
per-track/clip alignment; real files.

## 2. Current code facts

### 2.1 Product SMF

- Reader `readSmf(bytes, ReadLimits)` (include/midigenesis/midi/smf.h:45; src/midi/smf.cpp:57). Limits at smf.h:36-42
  (64 MiB, 256 tracks, 4M events, 1 MiB meta, tick < 2^40). Chunk length checked against the file before use
  (smf.cpp:82). Meta/SysEx cancel running status (smf.cpp:110, :124). Errors are codes without byte offsets
  (`midi.truncated`, `midi.running_status`, ...).
- Writer `writeSmf` (smf.cpp:170), `compositionToSmf` with `SmfExportVersion` V1/V2/V3, current
  `kSmfExportVersion = 3` (smf.h:75). V2 resolves same-key overlaps by shortening the earlier note and reports
  every rewrite (`SmfOverlapRewrite`, smf.h:76-104; `resolveSameKeyOverlaps`, smf.cpp:287). V3 keeps same-tick
  program/CC order (smf.h:31; smf.cpp:155-159) and changes key metadata.
- Initial program: `compositionToSmf` writes a program change for every melodic track and for drums with a
  non-zero program (smf.cpp:387-389). The plan forbids an "unsolicited" program; whether a track's stored program is
  solicited is open question 3.
- Percussion channel constant `kPercussionChannel = 9` (include/midigenesis/core/score.h:47).

### 2.2 Two existing pack writers

- **Production MIDI folder** (MG-295): `exportProductionMidi` (include/midigenesis/export/production_midi.h:105;
  src/export/production_midi.cpp). Format 1 per stem (:402), stem named after its part (:405), stems.json
  `mg.stems` version 2 with `smf_export_version`, ppq (:557-561), GM drum note (:617), DAW checklist (:475-518).
  File safety is good: refuses an existing destination (:532), unique staging `<name>.partial-<token>` (:539),
  re-checks then renames (:658-661). No section clips today.
- **Production bundle** (MG-097..106): `exportBundle` (include/midigenesis/export/package.h:107;
  src/export/package.cpp:690-823): full_composition.mid, tracks/NN_name.mid, variations, JSON files, MusicXML, manifest.
  File safety gaps: fixed staging name `<safe>.partial` deleted with `remove_all` first (package.cpp:696-697), and an
  existing bundle folder is replaced and then deleted (`.previous` swap, :811-821) without a consent step. A user
  folder that happens to be named `<name>.partial` or `<name>.previous` is removed. AC04 asks for no overwrite
  without consent.
- `safeFileName` with Windows reserved names (package.cpp:122-140).
- Export assistant (MG-524, src/export/export_assistant.cpp) and the GUI action
  (src/gui/mainwindow.cpp:710-715) call these.

### 2.3 Existing independent oracle (reuse, do not write a second one)

- tests/oracles/fileformat/smf.h, smf.cpp (MG-861): independent SMF 1.0 reader, standard C++ only, enforced by
  `governance.oracle_independence` (tests/oracles/CMakeLists.txt:37) and parity `governance.r6_oracle_smf_parity`
  (:65). It cancels running status after meta/SysEx (smf.cpp:60-75), refuses a VLQ longer than 4 bytes (:28), a chunk
  overrunning the file (:155), data after End Of Track (:75). Vel-0 note-on is a note-off (:103-106).
- `noteSpans` pairs first-in first-out per (channel, key) and throws on an unmatched off or open note
  (smf.cpp:165-186). That is one fixed policy; AC02/AC03 need a reporting mode (unmatched/open listed, not thrown).
- Errors carry a reason only, no byte offset (AC05 wants offset and status).
- tests/oracles/fileformat/production.h/.cpp re-derives stems.json, keyswitch, articulation and lane events from the
  files (`checkExport`); tempo_map_main.cpp, smf_main.cpp, bundle_main.cpp are its command lines.
- The DAW report comparator (tools/repo_check/checks/daw_reports.cpp:30-31) includes this oracle directly.

## 3. Proposed design

### 3.1 SMF contract document as data, not prose

One short contract table in the spec (event classes, pairing rule, overlap rule per export version, channel policy,
tick-0 metadata, normalization list). The contract is tested only through fixtures and the independent oracle.

### 3.2 Oracle extensions (tests/oracles/fileformat only, standard C++)

- Every `SmfError` carries byte offset, track index and status byte (AC05).
- `noteSpans` gains a reporting variant: returns spans plus `unmatched_off` and `open_on` lists (AC02, AC03). The throw
  variant stays for the existing parity test.
- Tick-to-bar/beat and seconds helpers already exist (`barToTick`, `secondsAt`); add a rational QN position for
  host comparison (F22 uses it).
- Hand-built byte fixtures (hex in the test source, not produced by the product writer) for AC01-AC06.

### 3.3 Product changes

- Reader: add byte offset to error messages (no code change); no new limits needed.
- Pack: production MIDI folder is the producer pack (plan: "no second pack writer"). Add optional section clips
  there: region-local ticks, absolute placement and intended bars/ticks in stems.json (new `clips` array; stems.json
  version 3), crossing-note policy explicit (default: carry the head of a note that starts inside the clip, cut at
  the clip end with a reported tail; never fabricate notes; pickups listed).
- Aligned stems: keep common origin (no leading-silence strip) and one conductor; test it (R8F12-AC01).
- Bundle safety: unique staging name; never remove a folder MidiGenesis did not create; an existing destination
  needs an explicit `replace` option (GUI asks); the old folder goes to `.previous-<token>` and is removed only
  after success. This is a behavior change for the bundle (needs PM approval as an intentional defect fix).
- Reproducibility: same composition and options gives byte-identical MIDI; stems.json has no timestamp (verify) or
  a declared volatile field list.

## 4. File ownership and shared-file write order

F11 touches: `src/midi/smf.cpp` and `include/midigenesis/midi/smf.h` (error text, clip helpers), 
`src/export/production_midi.cpp` and `include/midigenesis/export/production_midi.h` (clips, stems.json v3),
`src/export/package.cpp` and `include/midigenesis/export/package.h` (bundle file safety only, lines 690-823),
`tests/oracles/fileformat/**` (oracle extensions and fixtures), new `tests/export/smf_contract/` tests.

Shared-file order:
1. F11 lands first in `src/export/package.cpp` (bundle safety) and `production_midi.cpp` (clips, manifest).
2. F22 follows and touches only the DAW checklist text and host-report fields (production_midi.cpp:475-518) and the
   tools/daw scripts; it rebases on F11's manifest.
3. F23 touches only GUI files that call the export (export dialog, mainwindow export actions) after F22.
4. F07 owns the move of the DAW scripts; F11 does not touch them.
`src/gui/mainwindow.cpp`: F11 does not edit it.

## 5. Predecessors

F07 (fixture/resource locations), F08 (atomic write and explicit errors used by the pack), F06 (baseline export
hashes for parity). F13 needs the F11 reporting reader for hanging-note findings (F13 note row R8F21-AC01): F11 ships
the oracle side; product-side detection stays in product code (oracle must not be linked into product).

## 6. Independent oracle and test plan

- AC01: hex fixture with MThd(format 1, 3 tracks, 480), tempo track, two note tracks; expected event list typed by
  hand; truncated chunk and a chunk length of 0xFFFFFFF0 refused before allocation (both readers).
- AC02: note-on 60 vel 100 at 0, note-on 60 vel 0 at 480: one span (0, 480). Missing off: reporting mode lists it;
  product import policy: refuse or close at end with a report (open question 1).
- AC03: on 60 @0, on 60 @240, off @480, off @720: oracle FIFO gives (0,480),(240,720); product V3 export gives the
  documented rewrite (earlier note ends at 239) with a report line; no note disappears. Unmatched off fixture.
- AC04: tempo 120 then 90 at bar 3; 7/8 for 2 bars then 4/4; positions computed by hand in the test (ticks and
  seconds). A file with right metadata but wrong event ticks fails.
- AC05: VLQ `FF FF FF FF 7F`, VLQ crossing the chunk end, running status after meta, data byte with high bit:
  refusal with offset; a 64 MiB zero-filled fuzz case and a small mutation loop (fixed seed) with a memory cap.
- AC06: drums on channel 10, melodic program 33, sustain CC64 on/off, bend +/-8191: round trip through product export
  and oracle read gives the same canonical list; no program change appears on a track without one.
- R8F12-AC01..AC05: aligned four-track fixture with 2 silent bars on one track; clip of bars 9-16 with a pickup and a
  held note; file-safety fault cases (collision, `CON`, Unicode name, read-only parent, `..` name); repeat export
  twice and compare bytes.
- All expected values are hand-written or computed by the oracle; never by the product writer.

## 7. Risks

- Any SMF byte change needs a new export version and approval (plan §3.5); clips must not change existing stem bytes.
- Bundle overwrite fix changes user-visible behavior; old users relied on silent replacement.
- The oracle is also compiled into mg_repo_check (daw_reports.cpp:30-31, tools/repo_check/CMakeLists.txt:46);
  oracle API changes must keep that consumer building (F08 plans to cut the sha256 part of that link).
- Parity test `governance.r6_oracle_smf_parity` pins reason texts; adding offsets must keep the old text as a prefix.

## 8. Proposed MG groupings (one group branch, about 5 features)

1. **Oracle contract fixtures**: hand byte fixtures, offsets in oracle errors, reporting pairing mode (AC01, AC02,
   AC05).
2. **Overlap, lifecycle and channel contract**: product/oracle comparison for overlaps, vel 0, channel/program/CC/bend;
   decide the program-change rule (AC03, AC06).
3. **Tempo/meter and aligned stems**: odd-meter map, common origin, one conductor in the pack (AC04, R8F12-AC01,
   R8F12-AC03).
4. **Section clips in the production pack**: stems.json v3 `clips`, crossing-note policy, invalid range refusal
   (R8F12-AC02).
5. **Export file safety and reproducibility**: bundle staging/replace consent, reserved names, traversal, repeat-export
   byte identity (R8F12-AC04, R8F12-AC05).

## 9. Open questions (recommended default)

1. Import of a file with a missing note-off: refuse or close at track end with a report? Default: close at the last
   event tick of the track and report (`midi.open_note_closed`); refusing loses user material.
2. Keep two pack writers (bundle and production folder)? Default: keep both for now; the production folder is the
   producer pack; the bundle gets only the file-safety fix; merging them is F43/F41 scope.
3. Initial program change on melodic tracks: is the stored track program "solicited"? Default: yes when the user or
   recipe set it; add a per-export option "no program changes" for producers using their own instruments.
4. Clip crossing-note default: cut at the clip end (report) or carry full length? Default: cut and report, so loops
   repeat cleanly; manifest keeps the full intended length.
5. Bundle overwrite: ask (GUI) and refuse (CLI without `--replace`)? Default: yes.
