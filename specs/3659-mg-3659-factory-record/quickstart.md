# Quickstart: MG-3659

1. `factory record init s1 --header h.json` writes record.json.
2. Append a `send` event, then stop. `factory record check s1` passes with state `uncertain`.
3. Append a `result` (ok) event and a `step` event naming chart.txt. The check passes with state `replied`.
4. Edit chart.txt by hand. The check fails with `factory.record_mismatch`.
5. Run `factory record check s1 --study` on a smoke record. It fails with `factory.record_not_study`.
6. `ctest -R factory_record`.
