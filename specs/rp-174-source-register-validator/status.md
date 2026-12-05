# Status: RP-174 Source register validator spec

- State: implemented (doc-only research); awaiting lead commit. Not committed by the agent.
- Audited revision: origin/main `44c59d65fb`; merge list RP-167 `1e7fa69446`.
- Spec Kit: specify, clarify (4 answered with defaults), plan, checklist, tasks, analyze (3 findings fixed), implement, converge all run.
- Checklists: requirements.md 16/16, validator.md 28/28 ticked (0 unticked).
- Decision: one file per entry (`docs/lab/engineering/research/register/`), `merge=union` for source-register.md, validator CTest `governance.source_register_duplicates`.
- Replay (117 merges; 91 markdown): legacy control 117/117 and 91/91 conflict; one file per entry 7/117 conflict (all add/add), 1 clean merge with a new error; JSON Lines + union 0/117 conflict but 20 clean merges with new errors; JSON Lines without union 117/117; markdown + union 0/91 conflict, 6 flagged.
- Checks: `rp174_validate.py --self-test` 23/23; `rp174_layout.py roundtrip` equal (1124 files); current register 0 errors, 10 warnings; markdown 6 pre-existing errors (S101/S111 fields, duplicate MG-565 heading).
- `ctest --preset windows-msvc-release -R "^(governance|docs)\."`: no research file is an input; 4 failures in this worktree (docs.check, governance.workspace_{fault,sqlite,envelope}_oracle) are missing built executables in the research worktree build tree, unrelated to RP-174.
- Outputs: docs/lab/eng-support/source-register-validator-spec.md; docs/lab/eng-support/tools/rp174_layout.py, rp174_validate.py, rp174_replay.py; specs/rp-174-source-register-validator/**; scratch out/eng-support/rp174/ (gitignored).
