# Quickstart: validate MG-851

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(governance\.handoff|governance\.handoff_negative|docs\.round5_handoff|docs\.round5_handoff_negative|governance\.evaluation_protocol|governance\.r6_repo_check_batch_parity)"
# expect Total Tests: 6 (governance.evaluation_protocol_negative is the seventh batch test; run it too)
ctest --preset windows-msvc-release -R "^(governance\.(handoff|handoff_negative|evaluation_protocol|evaluation_protocol_negative|r6_repo_check_batch_parity|ledger_extend_negative|ledger_extend_round5_negative|reconcile_no_side_effects)|docs\.round5_handoff(_negative)?)$"
```

Expected: all pass. `git ls-files scripts/handoff_check.py scripts/round5_handoff_check.py
scripts/evaluation_protocol_check.py tests/scripts/test_evaluation_protocol_check.py` prints nothing. Parity details:
`.autonomy/evidence/MG-851/parity.md`.
