# Contract: song_album_guide_check.py (MG-640)

Invocation: see plan.md "Checker interface". Standard library only; run with `python -I`.

Exit codes: 0 no defects; 1 defects; 2 usage error, missing tool or a catalogue that could not be read.

Output: one line per defect `<CLASS> <relative file>:<line> <detail>`, then exactly one summary line
`song album guide: S steps, C commands, T tools, M metrics, P presets checked; D defects`.
Self-test summary: `song album guide selftest: all N defects detected` (exit 0) or
`song album guide selftest: MISSED <class>...` (exit 1).

Defect classes: UNKNOWN-COMMAND, UNKNOWN-OPTION, UNKNOWN-TOOL, UNKNOWN-METRIC, UNKNOWN-PRESET, STEP-NO-COMMAND,
POLICY-MISSING, QUALITY-CLAIM, PENDING-OUTSIDE, GENERATED-STALE, GENERATED-MISSING.

`--write`: rewrites only the generated block (refused when any other defect exists, to avoid recording unknown names).

Security: no network, no key files, product tools only, temporary directories removed after use.

Options outside the usage text: an option that a tool's usage text does not list (today `--lint` of
`midigenesis mgl validate`, which the MG-619 usage text omits) is accepted only when an `mg-verify` block of the
guide runs that tool and sub-command with it, because `docs.check` executes those blocks and fails on a wrong exit
code or output. Any other unlisted option is UNKNOWN-OPTION.
