# MIDI lane: frozen baseline vs optimised build (draft, 2026-12-10)

Status: draft for the owner through the PM. Exploratory, not RC1, not an RC1 entry, not pooled with RC1. Nothing
runs until the protocol is frozen by research, the lead's wrapper is reviewed and the owner's spend words are
recorded as a deviation entry in the lead session.

Owner, PM session, 09:38 EST (relayed verbatim): "...create enough midis from the frozen build for evidence for the
experiments, then focus on the rest of the funding for creating the best possible midis with extra adjust token
conext limit length and tool call count and repair attmeps so the midi files are better. focus the funding on
comparing the baseline frozen midis to the optimized build..."

## 1. The frozen baseline already exists

Process counts from MidiGenesis-out/midi (song folders only, no content read), 2026-12-10 ~09:40 EST: M1c-1..10,
M2, M3 and M4 hold 127 distinct brief-seed song attempts on the frozen build, over the 20 briefs of
m-batch-briefs-v1.txt and seed labels 1-7 (M2 s1-s3, M3 s4-s5, M4 s6-s7, M1c the single-brief batches).

For a paired comparison the baseline needs the same briefs and seeds as the optimised arm, not more songs. **20
briefs x seeds 4 and 5 (M3, 40 attempts) is the baseline.** No further frozen MIDI runs are needed for this
comparison; M4 and plan16k finish as planned and are reported as frozen-lane production, not as baseline cells.

## 2. Comparison design

- **Arms.** F = the frozen build's recorded M3 songs (no new spend). O = one optimised preset on the optimised build,
  same 20 briefs, same seed labels 4 and 5, same aisong options otherwise. O's settings are fixed before any O song
  runs: the most generous values the build allows within the per-song cap (session output tokens, role max tokens,
  role tool turns, and repair attempts if the v2 build adds them). One preset, not a search, so the comparison has
  one contrast.
- **Primary (process).** Paired completion: a song is complete when aisong ends rc 0 with a committed song. O minus F
  over the 40 brief-seed pairs, 90% paired Newcombe interval (Newcombe 1998, method 10, as published).
- **Guards (reported, never used to pick a winner).** Validator pass; length and section count within the brief's
  stated form; lock violations 0; tool loop-limit and truncated-answer counts; repairs used; USD per song (mean,
  max); wall time per song.
- **Quality.** Metrics are guards, not quality judgements, and research writes no listening claim. The owner may
  listen blind: research prepares a randomised pair set (F and O of the same brief-seed, order randomised, answer key
  kept outside the listening folder) and records only the owner's stated preferences.
- **Size and cost.** 40 O songs. At the T2 dry-run worst cases the lead logs, research computes the cap as
  C = S + min(40 x W_song, cap) before the owner's spend words.
- **Production after the comparison.** Funding left after O goes to "best possible MIDIs" on the optimised build with
  the same preset on new briefs. That is production, labelled as such, and makes no comparative claim.

## 3. T1b, T2 and RR

- **RR (research share, evidence lane):** keep. It replicates RC1 bench and aisong results and is independent of the
  MIDI lane.
- **T2 (reserve share, role tokens x tool turns, 96 rows):** keep, but shrink if funding is short. It is the
  settings study on the optimised build, so it should run first. Its result may inform only the *next* preset, never
  O's: O's preset is fixed in advance, and choosing it from T2's winners would bias the comparison (winner's curse).
- **T1b (bench tools@6 vs @12, frozen build):** keep as is (small, 120.00 cap); it answers the tool-iteration
  question that O's preset depends on for bench-style work.

## 4. Running two lanes at once

The frozen binary takes a machine-wide key-ring lock (real_validation.cpp:4718/:4935), so two paid runs of the same
binary cannot overlap. Running the optimised build beside a frozen line is allowed for this exploratory lane only if:
the two use disjoint keys; each has its own spend file and share; the credit gate counts both (800 - ring-gap - ring
spent since 22:45 summed over both rings); neither runs in Sunday's quiet window; and every run log names the other
lane's line running at its start and end.

## 5. Protocol O (frozen at this commit, 2026-12-10; amendments are appended, never edits)

Owner, PM session, 09:46 EST (relayed verbatim): "Build it now (Recommended)"; "Parallel after the check
(Recommended)"; "Research's minimum, rest optimised (Recommended)"; "Go bigger". v2 ranges as relayed: role tool turns
up to 32, aisong repairs 0..5, max tokens up to the documented model maximum.

