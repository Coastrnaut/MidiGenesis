# Research: MG-1043

R1. Order generator. Decision: `mg.kit.order/1` = SplitMix64 seeded with `master_seed XOR (brief_index *
0x9E3779B97F4A7C15)`, Fisher-Yates from the last index down, `j = next() mod (i + 1)`; brief seed = next value after
the shuffle, mixed with the definition seed the same way. Rationale: simple, exact in 64-bit integer arithmetic,
reproducible by research in any language (S9-6 c). Alternative: std::shuffle with mt19937 (rejected: library
distribution not specified across standard libraries).

R2. Transport seam. Decision: an interface with `send(request) -> response` and counters; this feature ships only
the spy (counts, returns the mock response or refuses). Rationale: zero transport is structural (no network code
linked), AC02 evidence is the spy count. Alternative: reuse src/qt TransportCounters (rejected: Qt).

R3. Paid/local refusal. Decision: refuse before any operation with `authorization_missing`; the X06 live guard is
MG-1078's. Rationale: paid window and offline default; no authorization record exists yet.

R4. Child boundary. Decision: proc.h bounded child (already kills descendants and restarts for mg_evidence_poll) with a
per-operation timeout (default 300 s, cap 900 s). Rationale: master 5.3 keeps real kill/restart. Alternative: new
process code (rejected: duplicate).

R5. Atomic artifacts and resume. Decision: write to `<name>.part`, flush, rename; the journal line `artifact_written`
follows the rename; resume treats a `started` attempt without a terminal line as `interrupted`. Pause hooks from
journal.h drive the kill test. Rationale: reuse; R8F30-AC05.

R6. Parity. Decision: compare field paths, JSON types and order of `mg.kit.result/1` with the planted old result; an
approved-difference file lists the allowed ones. Rationale: AC04 "schema difference approved".

R7. Overhead. Decision: counts only (`processes_started`, layers per attempt); no timing (quiet-window rule).

R8. Eight-arm study order. Decision: the generator supports up to 16 arms; the golden uses the eight study arm ids
(B, C, A, R0, S, W, S-nolock, D) with dev mock operations standing in, since their real operations come later
(MG-1109, MG-1061/1062). Rationale: fold "Eight-arm seeded order"; order does not depend on the operation.
