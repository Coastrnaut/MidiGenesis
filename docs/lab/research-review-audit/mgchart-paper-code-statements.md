# Does the MGChart paper describe the program as it is?

RP-735, group R57. Plan written 2026-12-23 at 02:00 EST, before the first verdict. By reading only: no program was run and nothing was built.

## Method (fixed before the results)

The method is that of `paper-code-statements.md`. `docs/lab/paper/mgchart-manuscript.md` names no source files, so its statements about the
program are listed by reading: abstract, Sections 1, 2, 3.2 to 3.5, 4.3, 4.4, 5, 7 and 9. Reader, checker, export and reports are read first.

- **Build.** The build that the text or its HTML comment names. If none is named, this is said, and the statement is checked at main 86b04d6225
  (the main of the paper's last change, 2026-12-23) and at the two prototypes the paper names: 997b3248ff (Section 3.2) and d94d66ce68 (Section 2.2).
- **Verdicts.** *Right*, *wrong*, *unclear*, as there. *True then* means: right at the build it was written about, no longer right on main.
- **Planted check.** One true and one false made-up statement go through the same reading:
  P1 "the funk dialect has a lane TALK"; P2 "the reader refuses a chart whose metre changes from section to section".
- The paper is not edited here. Proposals only.