- **F (baseline, no new spend).** M3 on the frozen build (3190b5597 bin-root cddd8b152, wrapper mw4 a59a092d…fc1b4):
  the 20 m-batch-briefs-v1 briefs x seed labels 4 and 5, 40 attempts, as recorded in MidiGenesis-out/midi/M3 and
  M3-run.log. M3's stops were plan refusals (rc 3 "plan refused", charged about 0.27-0.29 USD each), not cap stops:
  its per-song cap left about 47 USD of worst case. F is read only for the fields in this protocol.
- **O (one preset, fixed now).** Each O song is M3's logged command for that brief and seed label (same brief text,
  effort high, duration 180, timeout 600, fresh checkpoint), with only the binary changed to the v2 build and these
  options added at v2's **maximum accepted values**, as v2's documented ranges state:
  `--role-tool-turns` 32; aisong repairs 5; `--role-max-tokens` and `--session-output-tokens` at the documented
  model maximum v2 accepts. No other option changes. If v2 refuses a value, the lead reports it and research amends
  the preset by dry run alone, before any O send; no O outcome is seen first.
- **Order.** File order of m-batch-briefs-v1, seed 4 then seed 5 per brief, one stream, whole briefs. Resume only of
  the current song.
- **Primary.** Paired completion over the 40 brief-seed pairs: complete = aisong rc 0 with a committed song. O minus
  F, 90% paired Newcombe interval (Newcombe 1998, method 10, as published; research checks its computation against
  the published rows first). Reported with the four cell counts.
- **Secondary (descriptive).** Plan-refusal rate per arm; repairs used per O song; and the guards of §2 (validator
  pass, form within the brief, lock violations, loop-limit and truncated counts, USD per song mean and max, wall
  time). No guard picks a winner and no metric is called quality.
- **Spend.** Engineering MIDI share (or the share the owner's spend words name). Per send C <= min(S + W, total cap
  from the owner's spend words). A song whose actual charge exceeds 6.00 USD pauses the stream after that song until
  research writes C:/GIT/MidiGenesis-out/midi/O-GO-<brief>-s<seed>. Credit gate as in §4 over both rings. No start
  after Sat 22:30 EST; nothing in Sunday's quiet window.
- **Labels.** Every log line and the result folder: "optimised build v2 <sha>, MIDI lane exploratory comparison O;
  not RC1, not evidence of record".
- **After O.** Production on new briefs with the same preset is a separate line, labelled production, with no
  comparative claim. T2 runs before O if both are ready; T2 results never change O's preset.

### GO conditions for O (all before the first O send)
1. The v2 build: commit sha, binary sha256 copied out of the build, bin-manifest, and its documented ranges; the
   defaults-identity record (v2 with every new option absent gives the same requests, wire log, .mid and score hash
   as the frozen build on mocks), and its targeted test logs, reviewed by research.
2. The cross-process ledger test for parallel lanes (owner: "Parallel after the check"), reviewed by research, if O
   runs beside a frozen line.
3. The lead's wrapper and driver for O, enforcing this section (exact M3 command per row, the preset, order, cap,
   6.00 alarm, label, stop time), with no-send refusal tests; sha256s reviewed by research, and research's amendment
   pinning them.
4. The deviation entry on main with the owner's spend words given in the lead session and this protocol's sha256
   after that amendment.
5. The first O song's dry-run W logged.

**O1 (2026-12-10 ~10:00 EST, research, before any O send): correction to §5's description of F.** M3's 11 rc 3
stops were not all plan refusals. From M3-run.log's per-brief lines: 2 "plan refused" (max_tokens 0) and 9 "plan
provider_failed" with max_tokens 1, the provider max-tokens stop at the 8192 plan limit (the case plan16k addresses);
29 lines rc=0. M3-run.log's END line "songs 0" is a counter bug in mrun.sh's summary (lead, 09:58 EST); counts come
from the per-brief lines. Nothing else in §5 changes: F is still M3 as recorded, and O's preset (maximum token limits,
32 turns, 5 repairs) is unchanged. The secondary reports the provider max-tokens rate per arm beside the plan-refusal
rate.

**O2 (2026-12-10 ~10:05 EST, research, before any O send): lane O hard cap.** Owner, PM session, ~09:50 EST (relayed
verbatim): "$300 (Recommended)". The total cap of §5's spend rule is 300.00 USD for lane O as a whole: the 40-song
comparison first, then production on new briefs with the same preset from what remains. Per send C <= min(S + W,
S0 + 300.00), with S0 the named share's spent at O's first send; the comparison runs to its 40 songs before
any production song. If the 40 comparison songs cannot all fit under the cap, the stream stops at the cap and the
primary is reported over complete pairs with the stop disclosed; no production follows. Protocol sha256 after O2 is
the one the deviation entry cites.

