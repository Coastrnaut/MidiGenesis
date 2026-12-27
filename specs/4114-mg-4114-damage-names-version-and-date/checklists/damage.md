# Damage Message Checklist: A damage message names the version and its date

**Purpose**: Unit tests for the requirements of MG-4114 (wording, placement, codes and exits, privacy, read-only)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
Defaults (no interaction): depth Standard, audience reviewer, focus wording and placement.

## Requirement Completeness

- [x] CHK001 - Are all places that show stored-object damage listed (command line, studio command/MCP, studio window)? [Completeness, Spec §FR-001] (reader W 2026-12-23: restore, compare and branch switch were missing; the spec now says the studio part covers opening a song only, and MG-4386 carries the other three; FR-001 names the song tools of midigenesis_ws_mcp --workspace DIR; for the reader) -> right on second look, reader GG item 26 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: FR-001 lists the places; the rest in Assumptions (reader acc0, 2026-12-23: right)
- [x] CHK002 - Is every field of the added words named (number, id, date, names, part, count)? [Completeness, Spec §FR-001, §FR-002] (met: Met: FR-001 names number, id, date, names and part; FR-002 the count.)
- [x] CHK003 - Are the damage codes the feature applies to defined? [Gap, Contract] (met: Met after fix: FR-001 now names the codes (`ws.blob.`, `ws.envelope.` with a hash), as the contract does.)
- [x] CHK004 - Is the case of an object no version uses specified? [Completeness, Spec §US2] (met: Met: US2 scenario 2 and FR-002 ("no version uses it").)

## Requirement Clarity

- [x] CHK005 - Is "version number" defined so the same version always gets the same number? [Clarity, Spec §Clarifications] (met: Met: clarification fixes the stored sequence number (research R1).)
- [x] CHK006 - Is "newest" defined unambiguously across branches? [Clarity, Spec §FR-002] (met: Met: clarification and FR-002 say highest number, any branch.)
- [x] CHK007 - Is the date format and time zone fixed? [Clarity, Spec §FR-001] (met: Met: `YYYY-MM-DD HH:MM:SS UTC` in FR-001 and the data model.)
- [x] CHK008 - Are the part names fixed words, with an order when one version uses the object twice? [Clarity, Data model] (met: Met: data model lists the five part words and their order.)
- [x] CHK009 - Is "uses" defined (which links count)? [Clarity, Spec §Clarifications] (met: Met: clarification defines uses (the version record or the parts it names).)

## Requirement Consistency

- [x] CHK010 - Do spec, data model and contract give the same word shape? [Consistency] (reader W 2026-12-23: three wordings of the part; now "its whole version record" in spec, data model and code; for the reader) -> right on second look, reader GG item 26 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: "whole version record" in spec, data-model.md, damage_context.cpp:25 (reader acc0, 2026-12-23: right)
- [x] CHK011 - Is the MCP place consistent with how MCP reaches stored songs (in-memory songs vs studio tools)? [Consistency, Research R6] (met: Met after the 2026-12-23 correction: the clarification, US1 scenario 3, FR-001 and research R6 name the song tools of `midigenesis_ws_mcp --workspace DIR` on its stored song. The first reason given here, the MCP studio tools, was wrong: no MCP server calls the studio command core.)
- [x] CHK012 - Does FR-003 (append only) agree with the contract's `; <words>` placement? [Consistency, Spec §FR-003] (met: Met: FR-003 appends; contract places the words after "; ".)

## Acceptance Criteria Quality

- [x] CHK013 - Are SC-001..SC-003 countable without reading code? [Measurability, Spec §SC] (met: Met: SC-001..003 are counts of places and changed codes.)
- [x] CHK014 - Does each place have a named planted fault (hash only) that its test must catch? [Acceptance, Spec §SC-004] (met: Met: SC-004 and the quickstart name the planted fault (hash only) for each test.)

## Non-Functional

- [x] CHK015 - Is content excluded from the words stated (no score or plan text; names are the person's own)? [Privacy, Spec §FR-004] (met: Met: FR-004.)
- [x] CHK016 - Is read-only behaviour stated, including that finding versions writes nothing? [Spec §FR-005] (met: Met: FR-005 and the contract's last line.)
- [x] CHK017 - Is the cost bound of finding the versions stated? [Performance, Spec §Edge Cases, Plan] (met: Met: edge cases and plan state one pass per report.)
- [x] CHK018 - Is the failure to list versions specified with fixed words? [Edge Case, Spec §Edge Cases] (met: Met: edge case "the versions using it could not be listed".)

## Notes

- `/speckit-implement` reads these markers and does not change them.
- [x] CHK019 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (docs/cli/README.md: the validate row, the health section and the MCP paragraph; and docs/guides/professional.md:210 for the studio's message since MG-4049) -> second look, reader GG item 26 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: the page right, the answer out of date; professional.md:210 added; open for a further look (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right: docs/cli/README.md:4511 and docs/guides/professional.md:210-214, true with dac42b2a15; backlog.mg_4114.ac01_studio_window still needs a green run) (reader acc0, 2026-12-23: right)
