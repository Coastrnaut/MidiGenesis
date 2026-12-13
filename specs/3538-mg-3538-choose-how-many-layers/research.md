# Research: MG-3538

- **R1 separate text, not plan.system version 4.** A new version of `plan.system` would become the newest one, and studies name versions by number. A text of its own can be added to each version and leaves them untouched.
- **R2 answer tokens.** One TRACK with engine, role, register, instrument and four section overrides is about 200 to 300 tokens (four characters per token). 4096 stays up to 8 layers; each further layer adds 320. 32 layers: 11776 tokens, below the 64 KiB limit of a plan answer. Our estimate, not measured.
- **R3 advisories.** MUTE inside `IN <SECTION>` and a `SECTIONS` list say which tracks play in a section. "Low" is a register that starts below C3 and a role that holds notes (pad, strings, organ, brass, winds); a bass counts too. Hand-set rule, from the lead's order, no listening evidence.
- **R4 roles.** `compressContext` already sends name, role, engine, program and range of each track, so clear names are enough. Nothing changes in the role context; its hashes stay.
- **R5 album bible.** "4 to 8 parts" is sent only by the research tool `mg_real_validation`. It stays.
- **R6 tuning.** The floor stands in the prompt, in the plan's range lint and in the hard gate, which takes its range from role and program. Changing the range of an existing bass would change results of stored songs, so two instruments of their own are used. The register planner still uses the general range; it moves nothing below E1.
- **R7 variants.** Tracks already have a group label (track manager, MG-438). Counting it needs no new field in the stored job.
