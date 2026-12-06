# Feature Specification: Multi-key UI and CLI: key list, caps and rollover log

**Feature Branch**: `feat/mg-688-872-keys-roles-probes`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-872. Multi-key UI and CLI: `midigenesis_ws studio keys list|add|remove|caps` over the MG-871 key ring, a studio keys panel and the rollover log; add reads the key from the clipboard or standard input, never the command line, never echoed; output shows labels and amounts, never key text; per-key cap never above 200 USD without the explicit owner flag; the combined cap is never changed; --json follows mg.studio.cli/1; panel has keyboard equivalents and works offscreen. Tests: cli.r6_studio_keys, cli.r6_studio_keys_redaction, gui.r6_keys_panel."

## Context

MG-871 added a key ring of up to five labelled Claude keys in secure credential storage with per-key caps (default 200 USD), the combined Round 6 cap of 491.711733 USD and an announced rollover. People and experiment scripts now need to manage that ring: list the keys with what each has spent and has left, add and remove keys, set lower caps, and read the rollover log. This feature adds the `studio keys` command family to `midigenesis_ws` and a keys panel in the studio. Nothing here contacts a provider.

## Clarifications

### Session 2026-12-06

- Q: How is a key given to `keys add`? → A: Only through standard input (`--key-from stdin`) or the clipboard (`--key-from clipboard`). Any `--key` option is refused before anything runs (exit 2, `studio.keys.key_on_command_line`) and its value is never printed. The key is never echoed.
- Q: Which exit codes? → A: Only the R6-061 table: 0 ok, 2 usage, 3 io, 4 parse (damaged ledger), 5 validation (bad label, bad key shape, bad cap number), 7 refused (cap above 200 USD without the owner flag, a sixth key, duplicate or unknown label, combined-cap change, cap below spent, no key store in this host). No new codes.
- Q: Can the combined cap be changed? → A: No. Any request to change it (`--combined-usd`) is refused (exit 7, `studio.keys.combined_cap_fixed`).
- Q: What does the rollover log show? → A: Time, from label, to label, reason and spent per key of every MG-871 record; `keys list` includes it and the panel shows it.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; tests use a scratch credential target (`MidiGenesis/test/<id>/ring/`) and fake keys only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Manage keys from the command line (Priority: P1)

An experiment runner adds three keys under labels, lists them with spent, remaining and cap per key, the active key and the combined cap, lowers one cap, removes a key and reads the rollover log, all as `mg.studio.cli/1` JSON.

**Why this priority**: Paid Round 6 runs need the keys in the ring before they start, scripted and verifiable.

**Independent Test**: `cli.r6_studio_keys` (through `midigenesis_ws` on a scratch credential target and a scratch ledger).

**Acceptance Scenarios**:

1. **Given** an empty ring, **When** `studio keys add k1 --key-from stdin --json` runs with a fake key on standard input, **Then** it exits 0, the result names label `k1`, cap 200 USD and active `k1`, and the key is in secure storage under the scratch target.
2. **Given** three keys, **When** `studio keys list --json` runs, **Then** it exits 0 and lists each label with `cap_usd`, `spent_usd`, `reserved_usd`, `remaining_usd`, `active`, `exhausted`, `removed`, `credential_present`, plus `combined_cap_usd` 491.711733, `combined_spent_usd`, `combined_remaining_usd` and the `rollovers` log.
3. **Given** a key, **When** `studio keys caps k1 --cap-usd 50` runs, **Then** it exits 0 and the cap is 50 USD; **When** `--cap-usd 250` runs without `--owner-override`, **Then** it exits 7 (`keyring.cap_above_default`) and nothing changes; **When** it runs with `--owner-override`, **Then** it exits 0.
4. **Given** any ring, **When** `studio keys caps --combined-usd 600` runs, **Then** it exits 7 (`studio.keys.combined_cap_fixed`) and the combined cap stays 491.711733 USD.
5. **Given** a key with spend, **When** `studio keys remove k2` runs, **Then** it exits 0, the credential is deleted, and `keys list` still shows `k2` as removed with its spend counted in the combined spend.
6. **Given** five keys, **When** a sixth is added, **Then** it exits 7 (`keyring.too_many_keys`) and no credential is stored.
7. **Given** `studio keys add k1 --key <text>`, **When** it runs, **Then** it exits 2 (`studio.keys.key_on_command_line`) and the text appears nowhere in standard output or standard error.
8. **Given** an empty standard input or a malformed key, **When** `keys add --key-from stdin` runs, **Then** it exits 5 with the credential shape code and stores nothing.
9. **Given** `midigenesis_studio_core` (no key store), **When** `keys add`, `keys remove`, `keys caps` or `keys list` without `--ledger` runs, **Then** it exits 7 (`studio.host.no_key_store`); `keys list --ledger FILE` reads that ledger only, with `credential_present` false for every key and a warning.
10. **Given** a scripted MG-871 rollover recorded in the ledger, **When** `keys list --json` runs, **Then** the log shows its time, from, to, reason and spent per key.

