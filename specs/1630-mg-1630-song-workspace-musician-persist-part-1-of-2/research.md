# Research: MG-1630

- Decision: reuse the MG-878 script under a second name. Rationale: it already proves every part of the AC; a copy
  would drift. Alternative: a new C++ check (rejected: duplicates the script).
- Decision: separate work folders. Rationale: the script deletes and recreates WORK; two tests sharing it could race in
  a parallel ctest run.
- Decision: an explicit database check beside the listing check. Rationale: the listing already catches it, but the
  failure message then names the AC's failure. CMake's recursive glob lists hidden names too, so a lock file would show.
