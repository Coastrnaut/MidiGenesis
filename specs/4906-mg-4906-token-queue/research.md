# Research: MG-4906

## R1. Where a caller's place is kept

**Decision**: an empty file whose name holds pool, limits, start, sign of life, state, folder and caller.
**Rationale**: nobody reads a file that another caller is writing. A rename happens in one step and reports an error without
ending the script.
**Alternatives considered**: a lock as the only sign of life: a lock can stay open in a started program, which caused a gate that
seemed to run but didn't on 2026-12-16. So the 120 seconds stay the rule for everybody else, and the lock (R6) only serves the
caller's own folder. File times as the sign of life: setting one safely needs an extra program start at every look.

## R2. When a waiting caller stops counting

**Decision**: 120 seconds without a sign of life.
**Rationale**: a caller looks every 15 seconds, so several looks can come late on a loaded computer before it loses its place in
the count. A kill holds the line for other folders for at most that time; its own folder doesn't wait (R6).
**Alternatives considered**: none recorded. The number is a choice, not a measurement.

## R3. Keeping the place after giving up

**Decision**: the ticket is marked as left and kept for 10 minutes for the same folder, pool and limits.
**Rationale**: 5 of 17 measured waits ended at the time limit, and agents call again.
**Alternatives considered**: binding the place to the command instead of the folder; a repeated call often has another command.

## R4. When something is wrong with the line

**Decision**: three cases. A file whose name is no ticket name is skipped and named once in the caller's output; the line goes on. A
ticket that can't be renamed keeps its place, and the next look tries again. Only when no ticket can be written does the caller go
on without the line and record why.
**Rationale**: every build and test of all agents runs through the wrapper, so nothing may stop it. The wrapper makes only names it
understands, so an unknown name is no caller's place and nobody loses a turn when it is skipped. A rename usually fails because
another program has the file open for a moment; CMake itself already tries for about 2 s (2.1 s measured).
**Alternatives considered**: going on without the line in all three cases, as the first version did. One stray file then switched the
order off for every caller until a person removed it, and one failed rename cost a caller its place.

## R5. The reserved token

**Decision**: outside the line.
**Rationale**: the owner reserved it for the critical path (2026-12-18). The critical folder tries it first.
**Alternatives considered**: none; the rule is given.

## R6. A new call right after a kill

**Decision**: a waiting caller holds a lock on `queue/<id>.lock`. The first look of a new call from the same folder tests that lock in
a child process; a free lock means that the caller is gone, and the new call takes its place.
**Rationale**: the system frees the lock when the caller ends in any way, so no time has to pass. The test runs in a child process, so
no handle on the lock stays open in the new caller. A ticket without a lock file keeps the 120 seconds.
**Alternatives considered**: waiting out the 120 seconds, as the first version did: a call within that time started at the end and
never got the old place back.
