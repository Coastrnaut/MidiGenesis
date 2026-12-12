# Research: MG-1096

## R1 Network block for the journey
- Decision: run the studio under `mg_repo_check offline-probe watch --deny-loopback --expect-exit 0 -- <studio journey>`
  and also read the in-process transport counters before and after.
- Rationale: the probe already blocks (proxy variables to a counting sink, key variables stripped) and observes the
  connection tables of the process tree; exit 2 means "observer unavailable", which maps to the spec's refusal.
  Counters catch attempts the sampler can miss (the probe states a between-samples limit).
- Alternatives: OS firewall rules (needs admin, changes system settings, rejected); counters alone (no external
  proof, rejected).

## R2 Surface
- Decision: offscreen studio journey (`QT_QPA_PLATFORM=offscreen`, `RESOURCE_LOCK qt-offscreen`), extending the
  ux.studio2_first_song pattern; human task covers a real window.
- Alternatives: CLI-only journey (misses the start-screen offer and audition, rejected).

## R3 Event equality oracle
- Decision: export to SMF, read with the independent reader in tests/oracles/fileformat, compare sorted
  (track, pitch, start, end, velocity, channel) multisets with the audition's note list.
- Alternatives: mg_core's own reader (not independent, rejected).

## R4 Timing method
- Decision: steady clock; three phases bracketed by the studio's own job-finished, render-finished and first
  note-on-delivered signals; 1 cold + 5 warm samples; median and maximum; failed samples kept.
- Rationale: phases apart (AC06); a cold sample reflects first use. Preview output is a null/recording output when no
  audio device is present, named in the record.

## R5 Quiet-window gate
- Decision: the timing mode refuses unless a release file names the window id, host id and end time, and the current
  host and time match; otherwise it writes "not measured" with the reason.
- Rationale: CLAUDE.md quiet windows are PM-released; timing outside them is noise.

## R6 Human task
- Decision: a template row (time, help, kept material, frustration, next change, SHA); empty means "not evaluated";
  a SHA other than the candidate gives "stale".
