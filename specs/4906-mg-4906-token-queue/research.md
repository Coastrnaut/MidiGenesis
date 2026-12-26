# Research: MG-4906

## R1. Where a caller's place is kept

**Decision**: an empty file whose name holds pool, limits, start, sign of life, state, folder and caller.
**Rationale**: nobody reads a file that another caller is writing. A rename happens in one step and reports an error without
ending the script.
**Alternatives considered**: a lock per ticket: a lock can stay open in a started program, which caused a gate that seemed to run
but didn't on 2026-12-16. File times as the sign of life: setting one safely needs an extra program start at every look.

## R2. When a waiting caller stops counting

**Decision**: 120 seconds without a sign of life.
**Rationale**: a caller looks every 15 seconds, so several looks can come late on a loaded computer before it loses its place in
the count. A kill holds the line for at most that time.
**Alternatives considered**: none recorded. The number is a choice, not a measurement.

## R3. Keeping the place after giving up

**Decision**: the ticket is marked as left and kept for 10 minutes for the same folder, pool and limits.
**Rationale**: 5 of 17 measured waits ended at the time limit, and agents call again.
**Alternatives considered**: binding the place to the command instead of the folder; a repeated call often has another command.

## R4. When something is wrong with the line

**Decision**: the caller goes on without the line and records why.
**Rationale**: every build and test of all agents runs through the wrapper. Unfair for a while is better than stopped.
**Alternatives considered**: skipping only the entry that can't be understood. Its place in the order would be unknown, so the line
would look fair without being it.

## R5. The reserved token

**Decision**: outside the line.
**Rationale**: the owner reserved it for the critical path (2026-12-18). The critical folder tries it first.
**Alternatives considered**: none; the rule is given.
