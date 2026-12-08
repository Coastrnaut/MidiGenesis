# Research: MG-971

## R1 Python-compatible seeded draws
- Decision: test-only MT19937 with CPython's integer seeding (`init_by_array` on the absolute seed split into 32-bit
  words, little end first; seed 0 gives key [0]), `getrandbits(k)` = `genrand_uint32() >> (32 - k)` for k <= 32,
  `_randbelow(n)` = draw `getrandbits(n.bit_length())` until < n, `randrange(n)` = `_randbelow(n)`, `randint(a, b)` =
  `a + _randbelow(b - a + 1)`, `choice(seq)` = `seq[_randbelow(len(seq))]`. Self-check: hand-written values recorded
  once from CPython 3 for `Random(1).randrange(100)` x 10, `Random(20261203).randint(1, 9)` x 10 and `choice` over a
  7-element list, stored as constants in the header's self-check, and recorded with their recording command in
  research evidence.
- Rationale: exact equality with the old tests' draws (T2 same planted cases) without pinning label counts.
- Alternatives: pinned point lists (fragile), product MT19937 port (T1 and coupling).

## R2 Tree kill
- Decision (revised 2026-12-08): the HA Session's job object (Windows) or process group (POSIX) ends the tree; no
  taskkill helper process, so no start-failure retry; the pause point is awaited at most 300 s.
- Rationale: identical behaviour to resume_common.py under load (chore C8).

## R3 In-process calls re-expressed (clarification 2)
| Old call | New observation | Kind |
|---|---|---|
| evidence.generate/dumps vs committed registry | `mg_evidence registry check --root <repo>` outcome ok | equivalent |
| evidence.REUSE_KEY | hand-written key list copied at conversion | equivalent |
| evidence.release_rows(...) | manifest rows of `mg_evidence release assemble` equal to the assembled family-table.json (drift 2026-12-08) | equivalent |
| ast import scan of evidence.py | source scan of tools/evidence release sources for network headers/calls | equivalent |
| EV.RECORD_FIELDS / CONFIG_FIELDS | hand-written lists | equivalent |
| EV.config_record / absolute_paths | `mg_evidence build` record output fields | equivalent |
| RX.version_json / check_evidence_build | `mg_evidence preflight` evidence_build check outcome and reason | equivalent |

## R4 Planted repositories
- Decision: hb_planted_repo runs `git init`, `git -c user.name=planted -c user.email=planted@invalid commit` with fixed
  dates (GIT_AUTHOR_DATE/GIT_COMMITTER_DATE) in scratch folders, writes the ledger and record JSON with the HA writer.
- Rationale: matches planted.py; no global git config is touched.

## R5 Live checks
- Decision: the registry live check and the evidence-build live check read the repository read-only (`--root` of the
  source tree); outcomes accepted exactly as the old tests accept them (`ok`, or `ok|pre_freeze` for the build check).
