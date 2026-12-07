# Research: MG-987

- R1 git start: wide pipe through the seam (`runCommand`, the same runner as the Spec Kit script start). cmd's rule: with more than two quotes it strips the first and last quote of
  the /c text, so `"git -C "C:/x" status"` runs `git -C "C:/x" status`, the same text the narrow `_popen` ran.
  Alternative kept narrow `_popen`: would need a second seam primitive; rejected.
- R2 traits: Python semantics of the original (os.linesep, PureWindowsPath lower-case ordering, cp1252 console) map to
  `kTextNewline`, `kCaseInsensitiveFileNames`, `kWindows`; `if constexpr` keeps the dead branch compiled on both
  platforms (catches POSIX-only compile errors on Windows).
- R3 allowlist: tooling_portable reports a permanent entry that no longer hits as a defect, so the process.cpp entry is
  removed in the same change.
- R4 job_run: a job object has no POSIX equivalent; the seam primitive `runOwnedTree(argc, argv)` owns the platform
  branch (Windows: the C6 + C23 code moved verbatim, only `wmain()` became the seam function, which still reads the raw
  command line with GetCommandLineW and sets the error mode as its first statement; POSIX: execvp, as before). It lives
  in separate files (tree_runner_windows.cpp / _posix.cpp) so the general seam files stay small. Done after C23
  landed (shared file). Alternative: keep main.cpp with `_WIN32` on the allowlist; rejected, the owner's seam rule.