**O3 (2026-12-10, research, before any O send): exploratory learning added (owner, research session: "this is a
good opportunity for more exploratory research to improve the design, we can compare the optimised midi outputs to
the frozen midi and see which are better and how to make the best midi files").** The comparison of §5 and its
primary are unchanged. Added, all labelled exploratory and descriptive:

1. **Which are better: owner's blind listening.** Research builds a listening folder of the complete F/O pairs (same
   brief and seed), each pair as A/B in random order from a recorded seed, with the answer key kept outside the
   folder. The owner states a preference (A, B or no preference) and an optional one-line reason per pair. Research
   records only those words, then unblinds. Reported as the owner's preferences (count O preferred, F preferred, no
   preference, sign test as description); never as listening by research and never as general listener evidence.
2. **Which are better: metric profile.** For complete pairs, the studio's existing metrics are computed offline on
   both songs, after O ends, and reported as paired differences with the metric catalogue's definitions. Metrics are
   guards and descriptions, not quality: no metric is called "better", no single score is built, and the table says
   how many metrics were looked at. Whether a metric agrees with the owner's preferences is reported as a
   description for the next design, not a validation.
3. **How the optimised build changes the process.** Per O song: repairs used and what each repaired (diagnostic
   code), tool turns used, plan length in tokens against the old 8192 limit, cost and time. Per F failure that O
   completed: which setting the record shows was used (longer plan, repair, more turns). This says which setting
   earns its cost.
4. **Production as a learning loop.** After the 40 comparison songs, production under the 300.00 cap runs in batches
   of 10 new-brief songs. The first batch uses O's preset. Before each next batch, research may change one setting
   (for example, fewer repairs if repairs are rarely used, or more plan tokens if plans still hit the limit), based on
   the process fields of item 3 and the owner's listening of earlier batches, and records the change, its reason and
   the batch's preset in a dated note before the batch's first send. Every production batch is exploratory; no
   comparative claim is made between batches, because briefs differ and settings were chosen after seeing results.
5. **Output for the songwriter guide.** A short "how to make the best MIDI files" section, with each recommendation
   tied to the record that supports it and marked exploratory, goes into songwriter-guide.md after the lane ends.

Every song is kept as .mid under MidiGenesis-out/midi with an index of paths and sha256; nothing is overwritten.

**O4 (2026-12-10, research, before any O send): owner-only blind listening as limited evidence, one 60-minute
session.** Owner, research session, 11:01 EST: "Yes, limited evidence" (answering whether the owner's blind listening
counts as limited research evidence rather than private use only). Owner, PM session, ~10:59 EST, relayed verbatim:
"for listening, i dont wanna spend more than 1 hour listening to songs". O3 item 1 is replaced by the design in
`listening-plan-owner-60min-draft.md` (research/paper, this commit), which is fixed before any listening:
1. **One session, at most 60 minutes in total.** The owner is the only listener, so this is not a human-participant
   study. Listening is blind and randomised with a recorded seed, and the answer key stays outside the listening
   folder until every rating is recorded.
2. **Excerpts:** 45 s from the first bar line at or after 30% of the song's length, with a 1 s fade. Every excerpt
   uses the same renderer and loudness normalisation, and whole songs are never played.
3. **Part A:** 20 complete F/O pairs, at most one per brief, chosen by a seeded draw. The owner states prefer A,
   prefer B or no preference.
4. **Part B:** a 10-excerpt garbage screen across the paid lanes after RC1, rated usable, weak or garbage. Part B is
   cut first if time runs short.
5. **Reporting:** counts only, as one listener's preferences and a garbage screen, in their own table. The O3 sign test
   is dropped (no inferential reading), the counts are never pooled with metrics, and they are never a primary
   outcome. Whether metrics agree with the preferences is described only. No general listener claim is made.

**O5 (2026-12-10, research, before any O send): O-min arm, an exploratory tool-turn pilot.** Owner, PM session,
11:04 EST, relayed verbatim: "Fold into O, ~$30-100 (Recommended)". The option chosen: "Add 40 songs with only 2 tool
turns beside the optimised build's 32-turn songs, same briefs and seeds. Paid from O's approved $300 by cutting O's
extra production batches; no new cap. Earliest start ~16:00-17:00 today. The real tools-on vs tools-off question
becomes the $400 study's main question after Round 8 wires it in." Design: `tool-use-pilot-feasibility.md`
(research/paper 2cd94b5e6).
1. **Arm O-min:** the same v2 binary, preset and options as O, except `--role-tool-turns 2` (O uses 32). The same 20
   M3 briefs × seeds 4 and 5, giving 40 O vs O-min pairs.
