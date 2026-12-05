# Data model: MG-856 (R6-281)

- **Attribution record** (embedded JSON, schema `midigenesis.qt-attribution` v1): qt_version, docs, shipped
  [{path, qt_module, doc_module}], modules {doc_module: {name, pages}}, components [{id, module, page, title,
  license, sha256}]; keys sorted, indent 1, `</` written as `<\/`.
- **Package report** (`midigenesis.package-manifest` v1): source, file_count, total_bytes, launch_checks
  [{command, exit_code}], clean_path_launch, gui_launch_skipped, problems, files [{path, bytes, sha256}]; indent 2.
- **SBOM**: SPDX 2.3 document (packages, files, relationships, hasExtractedLicensingInfos); indent 2.
- **Distribution report** (`midigenesis.distribution-report` v1): status_counts, open_owner_decisions,
  owner_holds, pending_human_validation, package_files, problems.
- **Launch results** (driver to check-package): one line per launch `exit<TAB>program<TAB>args...` followed by a
  stderr excerpt line prefixed `stderr<TAB>` (format in contracts/cli.md).
- **Parity record** (tests/repo_check/parity/r6-281.json): checks [{check, tests, replaces, cases [{case, old, new}]}]
  with exit, defects, defects_digest.
