# Research: MG-320 Canonical revision envelope

Sources S370 (RFC 8785), S371 (FIPS 180-4), S372 (Git objects); research note docs/round3/research/workspace-storage.md.

## Canonical form
- Decision: the existing core JSON serializer (std::map sorted keys, no whitespace, integers for ticks/IDs) is the
  canonical form of every component; the envelope is a small JSON object naming component hashes.
- Rationale: already deterministic and used by MG-159 revisions and MG-020 project files; RFC 8785 confirms the
  properties needed for hashing (no whitespace, deterministic member order, UTF-8).
- Alternatives: implement JCS (UTF-16 key ordering, ECMAScript numbers) - unnecessary for ASCII keys and would change
  existing hashes; binary serialization - not inspectable, new format to maintain.

## Hash construction
- Decision: SHA-256 (existing `mg::sha256Hex`) over `"mgblob1 <kind> <size>\0" + bytes`.
- Rationale: Git-style type header (S372) prevents cross-kind aliasing; length prefix removes concatenation ambiguity;
  same function names blobs in MG-321 so revision hash columns reference blobs directly.
- Independence: the Python oracle recomputes all names with hashlib (separate implementation); FIPS "abc" vector
  checks the core implementation.

## Detached plans
- Decision: store the edited score exactly and mark the plan detached with a reason, keeping the last plan AST as a
  reference; re-attach only explicitly with a caller-compiled project.
- Rationale: autocreator.md section 5 forbids silent recompilation; storing the exact score is the simplest faithful
  representation (patch storage remains possible later via `patch` blobs).
- Alternatives: recompile and diff (forbidden), store patches only (requires replay; more failure modes).

## Reuse
- Lock summary, constraint validation and the lock invariant come from orchestration/state (exposed, not copied);
  plan load/save from mgl/ast; score load/save/validate from core.
