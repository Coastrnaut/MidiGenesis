# Damaged song Checklist: MG-4384 the MCP server refuses to write into a damaged song

**Purpose**: unit tests for the requirements on refusal parity with `midigenesis_ws`, reading on a damaged song, the byte
guarantee, the recheck before a write, grants, privacy of the words, planted faults and the public page
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reader judged the requirement-quality question met; it does not mean the work is
done. Every box is left open for the reader; the notes in brackets are the author's.

## Requirement Completeness

- [x] CHK001 - Are all song-writing tools of this server named, and is the rule for any later one stated? [Completeness, Spec §FR-002] (author: four named plus "any other tool of the write class") -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002: four names and the class rule; server.cpp:360 checks the class (candidate_write, project_mutation).
- [x] CHK002 - Is the moment of the start check defined relative to the lock and the first request? [Completeness, Spec §FR-001, Contract] (author: after the lock, before the first request) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Contract "Start": after the lock, before the first request; mcp_main.cpp does it in that order.
- [x] CHK003 - Are the start-up line's words for a damaged song specified exactly? [Completeness, Spec §FR-005, Clarifications] (author: `read-only (saving stopped: CODE: words)`) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-005, clarification 3, contract; code writes the same words.
- [x] CHK004 - Is the reply shape of `song.info` on a damaged song specified (field names)? [Completeness, Contract] (author: `saving_stopped` {code, message}) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Contract: `saving_stopped` {code, message}.

## Requirement Clarity

- [x] CHK005 - Is "the same words as midigenesis_ws" pinned to one observable text (which command, which part of its output)? [Clarity, Spec §FR-002, SC-002] (author: the text `midigenesis_ws command` prints after `error: `) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Contract names the text after `error: `; SC-002 names a writing command and `merge --apply`.
- [x] CHK006 - Is "no byte of the song folder changes" clear about the lock file, which the writer takes and releases as today? [Clarity, Spec §FR-006] (author: the stored files, the database and its side files; the lock as today) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-006 names database file, lock and journal side files.
- [x] CHK007 - Is "reading tools" defined by a rule and not only by examples? [Clarity, Spec §FR-004] (author: the read-class tools; four named) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Read-class tools; four named.

## Requirement Consistency

- [x] CHK008 - Do the clarification (start and refuse) and US1 scenario 3 (start-up line) agree with FR-002 and FR-005? [Consistency, Spec §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK009 - Is the list of refused tools the same in spec, research and contract? [Consistency, Spec §FR-002, Research R3, Contract] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Spec, research R3 and contract agree. (tasks.md T003 still says "a tool named song.*", the older rule; code follows R3.))
- [x] CHK010 - Are the check's states (ok, problems, unknown, low space) the same in the edge cases and the data model? [Consistency, Spec §Edge Cases, Data model] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The data model holds "ok or an error with code"; the edge cases name each code.)

## Scenario and Edge Case Coverage

- [x] CHK011 - Is damage that appears after start covered with its own requirement and scenario? [Coverage, Spec §FR-003, Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK012 - Is a song that becomes intact again during a run covered (does writing resume)? [Edge Case, Data model] (author: yes, at the next passing check, as midigenesis_ws) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Last edge case and data model.
- [x] CHK013 - Is the read-only server (no grant) on a damaged song covered, including `song.info`? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: First edge case; code runs the check without a grant too.)
- [x] CHK014 - Is the order between the held-song refusal and the damage check stated? [Edge Case, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK015 - Is the MG-4050 history part placed: absent on main, part of the same check after its merge? [Dependency, Spec §Edge Cases, Research R1] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case and T019; write_check.cpp holds the history part now.)

## Non-Functional and Privacy

- [x] CHK016 - Is it stated that the words carry no stored record bytes or note content? [Privacy, Spec §FR-008] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-008.)
- [x] CHK017 - Is the cost of the check bounded (once at start, once per writing call, never on reading)? [Performance, Plan §Technical Context] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Plan, Performance Goals. (Time itself not measured: T023.))
- [x] CHK018 - Is it stated that the grants are narrowed and never widened, and that nothing is sent over a network? [Security, Plan §Constitution Check] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Constitution Check II and III.)

## Acceptance Criteria and Planted Faults

- [x] CHK019 - Does each acceptance scenario name a planted fault that makes its test fail? [Measurability, Spec §SC-005, Quickstart] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US2 sc. 3 (undamaged song as before) names no planted fault: quickstart says "none (control)", while SC-005 says EACH scenario has a test that fails when its fault is planted back. Repair: in SC-005 "each scenario except) -> right on second look, reader GG F6 at cb20c0ca80 (spec/mg-4384-mcp-damaged-song), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md
- [x] CHK020 - Can SC-002 (same code and words in 2 of 2 grants) be measured without reading code? [Measurability, Spec §SC-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Two texts are compared.)

## Documentation

- [x] CHK021 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (author: docs/cli/README.md, the midigenesis_ws_mcp paragraph; it changes) -> right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/cli/README.md:4990-4999 and docs/mcp/README.md:279-281; both change and are true of the code (class rule, start-up line, saving_stopped, read tools). A third sentence of docs/cli/README.md, "Without the grant it ope

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
