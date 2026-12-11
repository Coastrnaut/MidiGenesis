# Round 3 idea inventory: missing and partly done

Read at origin/main 58868b246 (branch inv/round3). Coverage: all 334 files have a coverage.tsv row. 316 are text
files read in full. 17 PNGs are binary. One file was read only in part: ux/inventory.json (only lines 6235-6391 read
line by line). The 14 SVG wireframes were read as text nodes only.
ideas.tsv: 617 rows (IDEA-5000..5667, gaps where 51 duplicates across the six reader chunks were folded into the
first row; every folded row's sources and evidence are kept on the surviving row).
By status: 147 implemented without a code line, plus the implemented rows that cite code; 7 ledgered; 60 partly done;
158 missing; 30 rejected or superseded.
Second-pass columns (ledger, planning, code, verified_where, verified_strength, open_spec_checked) are filled on every
row not "implemented, code cited". The ledger and planning matches are keyword searches and are marked unreviewed.
Every missing row names the FR/SC line range it checked in the nearest open (pending) spec. 17 rows have 2+ keyword
hits there; those hits still need a review.

## Census of round references outside docs/lab (round-refs.tsv)

- Scope: src/, include/, tools/, tests/, cmake/, scripts/, .github/ and the top-level files, plus specs/ folder
  names. Tracked files only; out/ and any holdout path are excluded.
- Size: 5,973 hit groups (one row per file and kind, or per round-named folder).
  - 5,784 are ACTIVE.
  - 189 are PROTECTED: registration paths, frozen records, hash-pins, gated specs/, or the inventory itself.
- Registration paths: repath.cpp computes them at run time. At this commit there are 25, not the 23 the specs quote:
  6 fixed, 9 tracked *frozen.json files, and 10 files those name (seam-metrics code and contracts among them).
- Coverage of the ACTIVE rows by MG-1165/1184-1192:
  - 1,062 covered.
  - 2,027 partly: test-own text in tests/ is only counted by the MG-1185 ratchet; tests/r6 and tests/r7 are moved
    by MG-1033, which is outside the set.
  - 2,695 not covered.
- Main uncovered areas:
  - tests/r6 content (1,678 rows): MG-1033 moves the folders only.
  - tests/fixtures content (263).
  - tools/repo_check (241) and other tools outside ledger and evidence.
  - scripts/experiments (122): MG-1193, outside the set.
  - 273 round-named test files in sub-folders (696 files, for example tests/cli/r6_*.cmake and
    tests/ai/audit/r6_*.cpp). They are named in neither MG-1186 (top-level files), MG-1187 (fixtures) nor MG-1188
    (five sub-folders).
- Already done on main: the MG-1186 top-level rename. No round-named file remains directly under tests/, although
  MG-1186 is still pending in the ledger.
- Recorded test names: CTest names cited in gate manifests stay as recorded. Their 185 live registration rows are
  ACTIVE under MG-1165's rename map.

## Defect checks at origin/main (read only, nothing run)

- IDEA-4980 duplicate File-menu access keys: YES, it reproduces.
  - Im&port MIDI (src/gui/mainwindow.cpp:718) and Com&pose with AI (src/gui/studio_shell.cpp:1429) share P.
  - &Restore Backup (mainwindow.cpp:754) and Sta&rt screen (studio_shell.cpp:1423) share R in the Studio 2.0 File
    menu. Both pairs are visible at Professional level (src/shell/levels.cpp:94); the P pair is also visible at
    Simple level (levels.cpp:41).
- IDEA-2016 wizard sliders have no effect: YES, it reproduces. CompositionWizard::request() (src/gui/panels.cpp:176-191)
  builds the ConstraintSet without reading complexity_ or creativity_ (panels.cpp:77-84). The plan therefore always
  uses the 0.5 defaults (include/midigenesis/ai/ai.h:147), although planFromConstraints reads creativity
  (src/ai/ai.cpp:649).
- IDEA-2193 toolsafety fuzz stack overflow on the canary copy: NO, it does not reproduce on a correctly configured
  build.
  - Root cause: slot caches with empty MSVC Release flags (no /O2). Fixed by c04be50c2, which runs the flags guard at
    every configure (CMakeLists.txt:49).
  - A slot rerun showed no stack overflow (74b4e0fa4).
  - Residual risk: the oracle parser's depth guard is 100000 (src/mcp/studio/studio_toolsafety_oracle.cpp:287), and
    the fuzz feeds 2000-level nesting (src/mcp/studio/studio_toolsafety_fuzz.cpp:414). It is safe only with optimised
    frames.

## Missing and partly done, by theme (ids in ideas.tsv)

- Built but never wired in:
  - The provider handoff dialog is never opened (5317).
  - The authorship badge is never placed (5330).
  - Piano-roll selection never feeds region instructions or inline correction (5094).
  - Critic findings are recorded only from tests (5333).
  - The findings view is not reused in the reviewer dashboard (5345).
  - No dialog to choose what to do after a provider pause (5370).
  - Live provider requests do not require a DispatchPermit (5250).
  - Workbench gives 0 proposals for composed songs (5650).
- Large-song performance:
  - 1M-note frames and commit (5052), with no level-of-detail drawing (5540).
  - 1M-note version store and undo (5542), and open (5543).
  - Archive import speed, progress and cancel (5124).
  - Open (5125) and the generator preview (5009) run on the UI thread.
  - No reference host and no quiet-host re-measure (5054).
  - No offscreen baselines (5546), and the 1M import row is not re-measured (5548).
  - Memory peaks (5075) and no delta storage (5141).
  - No scheduler aging (5010).
- Owner hardware and human checks never run, with no follow-up item:
  - Accessibility walkthroughs (5002) and real monitors and DPI (5293).
  - GPU and Remote Desktop (5053) and power cut (5241).
  - Audio and MIDI devices (5382, 5630) and a clean VM (5636).
  - Archive moved to another machine (5263) and owner audition and usability (5533).
  - Native screenshots and the timed baseline (5238), and the roll visual check (5091, 5629).
  - Ledger notes still name removed scripts (5637, 5568).
- Accessibility:
  - Axe.Windows findings from Qt's UIA bridge (5531).
  - No system contrast colours on the roll and timeline (5294).
  - No 7:1 contrast for labels on notes (5129).
  - Splitter is not keyboard-operable (5522), and no QAccessibleSelectionInterface on the roll (5431).
  - No automated spoken-output check (5530).
  - Motion and text-size changes are not live (5441, 5444, 5445).
  - English-only accessible wording (5432).
  - The MG-532 roll cue fixes were never applied (5435).
- Wording and glossary:
  - Jobs and Variations against the glossary's Tasks and Alternatives (5500).
  - Windows-only wording on Linux and macOS (5581).
  - Message catalogue mostly unwired (5505).
  - Duplicate Ctrl+F (5642).
  - The inventory splits "Ctrl+," on the comma (5644).
  - 30 controls have no object name (5489).
  - Frequent commands have no shortcuts (5488).
  - Panel-only dialogs have no menu entry (5494).
  - Composer tab row overflows (5493).
- Provider privacy:
  - Retention wording missing from the Claude disclosure (5097).
  - Local servers still described as staying on this computer, with no forwarding warning (5098).
  - No privacy-notice link in the consent dialog (5099).
  - Covered Model retention not shown when choosing a model (5101).
  - No guard against user text in structured-output schemas (5103).
  - Provider audit is not tamper-evident (5362).
  - No secure erasure of cleared data (5365).
  - Loopback consent decision still open (5355).
- Data safety and versions:
  - Two-transaction crash windows (5270).
  - Legacy crash prompt deletes the journal on No (5649).
  - No recovery browser (5255).
  - No revision graph in History (5504).
  - No GUI to name versions (5285), and the active branch is not remembered (5287).
  - Stale same-base candidates are refused instead of rebased (5537).
  - No encryption of portable transcripts (5265) or of backups (5256).
  - No ZIP64 (5261) and no compression (5262).
  - Mapped network drives not detected (5243).
  - No upgrade test from an older release (5259).
  - Single-candidate fallback on task cards (5324).
- Editing and DAW features never ledgered:
  - Paste modes and paste at the playhead (5022, 5023).
  - Insertion target separate from editable layers (5029).
  - Adaptive grids (5062), breakpoint envelopes (5048), compact drum view (5040).
  - Merge editor (5290) and conflicts resolved in promotion (5292).
  - Region undo (5284).
  - MusicXML harmony (5296).
  - Loop persistence (5384), cue bus (5403), per-track instrument (5407).
  - LUFS meters (5413), FluidSynth streaming (5417).
  - MIDI recording extras (5423) and MIDI 2.0 and thru (5421).
- Shell consolidation:
  - Provider controls in five places (5572).
  - No plan to retire the classic shell (5571); classic roll not themed (5529).
  - Capability map has about 200 stale rows (5573) and unverified step targets (5580).
  - Studio 2.0 journeys and inventory not re-measured (5645).
  - Roll render setting is only an environment variable (5579).
  - ADR R3-0001 still Proposed (5555); no archive-format ADR (5554).
  - SQLite vendoring decision open (5551).
- Research and docs follow-ups: WCAG2ICT text unread (5003), GM1 spec (5041), full texts of four studies (5112),
  S331 proceedings (5113), DAW convention reviews (5033), palette script not committed (5035), lexical checkers can be
  evaded (5043).
