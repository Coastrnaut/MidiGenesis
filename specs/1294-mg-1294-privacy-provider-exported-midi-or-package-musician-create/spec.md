# Feature Specification: Realising a score to MIDI never contacts a provider (MG-1294)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1294-mg-1294-privacy-provider-exported-midi-or-package-musician-create`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1294 Privacy/provider: exported MIDI or package, musician: create (source CAP-0008, unit CX016-0064;
nearest MG-202, MG-432), started under owner decisions 311 and 323. AC-1: realise score offline without provider
service: playable song.mid and zero provider contacts during the same realise operation. Test
`backlog.cap_0008.ac01_realise_score_offline_without_provid` [fail: realise writes a playable MIDI but one provider
request is sent (counted by the egress probe)].

## Background

A musician turns a song (an MGL score or a stored workspace song) into a Standard MIDI File with the studio command
`studio snapshot --input <song> --out <dir>/song.mid`. Realising a score is pure computation on this computer: the
notes come from the score and the deterministic engine. The product promises that this step never needs a model
provider. Today that promise holds by design (the realise path calls no provider), but nothing proves it in the host
where providers are actually available (the workspace host, which links the network transport and may hold a key and
a recorded consent). A later change that, say, asks a provider for a title or a check while realising would send the
musician's song outward without anyone noticing.

This feature adds the proof: the realise operation is run in the provider-capable host, with a provider configured and
reachable on this computer, and an egress probe counts every provider contact (transport attempts, host-name lookups,
network objects and connections to the stand-in server) during that one operation. The written file must be a playable
MIDI file and the count must be zero.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which realise route is checked? → A: The `studio snapshot` command run in the workspace host (`midigenesis_ws`
  studio host), the only realise route that links the network transport. The Qt-free `midigenesis` CLI and the Qt-free
  studio core host link only the core library, which the configure-time architecture guard already keeps network-free;
  they are not re-checked here.
- Q: Which inputs are realised? → A: Two: an MGL score file (realised from its plan with the default engine mode) and a
  workspace song (its head realised). Both must pass.
- Q: What does "a provider is available" mean in the check? → A: The most tempting set-up: a fake Claude key in a
  planted credential store, cloud consent recorded for the destination, and a stand-in provider server listening on
  127.0.0.1 that answers every request. Nothing outside this computer is ever reachable (MG_NO_LIVE_CALLS=1).
- Q: What does the egress probe count? → A: During the realise operation only (before/after deltas): guarded transport
  attempts (including policy refusals), system host-name lookups, network objects created, and connections accepted
  by the stand-in server. Any non-zero count fails.
- Q: What is "playable"? → A: The file is read back by the product's MIDI reader without error, has a header, at least
  one track with at least one note-on, ends every track with end-of-track, and its note-on count equals the realised song's
  note count (`result.notes`) when no overlap was rewritten, and is never below `notes - output.overlap_rewrites` otherwise.
- Q: How is the failure mode proven? → A: A planted route, built only in the test, that realises correctly and then
  makes one provider request to the stand-in server inside the same operation; the check must fail on it and name the
  counter that moved.
- Q: Ledger name versus acceptance text? → A: They agree (test name, input and failure mode); no mismatch.

### Session 2026-12-22 (clarify pass)

- Q: Are the album and package exports ("exported MIDI or package") covered too? → A: No; only the single-song realise
  (`studio snapshot`). Album export and portable packages are other operations; each would need its own id. Reversible.
- Q: Could the realise operation start a child process that contacts a provider outside the counted process? → A: Not
  today: the studio command host has no process-start hook and the snapshot path starts no process. The check stays
  in-process; a planted child-process route is out of scope (it would need a process-start counter, a separate id).
