# Start sheet for the song-format comparisons X3 and X4

Written 2026-12-23 (EST), group R113. Nothing was sent. Values were read in the plan files, the frozen protocol and the code of 5a4c65af3e.

**State on 2026-12-23, 13:21 EST: approved and prepared; it starts on Thursday 24 December, 16:00 EST at the earliest, after Music's songs.**
- The owner said yes on 23 December, about 13:19 EST: "yes to all as recommended" (question 2 of `owner-yes-no-1223.md`).
- Steps 1 to 4 were rehearsed at 13:20 EST in `research-r/x34-rehearsal-1223`: all files unchanged, no key, Claude Code 2.1.355, the four plan hashes and the order as below, "nothing was sent".
- Step 5 is done: the addendum is dated 13:21 EST, with the hashes of the two table scripts. The file is now b398563f59dc593e1fb16ab4dff512d5c685684d76e878955b3326aaaf086e86 (977 lines).
- The X3 plans were compared with the ones approved for 954f71a85c: only the model, the version of Claude Code and the label made from them differ.
- **Left for Thursday:** steps 1 to 4 again, because the version can change until then, then step 6.

`L…` is a line of the protocol `steer-dialogue/research-x-plans.frozen.md` (d47fdcf8…). From L756 on it is a line of `research-r/xplans/x34-version-5.6-2026-12-22.md` (b398563f…; before the last addendum 6ba76f1c…): the same text plus the dated addenda.

## 1. What the owner says yes to
1. 76 songs are sent once each: X3 has 24 funk and 12 industrial songs, X4 has 20 funk ideas written with each of two format sheets.
2. They run on the Claude subscription through Claude Code; no API money is spent.
3. The model is Opus 5.6 with effort "high", which nobody has measured on these requests.
4. The caps are 71 (X3: 36 funk, 35 industrial) and 60 (X4: 30 per sheet) dollars of usage value, and sending stops at 100% of the week. A cap may end a part early.
5. The start is Thursday 24 December, 16:00 EST at the earliest, after Music's songs, and only with the four plan hashes in step 4.

## 2. The steps, in order
Use a plain Git Bash window, not one inside Claude, and keep it open. Somebody stays with the run (L58). If a step prints something else: **stop, send nothing, tell research.**
```bash
T=C:/GIT/MidiGenesis-tmp; S=$T/studio-5a4c65af3e; B=$S/bin/midigenesis_ws.exe; P3=$T/f-programme/X3-plan-5a4c65af3e; P4=$T/f-programme/X4-plan-5a4c65af3e
unset ANTHROPIC_BASE_URL MG_BUILD_TOKEN_DIR; CHECK=$T/research-r/runs113/r113-check-songs.py; GATE="MG-1807/20261223T064613Z"
```
**Step 1. Program and plans unchanged.** Must print `0` three times, then `d3015e1c…`.
```bash
for d in $S $P3 $P4; do (cd $d && sha256sum -c SHA256SUMS 2>&1 | grep -vc ': OK$'); done; sha256sum $S/SHA256SUMS
```
**Step 2. No key, no quiet window.** Must print nothing. The program refuses these variables, `ANTHROPIC_BASE_URL` too. If QUIET exists, wait.
```bash
env | cut -d= -f1 | grep -i -E 'ANTHROPIC_|OAUTH_TOKEN|CLAUDE_CODE_USE_|AWS_BEARER'; ls C:/GIT/MidiGenesis/.claude/worktrees/build-tokens/QUIET 2>/dev/null
```
**Step 3. Version.** `claude --version` must print `2.1.355`. Another version means new plans, a new dry run and new hashes for the owner.
**Step 4. Copies and dry run.** The plan folders stay as they are. **Never run their `make.sh`: it deletes the plan first.** Must print the four hashes below, "nothing was sent", and for X4 the order `9e7bc51676b8d224ff63cb9aa75896cd1d952c775eb38e10a41ab7b7ea85e491` (40 positions).
```bash
R3=$T/f-programme/x3-continuity-$(date -u +%Y%m%dT%H%M%SZ); R4=$T/f-programme/x4-sheet-pilot-$(date -u +%Y%m%dT%H%M%SZ)
mkdir $R3 $R4 && cp -r $P3/work/pinned/. $R3/ && cp -r $P4/work/. $R4/ && echo "$R3 $R4"
cd $R3; for g in funk industrial; do $B factory run --arm $g/arm.json --pool $g/pool.json --run runs/legacy-exact-$g --dry-run | grep -E '^plan sha256|^cap|^nothing'; done
X4="--plan x4-interleave.json --out order --order x4-order.json --purpose study --protocol-sha256 d47fdcf8495ab2be26c997091fc93e91ba8f21e8871be6409f75bf9ab82ff67b --pin-lock-sha256 de5d01fc4d092234db7d87445fb92eda7f1000f353fb2ed36a8f9bc03a79cd2a"
cd $R4; $B factory interleave $X4 --dry-run
```
| Part | Songs, cap | Plan hash |
|---|---|---|
| X3 funk | 24, 36 | e91e6d627f296e7d95e9b5104f1cbe112c674d88378fd8d64370d8f5a81cd20a |
| X3 industrial | 12, 35 | b1771466f47760b37db57b0d6bc73af1c80c06fa62449287742749e44176db3d |
| X4 CHART 2 | 20, 30 | b77df471f2473ff71b05ee993c8b085f8d4673af4b074b2ba8a0f0d732b1f85d |
| X4 CHART 3 | 20, 30 | 1fdc35ccffe499095e309811280df171b9a59237cf87b3d7158cc82295c49b88 |

