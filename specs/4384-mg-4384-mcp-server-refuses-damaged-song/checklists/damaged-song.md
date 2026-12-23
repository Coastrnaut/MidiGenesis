# Damaged song Checklist: MG-4384 the MCP server refuses to write into a damaged song

**Purpose**: unit tests for the requirements on refusal parity with `midigenesis_ws`, reading on a damaged song, the byte
guarantee, the recheck before a write, grants, privacy of the words, planted faults and the public page
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reader judged the requirement-quality question met; it does not mean the work is
done. Every box is left open for the reader; the notes in brackets are the author's.

## Requirement Completeness

- [ ] CHK001 - Are all song-writing tools of this server named, and is the rule for any later one stated? [Completeness, Spec §FR-002] (author: four named plus "any other tool of the write class")
- [ ] CHK002 - Is the moment of the start check defined relative to the lock and the first request? [Completeness, Spec §FR-001, Contract] (author: after the lock, before the first request)
- [ ] CHK003 - Are the start-up line's words for a damaged song specified exactly? [Completeness, Spec §FR-005, Clarifications] (author: `read-only (saving stopped: CODE: words)`)
- [ ] CHK004 - Is the reply shape of `song.info` on a damaged song specified (field names)? [Completeness, Contract] (author: `saving_stopped` {code, message})

## Requirement Clarity

- [ ] CHK005 - Is "the same words as midigenesis_ws" pinned to one observable text (which command, which part of its output)? [Clarity, Spec §FR-002, SC-002] (author: the text `midigenesis_ws command` prints after `error: `)
- [ ] CHK006 - Is "no byte of the song folder changes" clear about the lock file, which the writer takes and releases as today? [Clarity, Spec §FR-006] (author: the stored files, the database and its side files; the lock as today)
- [ ] CHK007 - Is "reading tools" defined by a rule and not only by examples? [Clarity, Spec §FR-004] (author: the read-class tools; four named)

## Requirement Consistency

- [ ] CHK008 - Do the clarification (start and refuse) and US1 scenario 3 (start-up line) agree with FR-002 and FR-005? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Is the list of refused tools the same in spec, research and contract? [Consistency, Spec §FR-002, Research R3, Contract]
- [ ] CHK010 - Are the check's states (ok, problems, unknown, low space) the same in the edge cases and the data model? [Consistency, Spec §Edge Cases, Data model]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is damage that appears after start covered with its own requirement and scenario? [Coverage, Spec §FR-003, Edge Cases]
- [ ] CHK012 - Is a song that becomes intact again during a run covered (does writing resume)? [Edge Case, Data model] (author: yes, at the next passing check, as midigenesis_ws)
- [ ] CHK013 - Is the read-only server (no grant) on a damaged song covered, including `song.info`? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the order between the held-song refusal and the damage check stated? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the MG-4050 history part placed: absent on main, part of the same check after its merge? [Dependency, Spec §Edge Cases, Research R1]

## Non-Functional and Privacy

- [ ] CHK016 - Is it stated that the words carry no stored record bytes or note content? [Privacy, Spec §FR-008]
- [ ] CHK017 - Is the cost of the check bounded (once at start, once per writing call, never on reading)? [Performance, Plan §Technical Context]
- [ ] CHK018 - Is it stated that the grants are narrowed and never widened, and that nothing is sent over a network? [Security, Plan §Constitution Check]

## Acceptance Criteria and Planted Faults

- [ ] CHK019 - Does each acceptance scenario name a planted fault that makes its test fail? [Measurability, Spec §SC-005, Quickstart]
- [ ] CHK020 - Can SC-002 (same code and words in 2 of 2 grants) be measured without reading code? [Measurability, Spec §SC-002]

## Documentation

- [ ] CHK021 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (author: docs/cli/README.md, the midigenesis_ws_mcp paragraph; it changes)

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
