# Feature Specification: Running studio work follows Offline (MG-4227)

**Feature Branch**: layer 1 (User Stories 1 and 3) on `fix/mg-4105-running-work-offline`, after MG-4104's fix 22930a03d1; layer 2
(User Story 2) on `fix/mg-4227-live-network`, cut from `feat/r7-g010-privacy` (MG-2335)
**Created**: 2026-12-22
**Status**: Draft
**Recording**: MG-4227 is recorded pass only when both layers are gated.
**Input**: Privacy fault found while checking MG-2335 against MG-4105. The AI song flow starts its generation run through the
window's composer session with the studio connection's provider handed in (MG-592), and a resumed run does the same. That run
uses role tool loops (up to 32 provider calls). When the person chooses Offline in the Models panel during that run, the run is
not ended: the composer session never noted the network settings such a run started with, and the connection's cancel stops only
the request in flight. The next role and the next tool round go out under the settings from the run's start. MG-4105's edge case
"MG-4071 already cancels and drops that kept chain" holds for the request in flight only. A factory run started from the studio's
Factory tab (the Ask view or the Run page) has the same gap: its Claude Code route is checked for Offline only when the run starts,
so its later sends go on. Lead additions: a second layer where every studio provider asks the person's current network settings
right before each send (MG-2335's live source), so a path nobody thought of still sends nothing while Offline; and a plain message
that Offline stopped the run, with the results that arrived kept.

## Clarifications

### Session 2026-12-22

- Q: When a studio factory run's send is refused net.offline, does the run stop there or go on refusing each later send? → A: Each
  later send is refused net.offline before any program starts; the factory runner's existing handling of a refused send decides
  what follows, and nothing refused is resent by itself when networking is on again (FR-006).
- Q: What happens to the results that arrived before Offline stopped a run? → A: They stay as they are today after a cancel:
  stored proposals stay pending until the person approves or rejects them; nothing is applied by itself (FR-002, FR-004).
- Q: Must a network change written by another window (no signal in this window) end a running song flow run? → A: Not in
  layer 1, which follows this window's Models panel as MG-4105 does; layer 2's check before each send refuses every request of
  such a run, so nothing is sent (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline ends the song flow's running generation (Priority: P1)

The person approved a plan in the AI song flow and the roles are generating on the studio's AI connection. The person chooses
Offline in the Models panel. The run ends at once: the request in flight is stopped, no further role or tool-loop request is made,
the proposals that arrived stay, nothing is resent, and the status says in plain words that Offline stopped the run and that the
results that arrived are kept.

**Independent Test**: offscreen studio window; a scripted mock model that holds its answer until cancelled or released (no
network, no key, not a real model) is handed to the window's composer session the way the song flow hands its connection; Offline
is chosen in the Models panel while the mock holds a request.

**Acceptance Scenarios**:

1. **Given** a run started with a handed-in provider is going, **When** Offline is chosen in the Models panel, **Then** the run ends
   within 10 seconds, the mock sees no further request, the proposals stored before stay, and the status says Offline stopped the
   run and the results that arrived are kept.
2. **Given** such a run is going, **When** the network settings are stored again unchanged, **Then** the run goes on and ends normally.
3. **Given** such a run is going, **When** the network settings change in another way that is not Offline, **Then** the run ends the
   same way and the status says the network settings changed.
4. **Given** a planted fault that leaves the handed-in path out of the check, **Then** scenario 1 fails (the run keeps going).

---

### User Story 2 - Every studio provider asks the current network settings before each send (Priority: P1)

However a run or a kept provider is held, the studio's providers ask the person's current network settings right before each
request. A provider made while networking was on, still held by some path after Offline was stored, refuses the next request with
net.offline and sends nothing.

**Independent Test**: offscreen studio window with an invented key built at run time in a memory store and a counting mock adapter
behind the real provider chain; a chain is built online, then Offline is written to the settings file with no signal; the next send
through the old chain is refused net.offline with 0 adapter calls.

**Acceptance Scenarios**:

1. **Given** a studio provider was built online, **When** Offline is stored and the old provider sends, **Then** it is refused
   net.offline and the adapter gets 0 calls.
2. **Given** the settings did not change, **When** the provider sends, **Then** it sends as today.

---

### User Story 3 - Offline stops a factory run started from the studio before its next send (Priority: P1)

The person started a factory run from the studio's Factory tab on Claude Code. The person chooses Offline. The run's next send is
refused with net.offline and starts no program; songs that were already made stay. Factory runs started from the command line are
not changed (they have no Offline switch, and running lanes must not be affected).

**Independent Test**: offscreen studio window with the Claude Code route connected to the stand-in program (never the real one),
every start of it counted; the Factory tab's route is made while networking is on, then Offline is chosen and the route sends: it
is refused net.offline and the stand-in is never started.

**Acceptance Scenarios**:

1. **Given** a factory route made by the studio while online, **When** Offline is chosen and the route sends, **Then** the send is
   refused net.offline and no program starts.
2. **Given** a factory route made without the studio (the command line), **When** it sends, **Then** it behaves as today.

### Edge Cases

- A run that started with no provider (offline generation) is not affected.
- A run that ended before the change is not affected; the next run reads the new settings.
- The stopped request ends as cancelled (uncertain, may be charged); it is never resent or offered again (MG-585).
- A factory call already running when Offline is chosen ends at its own end; only later sends are refused, and a refused send is
  never resent by itself.
- A network change written by another window does not end a song flow run by itself; layer 2 refuses each of its later requests.
- Consent is unchanged: a grant stays as it was.
- The headless studio host has no Offline switch in a window; it is named, not changed.
- User Story 2 needs MG-2335's live source; until that branch is merged, User Stories 1 and 3 are in effect alone.

## Requirements *(mandatory)*

- **FR-001**: A composer session run started with a handed-in provider (one the caller passes in instead of the window's own: the AI
  song flow's generation and a resumed run) MUST note
  the stored network settings at its start, as a run with the window's own provider does (MG-4105).
- **FR-002**: When the stored network settings change from those noted while such a run is going, the run MUST end as MG-4105 ends a
  run: the request in flight is cancelled, no further role or tool-loop request is made, what arrived stays, nothing is resent.
- **FR-003**: Equal network settings MUST NOT end the run.
- **FR-004**: When the new mode is Offline, the status MUST say "Offline stopped the run; the results that arrived are kept."
  followed by the cancel status; for any other network change it MUST say "The network settings changed while the run was going."
  (MG-4105's wording) followed by the cancel status.
- **FR-005**: Every AI provider the studio window makes MUST hand over the person's current network settings so that each request
  is judged against them right before it is sent (MG-2335's live source), and a request judged Offline MUST be refused net.offline
  (MG-4104's message), sent nowhere and never resent by itself. The studio's providers are those of: the AI connection (compose,
  the verbs, the song flow), the composer session, compose with a provider and compose with the local model (the composition
  wizard), the Models panel's connection test, and the Provider Studio's check.
- **FR-006**: A factory route made by the studio (the Factory tab's Ask view and Run page) MUST check the studio's stored network
  mode before every send and refuse net.offline, starting no program, while Offline is stored; a factory route made without the
  studio MUST keep today's behaviour.
- **FR-007**: Checks use scripted mocks or the stand-in program only, no key except one invented at run time, no network; a planted
  fault that leaves the handed-in path out of FR-001 is caught.
- **FR-008**: (Amendment of 23 December, layer 2) A call that is already running when the person's stored settings stop allowing
  it MUST be stopped, in every way out: the HTTP transport (Claude API, compatible HTTPS, LAN servers, LM Studio and the plain local
  listing and detection requests) reads the live settings about every 250 ms while it waits, and a studio factory send reads the
  studio's Offline check as often while its Claude Code program runs. The stop is a cancel (own PID only; what arrived stays and is
  never resent) reported net.offline. A planted fault that leaves the running watch out is caught.

## Success Criteria *(mandatory)*

- **SC-001**: A run with a handed-in provider ends within 10 seconds of Offline, with 0 further requests to the provider.
- **SC-002**: Equal settings: the run is not ended (1 of 1).
- **SC-003**: The status after Offline names Offline and says the results that arrived are kept (1 of 1).
- **SC-004**: An old studio provider used after Offline was stored with no signal sends 0 requests (1 of 1).
- **SC-005**: A studio factory route sends after Offline: refused net.offline, 0 program starts (1 of 1).
- **SC-006**: The planted fault of FR-007 is caught (1 of 1).
- **SC-007**: A held chat request, a held local listing and a hanging factory program are each ended net.offline within 10
  seconds of Offline with one connection or start only; an unchanged setting lets a slow answer arrive (FR-008, 1 of 1 each).
- **SC-008**: The planted fault of FR-008 (`MG_PLANT_4227_RUNNING_OPEN`) is caught (1 of 1).

### Lead decisions of 23 December (layer 2)

- Every request that leaves this computer carries the live settings source; the Claude batch route and the Claude key check
  included. Each request site is listed with its source or a written reason, and governance.connection_sites fails for a
  missing one (FR-009).
- The key check keeps MG-587's request-scoped setting (only the official origin); only an explicitly stored Offline, or
  settings that cannot be read, stop it.
- Looking for a model on this computer (loopback detection, the Models panel's local check) may stay local-only: it sends no
  song content, is refused for any address that is not loopback, and never follows a redirect. MG-589 makes opening the AI
  settings the person's request to look (src/gui/ai_settings_page.cpp, `detectLocalModel()` on open), so that stays.
- Settings that cannot be read while a call runs stop it (unknown is never allowed). A stopped request whose body had already
  left is reported net.uncertain_delivery (possibly charged, never resent), naming the live refusal.
- The Offline choice and the guide say: nothing leaves this computer; a model on this computer can still be found when you
  look for it.
- From MG-2335 (feat/r7-g010-privacy) this branch carries only 617a242b51, f61e12defd and 175093e9b0 (cherry-picked with -x as
  022747a3a9, 147ee276f5, 9693115209). A later merge of feat/r7-g010-privacy brings the same changes again; expect no conflict
  in netpolicy, llm, claude, claude_batch, localserver and provider_factory beyond identical lines.

- **FR-009**: Every place that builds a provider request MUST either set the live settings source or carry a written reason in
  tests/governance/connection-sites.txt; a missing one fails a check.

## Assumptions

- The Models panel's change signal is the one MG-4071 and MG-4105 use.
- The composer session in the window is the one the AI song flow generates through.
- MG-2335's live source (slot 1, `feat/r7-g010-privacy`) is merged before User Story 2's commit is built.
