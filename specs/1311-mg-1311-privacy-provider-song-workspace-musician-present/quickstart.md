# Quickstart: MG-1311

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0025\.|^test_prompt_history_sqlite$|^core\.offline_fallback" -j 8
```

Expected:
- `backlog.cap_0025.ac01_mark_retained_new_part_offline_conti`: one candidate is marked kept, one new, and a
  never-switched task shows no marks.
- `backlog.cap_0025.ac02_show_draft_holding_erased_prompt`: 2 of 3 drafts are listed, the same after reopening, with
  no words in the record.
- Each planted fault makes its test fail. No network, no spend.