- Q: Does the egress probe also guard the MCP route? → A: No. The MCP host links the workspace's Qt library
  (mg_workspace_qt: Qt Core and Qt Sql) but no network library, so it has no transport to count (reason reworded
  2026-12-24 under the lead's ruling for research R161; the earlier answer said it links only the Qt-free MCP library).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Realise a score to MIDI with a provider set up, and nothing is sent (Priority: P1)

A musician who has connected Claude (key stored, consent given) realises a song to `song.mid`. The file plays in any
MIDI player, and no provider, local or remote, was contacted while it was made.

**Why this priority**: it is the acceptance item; realising is the step every exported MIDI or package starts from.

**Independent Test**: in the provider-capable host, with a planted key, recorded consent and a stand-in server on
127.0.0.1, run `studio snapshot` on a planted MGL score and on a planted workspace song; read back each `song.mid` and
compare the egress counters before and after.

**Acceptance Scenarios**:

1. **Given** a planted MGL score, a stored fake key, recorded consent and a listening stand-in server, **When** the
   musician realises it with `studio snapshot --input score.mgl --out <dir>/song.mid --json`, **Then** the command
   succeeds, `song.mid` is playable (as defined in the Clarifications), and every egress counter is
   unchanged and the stand-in server accepted no connection.
2. **Given** the same set-up and a workspace song, **When** its head is realised to `song.mid`, **Then** the same holds.
3. **Given** the same command run twice, **When** both files are compared, **Then** they are byte-identical (realising
   depends on the score only, never on provider state).

---

### User Story 2 - A realise route that sends one request is caught (Priority: P1)

**Why this priority**: without a planted failure the check could pass by counting nothing.

**Independent Test**: a test-only planted route that realises correctly and then sends one request to the stand-in
server during the same operation.

**Acceptance Scenarios**:

1. **Given** the planted route, **When** the check runs, **Then** it fails although `song.mid` is playable, and the
   failure names the counter that moved (transport attempts, and the stand-in server's connection count).
2. **Given** a planted route whose request is refused by the network policy before any connection, **When** the check
   runs, **Then** it still fails (a refused attempt is still a provider contact attempt).

### Edge Cases

- No key and no consent at all: realising still succeeds with zero contacts (the ordinary offline case; also checked).
- The output path already exists: the command's existing refusal applies; nothing is contacted either way.
- A score that fails validation: the command refuses with its existing code, writes no file, and contacts nothing.
- A workspace written before this feature: realised exactly as before (no stored field is added).
- Counters are process-wide; the check runs no other provider work at the same time (the test is serial).
- Child processes: none are started by realising; counting them is out of scope (see Clarifications).
- Album export and portable packages are out of scope (separate ids).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Realising a score or workspace song to a Standard MIDI File through `studio snapshot` in the
  provider-capable host MUST make zero provider contacts: no guarded transport attempt, no host-name lookup, no network
  object and no connection, whether or not a key, consent and a reachable provider exist.
- **FR-002**: The written `song.mid` MUST be playable as defined in the Clarifications.
- **FR-003**: The check MUST measure the counters over the realise operation alone (before/after deltas taken around
  the one command) and MUST fail on any non-zero delta, naming the counter.
- **FR-004**: The check MUST include a planted route that writes a playable file and sends exactly one request, and
  MUST fail on it; and a planted route whose one attempt the policy refuses, and MUST fail on it too.
- **FR-005**: The check MUST use only planted inputs, a fake key and a stand-in server on 127.0.0.1, with
  MG_NO_LIVE_CALLS=1; nothing leaves the computer, no real model is reached, and a mock never counts as a real model.
- **FR-006**: The fake key MUST never appear in the command's output, the test's output or any written file.
- **FR-007**: The realise command's output, schema and file bytes MUST stay unchanged (this feature adds a check, not a
  behaviour change); older workspaces and scores realise as before.
- **FR-008**: The check MUST be registered as `backlog.cap_0008.ac01_realise_score_offline_without_provid`.
- **FR-009**: The check MUST plant its key, consent and project only in its own work directory (an in-memory key ring
  and a redirected consent store); it MUST NOT read or write the person's real key store or consent store.

### Key Entities

- **Realise operation**: one `studio snapshot` command from argument parsing to the file being closed.
- **Egress probe**: the before/after deltas of the transport counters plus the stand-in server's accepted connections.
- **Stand-in provider**: a loopback server registered as a planted stand-in, answering like a provider.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both realise inputs produce a playable file with 0 counted provider contacts (all four counters and the
  connection count equal 0).
- **SC-002**: The planted one-request route fails the check in 100% of runs, naming the moved counter; the planted
  refused-attempt route fails too.
- **SC-003**: Two realisations of the same input are byte-identical.
- **SC-004**: The check finishes in under 2 minutes on the record platform (its duration is printed) and makes no
  connection outside 127.0.0.1.

## Assumptions

- The transport counters (MG-292) count every attempt of the single guarded transport, every system host-name lookup
  and every network object, and are the agreed oracle for "no network" in the studio tests.
- The workspace host's studio command family can be run in-process by a test (as the existing host tests do).
- Packaging (portable archive) and the studio window's export menu are not in scope; the window part would be a GUI
  split with its own id.

## Dependencies

- MG-292 transport counters, MG-3774 planted stand-in ports and MG_NO_LIVE_CALLS, MG-662 studio command host, the
  `studio snapshot` command (MG-891 engine modes), MG-202 composition state.
