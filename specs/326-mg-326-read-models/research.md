# Research: MG-326 Read models

Sources: S477 (std::atomic<std::shared_ptr>), S473 (SQLite isolation). Note: docs/round3/research/mg-326-read-models.md.

- Decision: immutable values behind `shared_ptr<const ReadModel>`; publishing swaps the pointer. Rationale: S477 -
  concurrent access to one shared_ptr object must be synchronized, while separate copies sharing a control block are
  safe; readers keep their own copy so an older model stays alive and unchanged. Alternative: copy the whole score for
  each reader (rejected: cost); mutable model + change events (rejected: torn reads).
- Decision: mutex instead of atomic<shared_ptr>. Rationale: the publisher state is a map plus subscribers; MSVC's
  atomic<shared_ptr> is not lock-free anyway (S477 notes). Alternative: atomic per branch (rejected: complexity).
- Decision: build models from a verified snapshot after commit. Rationale: S473 snapshot isolation; the token
  (sequence + hash) tags the exact version.
- Decision: stale render = ticket token differs from current token. Rationale: sequence makes equal content distinct
  (MG-320 ABA rule).
