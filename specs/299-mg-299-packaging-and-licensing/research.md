# Research: MG-299 Packaging and licensing

All facts below were read offline on the development host on 2026-11-30. No network access was used.

## R1 Qt LGPL relinking and corresponding source

- **Decision**: keep dynamic linking of unmodified Qt 6.11.1 and FFmpeg n7.1.3 DLLs (replaceable by the user), ship
  the LGPL-3.0/GPL-3.0 and LGPL-2.1 texts (already done in MG-133), add an explicit relinking and source section to
  the notices, and leave the corresponding-source mechanism (written offer vs. source mirror) as open owner
  decision OD-1.
- **Rationale**: S082 (Qt LGPL obligations) and the installed Qt license file S171 (LGPL-3.0 section 4: combined
  works; section 4(d)(1) suitable shared-library mechanism; section 4(e) installation information applies to
  "User Products") cover relinking; the choice of source mechanism carries cost and duration commitments only the
  owner can accept.
- **Alternatives**: committing a Qt source mirror (large, needs owner storage decision); written offer text
  (a three-year commitment by the owner) — both left to the owner.

## R2 VC++ runtime redistribution

- **Decision**: keep deploying the CRT DLLs via `InstallRequiredSystemLibraries`; claim stays open owner decision
  OD-2. Alternative recorded: ship nothing and require the user to install the Microsoft `vc_redist.x64.exe`.
- **Rationale**: the local Visual Studio 18 `Licenses/1033/Redist.txt` (S170) contains only a pointer to the online
  distributable-code list (aka.ms/vs/18/redistribution); the list itself could not be read offline, so the exact
  file coverage is not verified.

## R3 Optional assets

- **Decision**: FluidSynth (+ SDL3, libsndfile), SoundFonts, libprojectM, GLEW, presets and model weights are
  not-shipped claims with forbidden file patterns; the checker refuses them in any package.
- **Rationale**: dependencies.json and notices already state they are user-installed (MG-294, MG-296).

## R4 API terms and local model

- **Decision**: Anthropic API (S073 Commercial Terms) and LM Studio/Qwen are user-side; no key, model, weights or
  app shipped. The local GGUF file (S172) carries no `general.license` key, so the Apache-2.0 statement is not
  verified offline; recommending a model in user docs is OD-5.

## R5 SBOM

- **Decision**: reuse `sbom.py --package`; the new checker cross-checks the SBOM's `./package/` files against
  the package manifest (presence, SHA-256, concluded license not NOASSERTION).

## R6 Clean machine

- **Decision**: Windows Sandbox procedure written in the review; claim pending-human-validation; the agent does
  not run it (needs an interactive desktop session and owner observation).
