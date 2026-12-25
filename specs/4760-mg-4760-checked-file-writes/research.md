# Research: MG-4760

## R1. Why the check of today is too early

`std::ofstream` keeps the last part of the text in a buffer. `if (!f)` straight after `<<` or `write` sees only what was already handed to the system. The rest goes out in `close()` or the destructor, and the destructor can't report
an error. All five writers check at that early point (read in the code: seam preview line 41, metric cards line 72, provenance line 463, picks line 124, theory fixtures lines 87 and 352).

**Decision**: `saveAtomic`. **Rationale**: it exists, checks write, flush and close, and leaves no cut-off file under the wanted name. **Alternatives**: check after `close()`: reports the error, but the cut-off file stays and an older page is already gone.

## R2. The audibility plan

`fs::copy_file` and `fs::remove` get an error code that nobody reads (`studio_audibility.cpp`, lines 199 to 203). The job is then planned with an older, partial or missing mix file.

**Decision**: read, save, check, and compare the folder's hash with the cell's. **Rationale**: the hash also finds a mix that changed after the check at the start.

## R3. How a failure is injected

**Decision**: a switch inside the shared writer that only tests can set in their own process. **Alternatives**: an environment variable (a person could set it by accident); a really full disk (not allowed, not portable).

## R4. New wording for the owner

1. `cannot write <file> into <folder>` for a take of the seam preview, instead of `cannot write the <name> take into <folder>`
2. `the fixture file <file> could not be written; files written so far are left in place`, instead of `a fixture file could not be written; …`
3. `cannot write the pick file <file> in <folder>`, instead of `cannot write the pick files in <folder>`
4. `cannot copy the mix file <file> of title <title> into the job folder`, and the same with `cannot remove the old mix file`
5. `the mix of title <title> changed while the plan was made; run the plan again`
