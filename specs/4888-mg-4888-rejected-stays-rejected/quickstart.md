# Quickstart: MG-4888

Prerequisite: the Release build with the targets `mg_core_tests` and `mg_studio_tests`.

```powershell
ctest --preset agent-ninja-release -R "mg_4888|rejected_proposal_records|cap_0436|candidate_rejection|r6_roles|mg4112"
```

Expected: all pass. By hand, on a song folder with a staged proposal ID:

1. `midigenesis_ws studio proposals reject ID --project SONG` says "rejected".
2. `midigenesis_ws promote SONG --into main --candidate ID --hash HASH` is refused with `ws.promote.rejected`.
3. In the studio, Edit > Promote candidate says "Cannot stage (ws.promote.rejected)".
4. Edit > Candidate decisions shows the candidate as rejected; after Restore, step 2 shows the preview.
