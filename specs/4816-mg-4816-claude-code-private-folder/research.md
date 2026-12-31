# Research: MG-4816

**Decision**: ProgramData on Windows; `/run/user/<number>` on Linux; the user's own temporary folder in `/var/folders` on macOS; `/tmp` where the last two are missing or not closed to others.
**Rationale**: Their paths hold no user name. The Linux and macOS places belong to this user alone, so nobody else can put instructions there. Windows has no such place outside the person's own folder, whose path holds the name.
**Alternatives considered**: The person's own data folder (holds the user name); a fixed folder of our own (its name would need rights set up at installation, and another user could take it first).

**Decision**: The access list is given when the folder is created.
**Rationale**: Creating first and closing afterwards leaves a moment in which others can open it.
**Alternatives considered**: Set the rights afterwards. Rejected.

**Decision**: Refuse when `CLAUDE.md`, `CLAUDE.local.md`, `AGENTS.md` or `.claude` lies in the place or in a folder above it. The look comes after the folder is made, as the last step.
**Rationale**: By Claude Code's documentation (https://code.claude.com/docs/en/memory, read on 2026-12-25) it loads `CLAUDE.md` and `CLAUDE.local.md` from the folders above its working folder at the start, counts `.claude/CLAUDE.md` with them, and reads `AGENTS.md` there when there is none of these. Every start also sets `CLAUDE_CODE_DISABLE_CLAUDE_MDS=1` (MG-1206). It was not tried with the real program whether this covers all four names, so the look stays. We switch the plugin for `AGENTS.md` off; the file is refused all the same, because versions can differ. The page says that the root of the disk is skipped; we look there too.
**Alternatives considered**: The setting `claudeMdExcludes` or another `--setting-sources` value. Both change the command line, which approved batch plans and FR-007 fix. It might also close the race, so it is worth a feature of its own, with a test on the real program.
**Not covered**: files that an administrator sets up for all users (on Windows in Program Files); ordinary users can't write there.
**Open**: on a shared place somebody could add such a file between the look and the start, or during the call.

**Decision**: The environment of Claude Code stays as it is.
**Rationale**: Its sign-in is found through the person's own folder, which holds the user name. Changing this would need a test with the real program and a real account.
**Alternatives considered**: A copied sign-in in another folder. Rejected: we never read or copy credentials.
