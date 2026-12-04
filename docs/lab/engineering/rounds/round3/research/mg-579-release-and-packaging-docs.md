# MG-579 Release and packaging docs: research notes

Three new sources (S970..S972), official documentation read once each on 2026-12-01. Reused: S170, S171, S200, S201
(MG-299 packaging review).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S970 | The Qt Company, Qt for Windows - Deployment | The Windows Deployment Tool; Usage; Shared Libraries | windeployqt gathers the libraries and plugins an executable depends on; it copies the compiler runtime by default and advises the official redistributable for end users. | The documented Qt modules must follow the build files; a checker keeps them equal. | Hand-maintained list; staged-package inspection | `governance.release_docs_negative` (module cases) |
| S971 | Microsoft, Redistribute Visual C++ Files | Install the redistributable packages; Install individual redistributable files | The redistributable package is recommended because it is serviced automatically; app-local DLLs are possible but not recommended for servicing. | Recording the caveat beside OD-2 lets the owner choose before a release without re-deciding OD-2. | Ship vc_redist.x64.exe; merge modules (deprecated) | `governance.release_docs` (OD-2 words), review of packaging.md section 4 |
| S972 | Microsoft, Windows Sandbox | Overview; edition requirements | Disposable, pristine, hypervisor-isolated Windows; host software absent; networking can be disabled; Pro/Enterprise/Education only. | A sandbox is a cheap manual clean-machine check of the ZIP, kept separate and owner-pending. | Hyper-V script (stronger); dev-host clean PATH (not clean) | owner-validation.md section; `governance.release_docs` (owner rows) |

Findings applied:

- The MG-299 module list predates MG-429: Qt OpenGL and OpenGLWidgets are now linked optionally; the packaging review
  and license register gained a Round 3 amendment, and `docs/lab/engineering/release/packaging.md` carries the checked list.
- The package installs only `midigenesis.exe` and `midigenesis_studio.exe`; the Round 3 workspace CLI and the MCP server
  are not installed (known gap, backlog).
- Tension recorded, not resolved: OD-2 ships app-local CRT DLLs (allowed by S200) while S970 and S971 recommend the
  redistributable package for servicing.

Limitations:

- No package was rebuilt; DLL expectations for the optional modules are unverified until the next staged package check.
- Documentation pages are living documents; re-verify S200 and S971 at release time.
- Nothing here is legal advice; OD-3 and counsel review stay with the owner.