**Step 5. Addendum: done on 2026-12-23, 13:21 EST; not to be repeated.** The text in the file also has the dates, a line on rulings 263 and 264, and the script hashes. The instruction was: research pastes this at the end of `x34-version-5.6-2026-12-22.md` (after L960), fills in the time and notes the file's new hash. The frozen file is not touched, so no plan hash changes.

> **Addendum, [date, time] EST: X3 and X4 on the gated build 5a4c65af3e (research).** Written before any song of these plans was sent; it holds for every arm. Plan hashes, order and caps: `x3-x4-start-sheet.md`, step 4.
> **Version and model.** The approval of 18 December 2026 and L357 and L569 name Claude Code 2.1.332 and Opus 5.5. Decision 314 of 19 December 2026 replaced the version: it is not fixed, it is recorded per song. Decision 354 of
> 22 December 2026 replaced the model: Opus 5.6. L71 and L388 now mean claude-opus-5-6. The other conditions of 18 December stay: attended, no resend, no silent switch, QUIET checked first. That approval does not cover the new
> plan hashes; the owner's yes of [date, words] does. The version is read right before the first song. Another version means a new dry run and new hashes for the owner. A change during the batch stops it (L72).
> **Settings.** Effort "high" is really passed. The weekly stop is 100% (instead of 79%, L63). `allow_continuation` is left out. Old and new X3 replies are checked with the same midigenesis_ws.exe (5564728a…). "Accepted" means no error in that check; the rules version is reported.
> 1. **Several pieces.** A reply joined by the program without a continuation is judged like any other, on `joined.txt`, whose hash must equal `joined.sha256`. A held join is not accepted. Nobody joins by hand. Second reading: only one-piece replies count as accepted.
> 2. **Complete reply after the time limit** (`reply_kept = complete_after_end`): uncertain, no song, although the program says "replied". Second reading: these replies are judged.
> 3. **Cut at the length limit** (class `truncated`, `continued` or `limit_reached`): `cutoff`, not accepted, stays in the denominator. Second reading: without these songs (in X4 without their pairs). If the conclusions differ, the length limit decides the result.
> 4. **Time limit:** 3600 s for all, unchanged after the first song. The cost per song is not supported by any measurement.
> 5. **Safety check** (any value in `safety_stop`, or class `refused_by_model`): `refusal`, not accepted, not sent again; `accept-retry` is not used.
> 6. **Repeats by Claude Code itself.** This build cannot limit them: Claude Code's own default holds (up to 10). Every stream is searched for `api_retry` lines. A song with one is uncertain and counts as a failure, also when a reply came. Second reading: these replies are judged. For the older 400 songs their number is not known.
> 7. **Not sent.** In X3 a song that was not sent stays in the denominator (L298); a second figure uses only the songs sent. In X4 its pair is listed and left out (L521-523). All numbers are given per arm; each second reading changes one rule only.

