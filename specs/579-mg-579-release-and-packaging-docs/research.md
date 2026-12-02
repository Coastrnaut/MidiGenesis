# Research: MG-579 Release and packaging docs

Sources S970..S972 (docs/research/sources.json, source-register.md; note docs/round3/research/mg-579-release-and-packaging-docs.md).

## D1 Qt modules come from the build files, not from prose

- Decision: the checker derives shipped/optional/test-only modules from the CMake files.
- Rationale: S970 (Qt, Qt for Windows - Deployment, "The Windows Deployment Tool": windeployqt scans the executable
  for its Qt dependencies) means the deployed DLLs follow what is linked; the documented list must follow the build.
- Alternatives: inspect a staged package (needs a rebuild; deferred to the pre-release re-check).

## D2 VC++ runtime: OD-2 stands, servicing caveat recorded

- Decision: keep app-local CRT DLLs (OD-2) and document Microsoft's recommendation for central deployment.
- Rationale: S971 (Microsoft Learn, Redistribute Visual C++ Files, "Install individual redistributable files": app-local
  installation is possible but not recommended for servicing reasons; the redistributable package enables automatic
  updates). S970 also prefers the official redistributable installer. The owner decided OD-2 with the official
  distributable list (S200); this feature records the caveat, it does not re-decide.
- Alternatives: ship vc_redist.x64.exe (owner decision needed; recorded as an option).

## D3 Clean-machine checks are owner-only and separate

- Decision: an own section with the Hyper-V script (MG-123/MG-299/MG-351) and Windows Sandbox as a lighter manual
  alternative; every row owner-pending until real evidence is recorded.
- Rationale: S972 (Microsoft Learn, Windows Sandbox overview: disposable, pristine instance each launch, host software
  not available, Pro/Enterprise/Education only) supports a clean environment without developer tools.
- Alternatives: dev-host clean-PATH launch only (already done; not a clean machine).

## D4 Package content change deferred

- Decision: document that `midigenesis_ws` and `midigenesis_mcp` are not installed; backlog item.
- Rationale: changing install rules needs a staged rebuild, SBOM, check_package and distribution re-review; release is on hold.