2. **Order:** within each brief and seed, O and O-min run back to back. Which goes first alternates by pair (O first
   in odd pairs of the fixed brief order, O-min first in even pairs). This is fixed in the driver's order file before
   any send.
3. **Primary unchanged:** F vs O paired completion stays the registered primary. O vs O-min is a separate exploratory
   contrast labelled "exploratory tool-turn pilot on development briefs; not RC1, not confirmatory": paired
   completion with a 90% paired Newcombe interval. Tool calls, repairs, cost and guards are descriptive. No pooling
   with F vs O.
4. **Money:** inside O's 300.00 USD cap, with the same per-song bound, alarm (6.00) and credit gate. O-min songs are
   funded before any O production batch, and production is cut first. If the cap stops the comparison, complete O
   pairs take priority over O-min pairs, and every intended pair is reported with its missing reason.
5. **Independence:** these briefs and seeds are development material. The 400 USD study uses fresh briefs and seeds
   and cites this pilot only as design input.
6. **Listening:** O4 is unchanged (part A stays F vs O).

**O6 (2026-12-10, research, before any O send): O-min variant rule (tools off if ready, else 2 turns).** Owner, PM
session, 11:08 EST, relayed verbatim: "Tools off if ready, else 2". This amends O5 item 1 only; everything else in
O5 stands.
1. **Variant T0 (tools off):** the same v2 binary, preset and options as O, but with `--role-tools off` (roles are
   offered no tools and get one turn).
2. **Variant T2 (fallback):** as O5 item 1, with `--role-tool-turns 2`.
3. **Choosing rule, fixed now.** O-min is T0 only if all of these hold before the first O send:
   - (a) `--role-tools off` is in the merged v2 binary that was copied out and identity-checked, and omitting the
     option leaves the output byte-identical to the defaults;
   - (b) its no-send tests pass: the option is refused together with `--role-tool-turns`, and an unknown value is
     refused;
   - (c) research has reviewed the diff and the tests and given GO.
   Otherwise O-min is T2. Research records the choice in a dated line in the rulings file before the first O send.
   The variant is never switched once O has started.
4. **Labels:** T0 is "exploratory tools-off pilot on development briefs"; T2 keeps "exploratory tool-turn pilot". Either
   way it is not RC1, not confirmatory, and the 400 USD study uses fresh briefs and seeds.

**O7 (2026-12-10, research, before any O send): which Newcombe method (rulings §36).** "Method 10" in §2, §5 and O5
item 3 means Newcombe's (1998, Stat Med 17:2635-2650, p. 2639) method 10: Wilson score limits without continuity
correction, combined through a phi whose numerator is max(eh - fg - n/2, 0) when eh > fg (eh - fg otherwise; phi 0
when a margin product is 0). Method 8 (plain phi) is shown beside it as a sensitivity row. This applies to the F vs O
primary and to the O vs O-min contrast. The product's `paired_risk_difference` and `studio stats proportion` paired
compute method 8 under a method-10 label and are not used for these intervals. Research computes both intervals with
its own script and checks it first against the §36 goldens, including (20,12,2,16) at 95%: method 10 0.056156 to
0.329207, method 8 0.061805 to 0.324162. No other part of the protocol changes.

**O8 (2026-12-10, research, before any O send and before the listening packet is drawn): listening details from the
literature check (agents-1210b/b25).** O4 stays as written, with these additions. They change no count, pair or draw.
1. Each excerpt gets a 15 ms linear fade-in, beside the 1 s fade-out, so a cut into sounding notes does not click.
2. After RMS matching, the BS.1770 integrated loudness (LUFS) of every excerpt is logged in the key. Pairs more than
   1 LU apart are flagged in the report; they are not re-matched.
3. The key records, for both sides of each pair, which section the 30% start falls in (from the song's own section
   map, a process field).
4. The rating sheet records a time stamp per trial. Part A counts are also reported for the first and second ten
   trials, descriptively.
5. There is a 1-2 minute pause between parts A and B. The packet README says "no preference" is a valid answer.
6. The report table and the limitation wording are committed before the session: "One listener (the owner), blind,
   45 s excerpts, counts only, no inference; not evidence about other listeners. The listener designed the system and
   knows that two builds are compared."
Not adopted: repeated swapped pairs and a synthetic garbage anchor (they would add trials to a fixed 60 minutes).
