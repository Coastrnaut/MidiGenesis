# mg_oracle_lock contract fixtures (MG-1102)

Source: S-6 golden cases, `docs/lab/research-review-audit/s6-golden-cases.md` at research/paper 41942816c (sha256
9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c), with the second-pass rulings A1 and A2.

- `hex/`: hand-typed SMF listings in S-6's plain encoding, one event per line with its absolute tick in the comment.
- `mid/`: the bytes of each listing, written with `mg_oracle_smf --hex2mid hex/NAME.hex mid/NAME.mid`; the test
  re-derives every file and compares the bytes.
- `expected.json` (`mg.oracle.lock.cases/1`): one case per S-6 case and sub-case (38), the expected values copied from
  S-6 with the section as `derivation`, and 29 planted wrong values (S-6 mutation log plus G11b, G11c, G22).
- `manifest.sha256`: digests of the files above; rewrite with
  `cmake -DDIR=tests/oracles/lock/contract -DMODE=write-manifest -P tests/oracles/lock/LockContract.cmake`, only with a
  recorded reason (a changed S-6 ruling).

To add a case: type its hex listing, derive the mid, add the case with its S-6 derivation and (where S-6 gives one) a
planted value, rewrite the manifest, update the pin counts in `tests/fixtures/pins-manifest.json`.
