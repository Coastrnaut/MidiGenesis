# Contract: HB shared test code (tests/r6/hb, namespace hb)

Product-free: includes only the standard library, OS headers and tests/harness/ headers; links only mg_test_harness.

- `struct Bins { path midigenesis, studio_core, mg_evidence, python; }` and `Bins parseBins(argc, argv)` for
  `--midigenesis --studio-core --mg-evidence [--python]`.
- `class PipelineRoot` (counterpart of pipeline_plant.Pipeline and runner/plant.Planted):
  `PipelineRoot(ids, deps = {}, const Bins*, bool evidenceBuild = false, bool git = true)`; `root()`, `tmp()`,
  `binRoot()`; `registry()` (JSON value), `writeRegistry(value, rel)`; `commit(msg)`; destructor removes the folders
  (read-only files too, as tmpclean.py).
- `EvidenceRun runEvidence(const Bins&, args, root, cwd, timeout = 900 s)`: `mg_evidence <args> --root <root>`; JSON
  stdout parsed with the HA reader (`doc` empty when stdout is not JSON).
- `std::optional<std::string> contentRoot(runFolder)` from bundle-manifest.json.
- `ZipEntries readZip(path)`: per entry name, raw name bytes, flag bits, method, DOS date/time, external attributes,
  uncompressed bytes (stored entries only; others reported as unsupported).
- Added by MG-971: `pyrandom.h` (Python-compatible seeded generator), `proc_tree.{h,cpp}` (detached start, pause-file
  poll, tree kill). Added by MG-973: `decimal_text.h` (half-even rounding on decimal text).
