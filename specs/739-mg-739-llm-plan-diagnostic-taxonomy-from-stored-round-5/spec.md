# Feature Specification: LLM-plan diagnostic taxonomy from stored Round 5 attempts

**Feature Branch**: `feat/mg-739-760-diag-boundary`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-739 (R6-172), preamble S1. LLM-plan diagnostic taxonomy from stored Round 5 attempts. Why: theme T28 (MGL language robustness and formal semantics); informs paper reasons C01-R2, C11-R4, C06-R1 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: the diagnostics agents actually hit are counted per code and provider, so fixes and grammar work target observed failures (C01-R2, C11-R4). Basis: Chen et al. 2023, arXiv:2304.05128. Acceptance scenarios: Runs on the stored records offline; every record is counted (with diagnostics, without, unreadable); output is deterministic; a planted record with an unredacted canary string makes the tool refuse; tests named here pass. Failure that must be detectable: A stored record is skipped silently, or a code is counted without a registry entry."

**Ledger scope**: Mine every stored redacted Round 5 attempt that carries MGL diagnostics (the records yielded by the R6-220 recorded-plan corpus loader, and only the sources its census lists, plus the two sources the scope names: the stored MG-624 refused plan stage and the refusal rows of the P1 pilot results) at 0 USD and with no provider call: per attempt the provider and recorded model id, stage, turn (first or repair), each diagnostic code with its R6-169 registry stage and grammar production, and whether the next turn removed it; output a per-code frequency table (first turn vs repair turn, per provider), a mapping of codes to productions and rule families, and the repair-turn removal rate per code; records without diagnostics are counted, not dropped; the tool reads only redacted fields and writes no MGL text into the report beyond the diagnostic line. Acceptance: `ctest --preset windows-msvc-release -R "^(governance\.r6_mgl_mine_diagnostics|governance\.r6_mgl_mine_diagnostics_redaction)"` passes. Predecessors MG-664, MG-735, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: What happens when there are too few records for a code or provider? → A: Reported with n per cell; the table is observational and feeds the fix ranking only, never a rate claim on its own (FR-011).
- Q: Why not scan the evidence tree directly? → A: One loader: the R6-220 corpus loader already enumerates and hashes every recorded source; this tool reads that list so counts agree with E13 and E58 (FR-001).
- Q: How does this overlap with E13? → A: E13 counts refusal and repair rates overall; this counts per diagnostic code and maps codes to the grammar (FR-006).
- Q: How are lint lines like `lint.range.role_gate | 33:1 | ...` handled? → A: Parsed into code and locator; free text is not stored (FR-003, FR-008).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Count the diagnostics recorded LLM plans actually hit (Priority: P1)

An experiment runner (or the lead) runs the diagnostic miner over the stored Round 5 records and receives a taxonomy: for every MGL diagnostic code observed in a recorded attempt, how often it occurred on a first turn and on a repair turn, per provider, joined to its stage and grammar production from the diagnostic code registry, and the share of occurrences that the following turn removed. Every record the loader yields is counted in exactly one of three classes: with diagnostics, without diagnostics, unreadable.

**Why this priority**: fix and grammar work (the machine-applicable fixes of a later feature, the grammar changes) must target the failures recorded LLM plans actually produced, not guessed ones (C01-R2, C11-R4).

**Independent Test**: `governance.r6_mgl_mine_diagnostics` on a fixture root with planted records.

**Acceptance Scenarios**:

1. **Given** a fixture root whose recorded sources hold a record with two diagnostics on the first turn, a record whose repair turn carries a diagnostic, a record without any diagnostic and a record whose file cannot be parsed, **When** the miner runs, **Then** the record counts are 2 with diagnostics, 1 without and 1 unreadable, their sum equals the number of records the loader yields, and the per-code table shows each planted code with its first-turn and repair-turn counts per provider.
2. **Given** a first-turn refusal followed by an accepted next turn for the same stage, **When** the miner runs, **Then** each code of the refusal is counted as removed by the next turn; **Given** a final failure with no further turn, **Then** its codes are counted as "no next turn" and are excluded from the removal-rate denominator.
3. **Given** a recorded diagnostic whose code is in the registry, **When** the taxonomy is written, **Then** the code row carries the registry stage, the grammar production or rule and the rule family (the code prefix up to its last dot).
4. **Given** a recorded diagnostic whose code is not in the registry (negative case), **When** the miner runs, **Then** that code is listed by name in a separate "unregistered" block with its counts and no stage, production or family is attached to it.
5. **Given** the same inputs twice, **When** the miner writes the taxonomy JSON and Markdown, **Then** both outputs are byte-identical.
6. **Given** a source listed in the loader's source list whose path is missing (negative case), **When** the miner runs, **Then** it refuses with the loader's refusal (exit 2) instead of counting fewer records.

---

### User Story 2 - The miner never copies unredacted content (Priority: P1)

The lead verifying evidence needs the miner's report to contain only codes, locators, counts and recorded labels. A record that carries an unredacted canary string (a marker that only unredacted prompt, reply or key text could contain) makes the miner refuse rather than produce a report.

**Why this priority**: stored attempts are recorded LLM data; the report is committed, so a leak would publish prompt or reply text.

**Independent Test**: `governance.r6_mgl_mine_diagnostics_redaction`.

**Acceptance Scenarios**:

1. **Given** a fixture record whose diagnostic field contains the canary string, **When** the miner runs, **Then** it exits 2 (refused), names the record and the field, writes no output file, and does not print the canary.
2. **Given** a recorded diagnostic line with free message text, **When** the report is written, **Then** the report holds only the code and locator (line:column) of that line; the free text appears nowhere in the outputs.
3. **Given** the committed taxonomy report, **When** the redaction test scans it, **Then** it contains no MGL plan text (no line starting with an MGL keyword such as `MGL`, `TRACK`, `SECTION`) and no canary string.

### Edge Cases

- A record whose file is listed by the loader but is not JSON (an MGL text stage, for example) is graded unreadable for diagnostics and counted, never dropped.
- A record the loader grades unbindable is still read for its diagnostic lines and counted under that grade.
- A diagnostic line embedded in a wrapper message (for example a benchmark error that wraps `<line>:<col>: error <code>: ...`) yields the inner MGL code; a bracketed engine-internal tag inside the message (for example `[gen.bad_range]`) is not a separate diagnostic.
- A rules-run list (the names of lint rules that ran) is not a diagnostic and is never counted.
- When the recorded sources are absent from the checkout (recorded evidence is local only), the real-data run reports the missing sources and exits without a taxonomy; the fixture tests still run in full.
- Cells with n below 5 are reported with their n; the table is observational and never a rate claim on its own.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The miner MUST read recorded attempts only through the R6-220 recorded-plan corpus loader and its source list, plus the two sources the scope names (the stored MG-624 refused plan stage, which the loader already yields as an MG-642 stage record, and the refusal rows of `docs/lab/p1/RESULTS.md`); it MUST NOT scan the evidence tree for other files.
- **FR-002**: For every record the loader yields, the miner MUST classify it as exactly one of: with diagnostics, without diagnostics, unreadable; the three counts MUST sum to the loader's record total, reported per source and per loader grade (bindable, unbindable with reason).
- **FR-003**: Per attempt the miner MUST record provider, recorded model id (as the loader labels it, `recorded <model> <date>`), stage, turn (first or repair), and each diagnostic as code plus locator (line:column when present).
- **FR-004**: Turn assignment MUST follow fixed rules stated in the plan: a stage file marked `turn1` or a refusal before an accepted retry is a first turn; a recorded attempt with one or more repair requests whose final diagnostic is stored is a repair turn; a refusal row after "1 repair turn" is a repair turn.
- **FR-005**: For each diagnostic the miner MUST record whether the next turn removed it: removed (a next turn exists and does not carry that code), kept (the next turn carries it), or no next turn; the removal rate per code is removed / (removed + kept), reported with n.
- **FR-006**: The miner MUST join every code to the R6-169 diagnostic code registry (`docs/mgl/grammar/diagnostics.json`): stage, production or rule, severity; the rule family is the code up to its last dot. Codes absent from the registry MUST be reported in a separate unregistered block and MUST NOT receive a stage, production or family.
- **FR-007**: Outputs: a taxonomy JSON (`tests/r6/mgl/taxonomy/taxonomy.json` for the fixture run, and the real-data table) and the Markdown report `docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md` with a per-code frequency table (first vs repair turn, per provider), the code-to-production and rule-family mapping, the removal rate per code, the record counts and the input source hashes. Outputs MUST be byte-identical for identical inputs (sorted keys and rows, no timestamps).
- **FR-008**: The miner MUST read only redacted fields (diagnostic and status fields named in the plan) and MUST write into its outputs only codes, locators, counts, labels, source paths and hashes; no message free text, no MGL text, no prompt or reply text.
- **FR-009**: A record carrying the canary string in any field the miner reads MUST make the miner refuse (exit 2) naming the record and field without printing the canary and without writing outputs.
- **FR-010**: The miner MUST make no network connection and no provider call (0 USD); it runs under `python -I` with the standard library only. Exit codes: 0 done, 1 a `--check` comparison differs, 2 refused (loader refusal, canary, missing input).
- **FR-011**: The table is observational: the report states n per cell and that it feeds the fix ranking only and makes no rate claim on its own.

### Key Entities

- **Attempt**: one recorded LLM turn or stage result from a loader record: source, record id, provider, model label, stage, turn kind, grade, diagnostics.
- **Diagnostic occurrence**: code, locator, attempt, next-turn disposition (removed, kept, no next turn).
- **Code row**: code, registry stage, production or rule, family, counts by provider and turn kind, removal rate with n; or an unregistered row without registry fields.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture root, 100% of loader records are counted, and the three class counts sum to the loader total.
- **SC-002**: Two runs on the same inputs produce byte-identical JSON and Markdown outputs.
- **SC-003**: A planted canary record makes the miner refuse in 100% of runs, with no output written and the canary absent from stdout and stderr.
- **SC-004**: Every code in the outputs is either joined to a registry entry or listed in the unregistered block; 0 codes carry registry fields without an entry.
- **SC-005**: The run makes 0 network connections and spends 0 USD.

## Assumptions

- Recorded evidence is local only (owner 2026-12-05); the committed real-data report is generated from a local copy of the listed sources whose loader census equals the committed corpus census, and its source hashes are recorded so the lead can reproduce it.
- The P1 refusal rows are committed text in `docs/lab/p1/RESULTS.md`; the scope names them explicitly, so they are read as one additional named source with its sha256 (a reversible decision).
- Wire logs and the MG-201 session transcript carry no diagnostic lines; they are counted as records without diagnostics.
- The canary strings are a fixed marker defined in the plan and shared with the fixture, plus the Claude API key prefix; either one in a read field means the record is not redacted.