**Step 6. Consent**, after the owner's yes to these hashes. Write the owner's words and the time into `CONSENT-NOTE.txt` in both folders. Each command must print "consent recorded". It holds 24 hours; after that the same command again.
```bash
cd $R3; $B factory consent --run runs/legacy-exact-funk --plan-sha256 e91e6d627f296e7d95e9b5104f1cbe112c674d88378fd8d64370d8f5a81cd20a
$B factory consent --run runs/legacy-exact-industrial --plan-sha256 b1771466f47760b37db57b0d6bc73af1c80c06fa62449287742749e44176db3d
cd $R4; $B factory consent --run runs/sheet-chart2 --plan-sha256 b77df471f2473ff71b05ee993c8b085f8d4673af4b074b2ba8a0f0d732b1f85d
$B factory consent --run runs/sheet-chart3 --plan-sha256 1fdc35ccffe499095e309811280df171b9a59237cf87b3d7158cc82295c49b88
```
**Step 7. Send in small portions.** Repeat step 2 and `claude --version` before every portion. First song alone (`N=1`), then `N=4`. After each portion the check must say "go on".
```bash
cd $R3; G=funk; N=1      # when all 24 are sent: G=industrial, again N=1 first
$B factory run --arm $G/arm.json --pool $G/pool.json --run runs/legacy-exact-$G --jobs $N --cap-cells $N --auto-usage --gate-ref "$GATE"; python -I $CHECK runs/legacy-exact-$G
cd $R4; M=1              # X4: M=1 for the first two songs, then M=2, one pair per call
$B factory interleave $X4 --cap-cells $M --auto-usage --gate-ref "$GATE"; for r in runs/*; do python -I $CHECK $r; done
```
- Normal end of a portion: `paused factory.cap`. All sent: `done`, or `incomplete` with open songs. **Never use `rerun`** (L65-66).
- `paused factory.usage_unknown`: no usage figure, nothing sent. Music's notes say that `claude -p /usage` shows no weekly figure since about 10:50 on 23 December. Then type the figure before every single song:
  `$B factory usage --run runs/… --five-hour 0 --weekly W` (X4: for both sheets), and send without `--auto-usage`, one song per call (X3: N=1, X4: M=1). The normal end is then `paused factory.usage_unsettled`. **Typed figures switch the real cap off:** the program then counts each song at 1.193 or 2.318. Stop a part yourself when the check's "usage value" plus that number would pass its cap.
