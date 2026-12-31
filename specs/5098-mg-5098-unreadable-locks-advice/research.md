# Research: where the words live

- **Decision**: `core/region_locks` holds the reason and the ways out.
  **Rationale**: the check (`workspace`), the plan compile (`orchestration`) and the windows all use that header already.
  **Alternatives considered**: a function in `workspace/lock_send_check.h` (then the plan compile would depend on the send check); keeping two texts with a test that
  compares them (two places to change).
- **Decision**: the change is made inside the check of MG-4740, not in its callers.
  **Rationale**: there are four callers in the core and one in the main window; all show the text as it comes.
  **Alternatives considered**: a flag for each caller (each could forget it).
- **Decision**: the ways out are no longer passed through the Qt translation call.
  **Rationale**: the project has no translation files, and every other lock text from the core is plain English too.
  **Alternatives considered**: a second, translatable copy (against FR-003).
- **Finding**: removing the entry "malformed" in the Region locks panel erases the stored value, and the lock rule allows that change (MG-4362 US7).