---

### User Story 2 - No key material in any output (Priority: P1)

Whatever the person does with `studio keys`, no key text appears in standard output, standard error, JSON output, logs or the ledger.

**Why this priority**: Owner rule and constitution privacy rule.

**Independent Test**: `cli.r6_studio_keys_redaction` (planted-key scan over every stdout, stderr, JSON envelope, the ledger file and the run log of a full add/list/caps/remove session, including failures).

**Acceptance Scenarios**:

1. **Given** planted fake keys added through standard input, **When** every keys command (successes and refusals) has run, **Then** no planted key nor any 8-character run of one appears in any captured stdout, stderr, JSON envelope, the ledger file or the log; a positive control finds a planted key in a control text.

---

### User Story 3 - Keys panel in the studio (Priority: P2)

A person opens the keys panel and sees each key's label, spent, remaining and cap, which key is active, the combined cap and the rollover log; every action (refresh, add from clipboard, remove, set cap) has a keyboard path and a screen-reader name.

**Why this priority**: The studio is the person's main surface; the CLI covers scripted runs first.

**Independent Test**: `gui.r6_keys_panel` (offscreen).

**Acceptance Scenarios**:

1. **Given** a ring with a scripted MG-871 rollover, **When** the panel loads it, **Then** it shows one row per key with spent and remaining amounts and the active key marked by text (not only colour), and the rollover log lists the record.
2. **Given** the panel, **When** it is driven by keyboard only, **Then** every action is reachable by a shortcut or tab order and each control has an accessible name.
3. **Given** the panel's add action, **When** the clipboard holds a fake key, **Then** the key is stored under the given label and the clipboard text is not shown anywhere in the panel.

### Edge Cases

- A label shaped like a key (`sk-...`) is refused (exit 5) without echoing it.
- `keys remove` of an unknown label exits 7 (`keyring.unknown_label`).
- A cap below what the key has spent or reserved is refused (exit 7, `keyring.cap_below_spent`).
- A damaged ledger file exits 4 (`keyring.ledger_corrupt`) and is not changed.
- A credential write that succeeds while the ledger write fails is rolled back (credential removed), exit 3.
- `--key-from clipboard` with an empty clipboard exits 5 (`cred.empty`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio keys list|add|remove|caps` MUST be registered studio commands with catalog records, `--json` output in the `mg.studio.cli/1` envelope and exit codes from the R6-061 table only.
- **FR-002**: `keys add <label>` MUST read the key only from standard input or the clipboard (`--key-from stdin|clipboard`), never from an argument or option; a `--key` option MUST be refused before anything runs, without printing its value.
- **FR-003**: No command output, error, log or file MUST contain key text; amounts MUST be shown in USD with six decimals and labels only.
- **FR-004**: `keys caps` MUST refuse a per-key cap above 200 USD unless `--owner-override` is given, MUST refuse caps at or below 0 and below spent plus reserved, and MUST refuse every change of the combined cap.
- **FR-005**: `keys remove` MUST delete the credential and keep the key's spend history in the ledger.
- **FR-006**: `keys list` MUST show the rollover log (time, from, to, reason, spent per key).
- **FR-007**: The keys commands MUST work without a song (no `--project` needed) and MUST take the ledger path from `--ledger FILE` or the host default (outside every workspace).
- **FR-008**: The studio MUST offer a keys panel with per-key spent, remaining and cap, the active key (marked by text), the combined cap and the rollover log; every action MUST have a keyboard path and an accessible name; the panel MUST work offscreen.
- **FR-009**: Hosts without a secure credential store MUST refuse `keys add`, `keys remove`, `keys caps` and `keys list` without `--ledger` (exit 7, `studio.host.no_key_store`); `keys list --ledger FILE` MAY read that ledger there (read-only, `credential_present` false, with a warning), so the catalog examples behave the same on both hosts.
- **FR-010**: Every new command MUST be listed in the command catalog, the studio action audit coverage map and the regenerated catalog documents.

### Key Entities

- **Keys list result**: per key label, cap, spent, reserved, remaining (USD), active, exhausted, removed, credential present; combined cap, spent and remaining; rollover log.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All ten command scenarios of User Story 1 give the stated exit codes and results.
- **SC-002**: The planted-key scan finds 0 occurrences of key material across every captured output of the keys session.
- **SC-003**: The panel shows the scripted rollover and every key's amounts; 100% of its actions have a keyboard path and an accessible name.
- **SC-004**: The three named tests pass.

## Assumptions

- The test credential target is selected for `midigenesis_ws` by the environment variable `MIDIGENESIS_KEYRING_TEST_PREFIX`, accepted only when it starts with `MidiGenesis/test/` (so it can never redirect production keys elsewhere).
- Clipboard reading in tests is exercised in process (panel test and a host double); the CLI tests use standard input so no test touches the person's real clipboard.
- The ledger default is the MG-871 default path; tests always pass `--ledger` in a scratch folder.