- **Is the weekly figure right?** (added 2026-12-23, 13:24 EST, from Music's notes) At 13:21 `claude -p /usage` showed figures again (17% of the week). Earlier that day it showed none, and before that 0% while the finished songs reported 8 to 9%. So a missing line or a 0 is not trusted: after each song compare it with the last `rate_limit_event` in that song's `stream.jsonl`, and use the higher one. No extra short call is sent to read the figure: the owner's yes covers the 76 songs and nothing else.
- **Don't add `--quiet-dir`.** The program waits while a file `gate.lock` exists, and that file stays there after every gate. X4 doesn't look for QUIET at all, so step 2 is the only guard.

**Step 8. Stop for good** (`$B factory stop --run runs/…` for each part; the songs not sent are "not run") when:
- the check says STOP: another model, version or effort, a tool or plugin loaded, a second attempt. **The program doesn't stop by itself for another model or a loaded plugin**, and in X3 it doesn't see a new version within a portion;
- Claude refuses a song for a usage limit (L64-65). The program would go on after the reset; the protocol doesn't allow it. A pause before a send, at 95% of five hours, may be resumed (L58-61);
- `factory.cap_usd`: that part ends (L334). In X4 the program then ends both sheets.

**Step 9. What is recorded.** Per song `cells/NNN/attempt-1/`: `record.json` (state, class, version, model, effort, cost, times, order), `stream.jsonl`, `reply.txt`. Keep both folders and the check's printouts; only hashes go into Git. Report within 24 hours after the last song (L394).

## 3. Outcomes and how each counts
The first line that fits decides. "No" means: not accepted, stays in the denominator (L297-298). In X4 "no" is a failed idea (L497-499, L728-732).

| What the record says | Status for the script | Main result | Second reading | Protocol |
|---|---|---|---|---|
| never sent, or a refusal with proof that nothing was dispatched | `not_run` | X3 no; X4 pair left out | X3: only songs sent | L64-65, L80-81, L298, L521-523 |
| usage limit (`spend`, `rate_limit`), except `cli.overload` (ruling 264) | `refusal` | no, batch ends | none | L64-66 |
| safety check or refusal by the model | `refusal` | no | none | L70 |
| `truncated`, `continued`, `limit_reached` | `cutoff` | no | without these songs | L67, L80-81 |
| an `api_retry` line, also with a reply | `uncertain` | no | reply judged | L67-69, L77 |
| time limit, no result line, server or network error, `cli.overload`, turn or dollar limit, unsaved file, broken stream line, cancelled (ruling 264) | `uncertain` | no | only replies kept after the limit are judged | L67-69 |
| pieces that could not be joined (`factory.seam_unresolved`) | `invalid` | no | the same | L80-81 |
| empty reply; another model or effort; a loaded plugin, hook, skill or command; an API key; no start event | `invalid` (rulings 263, 264) | no, all but the empty reply stop the batch | none | L71, L80-81, L959 |
| a reply with another version of Claude Code | `ok` | judged, the batch stops (ruling 264) | the same | stop rule 7 |
| joined reply | `ok` | judged | no | L297 |
| one-piece reply | `ok` | X3: accepted by the check. X4: also no export error | the same | L297, L728-732 |

## 4. The analysis, fixed before a result is seen
- **Script:** `python -I x34_analysis.py x3 TABLE` and `… x4 TABLE` in `research-r/xplans` (8117388b…, equal to the pin lock). X3 table: dialect, cell, status, check_accepted, hist_check_accepted. X4 table: pair, arm, status, check_accepted, export_errors.
- **X3:** accepted share for funk and for industrial with its exact 95% interval, the archived share, and the two-by-two table of new against archived. No test (L297-306). Only "similar" or "different", never why.
- **X4:** two-by-two table of failed ideas, difference CHART 3 minus CHART 2 with its Newcombe interval, and the rule: CHART 2 only if it fails strictly less often, a tie goes to CHART 3 (L503-508).
- **Check, for new and archived replies:** `$S/bin/midigenesis_ws.exe studio chart check FILE --dialect funk --json` (or industrial), field `accepted`. (Corrected 2026-12-23: `midigenesis.exe` has no `studio` command. The exports use `midigenesis.exe`, 210ecea6….) The 36 archived replies are in `f-programme/parity400b/parity-400.songs/<genre>/<song>/attempt-1/reply.txt`.

**Missing:**
1. Done: `x34_checks.py` (d3c288b7…) and `x34_tables.py` (bb411b69…), see `x34-tables-script.md`. Both hashes are in the addendum.
2. Settled in ruling 263: an "export error" in X4 (L732) is `factory.build.failed` or `factory.build.nothing_written` from `factory post`, or any export message with the severity "error". The judge's reasons don't count.
3. `factory record from-cell` for X4 needs `--pool x4-pool.json` and copies of `x4-chart2.json` and `x4-chart3.json` in `runs/`. It can't read X3's stored ideas (MG-4228 is open); X3 needs only the check.

## 5. Disagreements, and what is not confirmed
- **Repeats:** `x3-x4-on-batch-p.md`, point 6, says the limit is 0. This build sets none and removes the variable from Claude Code's environment (MG-4369 is not in it). Step 5 corrects that; ruling 260 allows it.
- **Model, version, 79%:** the frozen text (L63, L71, L357, L388, L569) against plan and page; settled by the addendum. L920 says that a new version needs no new consent; the ruling of 23 December is stricter, and this program refuses another version anyway.
- **After a usage limit:** the page says that the run goes on with the songs not sent. L64-65 say they are "not run". The protocol wins.
- **`limit_reached`** is missing on the page as a length cut. It has happened to other songs. **System text:** L384-385 name 557edda8 and 1ee6769d, the plan has 157e4026 and b298ac24: the same text without its last line break (checked).
- **Time and cost:** X4 sends one song at a time, not four (L533: 86 minutes). The caps allow 1.50 per funk and 2.92 per industrial song on average. For scale: Opus 5.6 at "max" took 36 minutes and 6.34 per funk song (median of 531), without an effort setting 4 minutes and 0.64 (5 songs). Claude Code's guide gives "medium" as the default for Opus 5.6 (read in a summary of the page), so "high" lies probably between the two. It is not measured. **At a cost near "max" a funk part would end after five or six songs.** X4 can take from about 3 hours to a whole day.
- **Not confirmed:** the commands were read in the code, not run; whether `--auto-usage` works on the day; whether shared figures from finished songs keep it going; that Music is done by then. Work files: `C:/GIT/MidiGenesis-tmp/research-r/runs113/`. The check script was tried on old records only: it finds the 3 known repeats among 100 songs.
