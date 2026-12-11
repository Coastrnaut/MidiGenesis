# Feature Specification: GEN adapter a, G1 census and G2 caps

**Feature Branch**: `round8/specs` (spec folder `specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1145 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "GEN adapter",
slices G1 and G2; research table row B2; priority P1; batch S1). Scope as drafted: "G1 census on the study build at
0 USD with projected-schema sha256 and handler digest; G2 serialized caps 16/20/24/16 with result and turn bounds.
Guard: census/mock runs pause in quiet windows and never touch the frozen bin-root." Acceptance as drafted:
`gen.census_digests` and `gen.serialized_caps`. Research sources (research/paper): b85-r6-research-input.md §6.3
qualification conditions 1-4 and 7, b75-study400-design-v3.md E2-E5 (tool identity package), b76 r19-32 readiness rows
E-18 and E-37, b103 part 2 row 1 (F0a-1 census, today FAIL: no projected-schema hash or handler digest exists).
Predecessors: MG-1127 (FS-A safe spend path, mock adapter, request-byte bound), MG-1133 (FS-B study inputs and fixed
tool subset), MG-1141 (truncated role answers), MG-1134 (FS-C records), MG-1144 (FS-D D1 shared validator).
Followed by MG-1146 (G3, G4) and MG-1147 (G5-G7).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: How is the census started, given that `real_validation fullsong --dry-run` must never be used as a no-send probe?
  → A: A separate subcommand, `real_validation gen-census --out PATH` plus the frozen arm options; it never builds a
  provider chain, takes no key or share option, and is not a mode of `fullsong`.
- Q: What exactly goes into the handler digest? → A: sha256 over one canonical line per tool: source, handler entry name
  and a behaviour version constant declared next to the tool (raised whenever its output can change). The study binary
  sha256 is recorded once in the census header (FR-004), not mixed into every digest, so an unrelated rebuild does not
  change all digests.
- Q: What is the result-byte bound? → A: 16384 bytes per tool result by default, set by a strict `--tool-result-bytes N`
  option (1024..65536, other values exit 2) and recorded in the census and the run's settings.
- Q: What happens to the run when a request is refused for a cap? → A: The tool set is fixed per arm, so a cap refusal is
  a setup fault: the census reports it as a failed condition, and a run stops before its first send with exit 7 and the
  code (exit code per the lead decision below); there is no per-window retry or narrower tool set chosen on the fly. A result-bound refusal is the one in-run
  case: the model receives the refusal and the window goes on (FR-007).
- Lead decision 2026-12-10 (reversible): there is one quiet-window convention, shared with MG-1152: a quiet window is
  active while the machine-wide marker file `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout;
  protected roots are the absolute paths listed one per line in that file or in the sibling
  `.claude/worktrees/build-tokens/protected-roots.txt`. The environment variables `MG_QUIET_WINDOW` and
  `MG_PROTECTED_ROOTS` are test overrides only (environment variables are not machine-wide across agent shells).
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table: 0 pass, 5 fail (census written with a
  failed condition), 7 refusal (quiet window, protected path, a cap refusal that stops a run before its first send),
  2 usage, 3 io, 1 only for an internal error. This replaces the earlier exit 3 for failed conditions and refusals.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who must freeze the exact tool set of the tools study's T arm before any paid send,
and the engineering lead, who must show that the offered tools fit the provider's strict-tool limits on the request
that is really sent. Today the limits are checked on the in-memory tool list (`toolloop.cpp:58-60`, role sets
`role_tools.h:26`), and no hash identifies a tool's projected schema or its handler, so the census cannot be pinned in
the protocol (b103 row 1 FAIL).

### User Story 1 - A census lists every offered tool with two digests (Priority: P1)

A no-send census of the study build lists, per role and stage, every tool the T arm would be offered, with the sha256
of its projected schema as serialized in the request and a handler digest.

**Why this priority**: G1; the protocol pins the tool set by these digests.

**Independent Test**: `gen.census_digests`: run the census on the study build (it builds no provider and no adapter, mock or real); the census JSON
lists every offered tool with both digests and its counts; the transport spy counts 0 sends; a planted schema change
changes that tool's schema digest and nothing else.

**Acceptance Scenarios**:

1. **Given** the study build and the frozen arm settings, **When** the census runs, **Then** it writes one JSON document
   listing per role and stage each offered tool with: name, source (registry, core song tool or harness), handler
   entry, projected-schema sha256, description sha256, handler digest, side-effect class, snapshot read (draft branch,
   base or stateless), and its required, optional and union-typed parameter counts.
2. **Given** a planted change to one tool's projected schema, **When** the census runs again, **Then** only that tool's
   schema digest and the census hash change.
3. **Given** the same build and settings twice, **Then** the two census documents are byte-equal.
4. **Given** any census run, **Then** no key file is read, no provider is built and the spy counts 0 sends.

---

### User Story 2 - The caps are checked on the serialized request (Priority: P1)

The limits 16 tools per role, 20 strict tools per request, 24 optional and 16 union-typed parameters per request are
checked on the request as serialized for sending, together with a bound on each tool result and the per-attempt turn
bound, and a request over any limit is refused before it is sent.

**Why this priority**: G2; the census qualifies GEN only if every request fits (b85 §6.3 condition 1).

**Independent Test**: `gen.serialized_caps`: planted tool sets at each cap pass and at cap + 1 are refused with a named
code before any send; a planted over-bound tool result and a request beyond the turn bound are refused; spy 0.

**Acceptance Scenarios**:

1. **Given** a planted role set of 17 tools, or a request with 21 strict tools, 25 optional or 17 union-typed
   parameters, **When** the request is built, **Then** it is refused with `gen.cap_exceeded` naming the limit, the
   count and the role and stage, and nothing is sent.
2. **Given** a set at exactly 16/20/24/16, **Then** it passes and the census records the counts.
3. **Given** a tool result larger than the result bound, **When** the tool returns, **Then** the model receives the
   refusal `gen.result_too_large` (with the size and the bound) instead of the result, never a silently cut result.
4. **Given** the per-attempt turn bound N (MG-1133 `--tool-turns`, with the MG-1101 final turn inside N), **When** the
   loop would send request N + 1 in an attempt, **Then** it is refused and recorded as the turn bound.
5. **Given** the serialized request exceeds MG-1127's request-byte bound by one byte, **Then** it is refused before send.

### Edge Cases

- A tool whose schema cannot be projected to the strict subset: the census lists it as not offerable with the reason,
  and the study set must not contain it.
- Two tools with the same name in one role: refused at census time.
- A registry `score.*` reader that needs an opened file workspace session: listed with snapshot read "workspace
  session" so G3 (MG-1146) can refuse it; G1 does not decide offerability by state.
- A quiet window (E06/E13/E29/E41/E46/E49) is active, signalled by the marker file
  `.claude/worktrees/build-tokens/quiet-window` in the main checkout: census and mock runs do not start, and say so.
- The frozen bin-root and the reserve-build binaries are never read or written by the census.
- Runs without GEN options are byte-identical to the build before this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A no-send census, started by the subcommand `real_validation gen-census` (never a mode of `fullsong`),
  MUST list per role and stage (the window-loop steps that send a request with tools: draft, repair and critique)
  every tool offered to the T arm with name, source (registry, core song tool or harness), handler
  entry, projected-schema sha256, description sha256, handler digest, side-effect class, snapshot read and its
  required/optional/union parameter counts.
- **FR-002**: The projected-schema sha256 MUST be computed over the exact bytes of the tool's schema as placed in the
  serialized request, as produced by the same serializer the Claude adapter uses to send it.
- **FR-003**: The handler digest MUST be the sha256 of the tool's source, handler entry name and declared behaviour
  version; it MUST change when any of them changes and MUST be stable otherwise (byte-equal census on rerun; the document holds no timestamp and no file path).
- **FR-004**: The census document MUST carry its own sha256, the study binary sha256 and the arm settings it was taken
  with, so the protocol can pin it.
- **FR-005**: The census MUST read no key file, build no provider, send nothing (spy 0), and MUST NOT run during a quiet
  window or touch the frozen bin-root or reserve-build binaries: while the quiet-window marker file
  `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout it refuses with `gen.quiet_window`, and with
  an output or executable under a protected root (frozen bin-root, freeze worktree, reserve builds, run folders; listed
  one absolute path per line in the marker file or in the sibling `protected-roots.txt`) it refuses with
  `gen.protected_path`; both exit 7 before anything is written and name the reason on stderr. `MG_QUIET_WINDOW` and
  `MG_PROTECTED_ROOTS` are test overrides only.
- **FR-006**: The limits 16 tools per role (one request carries one role's tools), 20 strict tools, 24 optional and 16 union-typed parameters per request MUST
  be checked on the serialized request; a request over any limit MUST be refused before send with `gen.cap_exceeded`
  naming the limit, the count, the role and the stage; a run whose fixed tool set breaks a cap MUST stop before its
  first send with exit 7, with no retry and no tool set narrowed on the fly.
- **FR-007**: Each tool result MUST be checked against a result-byte bound (default 16384 bytes, strict option
  `--tool-result-bytes N` with N in 1024..65536, recorded in the census and run settings); an over-bound result MUST be replaced by the
  refusal `gen.result_too_large`, never cut silently.
- **FR-008**: The per-attempt turn bound (MG-1133) and MG-1127's request-byte bound MUST be enforced on the GEN route;
  a request beyond either is refused before send.
- **FR-009**: The census MUST list tools that cannot be projected or that collide by name as not offerable with a reason.
- **FR-010**: Runs without the GEN route MUST be byte-identical to the build before this feature.
- **FR-011**: All tests MUST use planted tool sets and the transport spy (0 real sends); tests that run requests (US2) use the mock adapter, and the census builds no adapter at all.
- **FR-012**: `real_validation gen-census` MUST use the MG-1023 exit table: 0 when the census is written and every
  limit and offerability condition holds, 5 when the census is written with a failed condition (listed in the
  document), 7 when the run was refused before start (FR-005), 2 on a usage error, 3 on an io failure and 1 only for an
  internal error; it MUST refuse every option outside its own row, including
  key-file, share, provider, mock and dry-run options.
- **FR-013**: The census MUST hold names, counts, settings and hashes only: no prompt text, no key material and no
  file path.

### Key Entities

- **Census**: one JSON document per study build and arm settings; per role and stage the offered tools, counts and
  digests; its own hash.
- **Projected schema**: a tool's strict-subset schema as serialized in the request.
- **Handler digest**: a hash identifying the code path that answers a tool call and its declared behaviour version.
- **GEN route**: the fullsong T arm selected by MG-1133's fixed tool-subset option; every request outside it is
  unchanged (FR-010).
- **Caps**: 16 tools per role; 20 strict tools, 24 optional and 16 union-typed parameters per request; result-byte
  bound; turn bound; request-byte bound.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The census lists 100% of the offered tools with both digests; two runs are byte-equal; 0 sends.
- **SC-002**: A planted schema drift changes exactly one schema digest.
- **SC-003**: 4 of 4 cap + 1 cases (tools per role, strict tools, optional, union) are refused before send; 4 of 4
  at-cap cases pass.
- **SC-004**: The over-bound result, turn-bound and request-byte cases are refused (3 of 3) with 0 sends.
- **SC-005**: Existing tool-loop and fullsong tests pass unchanged.

## Assumptions

- The fixed tool subset per arm comes from MG-1133; this feature measures and caps it, it does not choose it.
- The mock adapter and the request-byte bound come from MG-1127; no second mechanism is added.
- Read-only enforcement and transitive-metric refusal (G3, G4) are MG-1146; replay, the complete mock F16 and receipts
  (G5-G7) are MG-1147.
- The census is evidence for research's GEN qualification (b85 §6.3); research reviews it, engineering does not decide
  qualification.
