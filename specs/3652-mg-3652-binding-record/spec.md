# Feature Specification: Binding record mg.binding/1 (MG-3652)

**Feature Branch**: `feat/mg-3657-factory-post` (group branch; spec folder `specs/3652-mg-3652-binding-record`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Ledger MG-3652 AC-1..AC-4; Music factory requirement F-7 (credit "none" until accepted; labels only through the
binding); safety review A3 (accept.py stays the acceptance tool; the refusal is product code).

## Background

A credited song today is a verdict file beside a chart and a MIDI, with nothing tying the three together: a verdict can be
copied next to a different MIDI, or survive a change of the acceptance constants. The binding record ties one accepted
result to the exact bytes, the rules and their constants, the build that produced it, the coverage receipt and the edit
trace, so any later credit step can refuse anything that does not match.

## Clarifications

### Session 2026-12-17

- Q: Which chart and MIDI does the binding name? → A: the contract's final pair (source and MIDI), with paths as the
  contract gives them and their sha256.
- Q: What exact bytes does verdict_sha256 cover? → A: the bytes of verdict.json as written: the verdict printed by the
  tool (canonical, indent 1) followed by a newline.
- Q: Does `--out` work with `--batch`? → A: no; `--out` is refused with `--batch` (one binding per accepted result).
- Q: When the check is given no `--rules-stamp` or `--constants-sha256`, what is compared? → A: only what is given; the
  binding's own fields must still be present (schema check) and the hashes of the named files always compared.
- Q: How does the post-step map binding refusals? → A: `binding.not_strict` holds as `factory.accept.not_strict`; every
  other refusal holds as `factory.accept.mismatch` with the binding code in the text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Acceptance writes the verdict and its binding together (Priority: P1)

A person runs the acceptance tool with an output folder. It writes the verdict and a binding record in one step: either both
files appear or neither does. The binding names the chart and MIDI hashes, the verdict's hash and outcome, the rules stamp,
the rule hashes with the constants hash, the build identity, the coverage receipt's hash and the edit trace's hash, and a
credit label that is "none" unless the verdict is a strict pass.

**Why this priority**: Without the record there is nothing to check credit against.

**Independent Test**: Run acceptance on the repository's funk fixture with `--out`; both files exist, the binding's verdict
hash equals the verdict file's hash and its chart and MIDI hashes equal the files'; the fixture's verdict is not a strict
pass, so the credit label is "none".

**Acceptance Scenarios**:

1. **Given** a contract, **When** accepted with `--out DIR`, **Then** DIR holds verdict.json and binding.json, and the
   binding's `verdict_sha256` is the sha256 of verdict.json.
2. **Given** a verdict that is not a strict pass, **When** a credit label other than none is asked for, **Then** the binding
   says `credit_label: none`.
3. **Given** `--out` names a folder already holding binding.json, **When** accepted, **Then** nothing is replaced and the
   tool stops with an error.

---

### User Story 2 - Credit is refused without a matching binding (Priority: P1)

Before a song gets credit, the product's binding check compares the binding with the chart and MIDI in hand and with the
rules in force. Any difference is refused with a named reason.

**Why this priority**: AC-3/AC-4; this is the guard the aggregate and re-proof reports rely on.

**Independent Test**: A planted matching binding passes; a mismatched stamp, a changed constants hash, a missing receipt, a
changed MIDI and an invalid label are each refused with their own code.

**Acceptance Scenarios**:

1. **Given** a binding and the same chart and MIDI, **When** checked, **Then** it is bound (exit 0) and the label is
   reported.
2. **Given** a binding whose rules stamp differs from `--rules-stamp`, **When** checked, **Then** `binding.stamp_mismatch`.
3. **Given** a binding whose constants hash differs from `--constants-sha256`, **When** checked, **Then**
   `binding.constants_changed`.
4. **Given** `--require-coverage` and a binding with no coverage receipt (or a receipt file that is missing), **When**
   checked, **Then** `binding.receipt_missing`; a receipt whose hash differs gives `binding.receipt_mismatch`.
5. **Given** a MIDI whose bytes differ, **When** checked, **Then** `binding.midi_mismatch` (chart: `binding.chart_mismatch`).
6. **Given** a label outside the list, or a credited label on a verdict that is not a strict pass, **When** checked,
   **Then** `binding.label_invalid` or `binding.not_strict`.

### Edge Cases

- A binding that is not JSON, has another schema, or lacks a required field: `binding.schema`.
- `--verdict FILE` whose hash differs from the binding's verdict hash: `binding.verdict_mismatch`.
- The label `prototype` needs a drop sha (40 hexadecimal characters) in the binding, else `binding.label_invalid`.
- The label `none` with a non-strict verdict is bound (no credit is claimed); a credit step treats it as no credit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** The binding record `mg.binding/1` holds: chart {path, sha256}, midi {path, sha256}, verdict {sha256, outcome},
  rules_stamp, rule_hashes (as the verdict carries them, with constants_sha256), build {id, reader_sha256}, coverage
  {path, sha256} or null, trace {path, sha256} or null, credit_label, drop_sha (for prototype), written (UTC time).
- **FR-002** Credit labels: none, strict, first_pass, grandfathered, lead_hook_replaced, prototype. Any label but none
  needs the verdict outcome "strict pass"; asking for one on another verdict records none (acceptance) and is refused as
  `binding.not_strict` (check).
- **FR-003** The acceptance tool's `--out DIR` writes verdict.json and binding.json: both to temporary names first, then
  moved into place, binding last; an existing binding.json or verdict.json stops it before anything is written. Options
  `--coverage RECEIPT`, `--trace FILE`, `--build-id TEXT`, `--credit-label LABEL`, `--drop-sha SHA`. Without `--out`
  nothing changes in its behaviour.
- **FR-004** `midigenesis factory binding-check BINDING --chart FILE --midi FILE [--rules-stamp STAMP]
  [--constants-sha256 HEX] [--coverage RECEIPT] [--require-coverage] [--verdict FILE] [--json]` refuses with the codes of
  US2 and the edge cases; exit 0 bound, 5 refused, 2 usage, 3 a file that cannot be read.
- **FR-005** The factory post-step's `--binding` (MG-3657) records the binding's hash and runs the same check against the
  attempt's chart and MIDI; a refusal holds the attempt with the binding code.
- **FR-006** The credit step of the F29 aggregate (a private reconciliation outside the repository) and any re-proof report
  call the binding check and give no credit on a refusal; this is documented with the command. No aggregate in the
  repository is changed.
- **FR-007** Offline: no model call, no network; the check reads only the named files.

### Key Entities

- **Binding record** `mg.binding/1` (FR-001).
- **Credit label** (FR-002).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** Each of the five planted mismatches is refused with its own code; the matching binding passes.
- **SC-002** An interrupted acceptance leaves either both files or neither under their final names.
- **SC-003** A non-strict verdict never yields a credited label.

## Assumptions

- The verdict's `rule_hashes.constants_sha256` is the constants hash the check compares.
- The build identity is a free text (for example the drop sha or version) plus the reader hash the verdict already holds.
