# MidiGenesis final reconciliation report (MG-136)

Date: 2026-11-30. Scope: historical round 1, the 136-feature [archived AutoCreator](../rounds/archive/autocreator-round1.md). Historical ledger snapshot: [6de8bf2](https://github.com/Coastrnaut/MidiGenesis/blob/6de8bf2f4e02b6348db4dfc4ac038e554c20a8cb/.autonomy/ledger.json) (`python -I scripts/ledger.py validate` passed at that snapshot). Per-feature tests and evidence:
[feature-evidence.md](feature-evidence.md).

## 1. Reconciliation of all 136 IDs

| State | Count | IDs |
|---|---|---|
| pass | 132 | MG-001–007, 009–101, 103–127, 129–134, 136 |
| blocked | 4 | MG-008, MG-102, MG-128, MG-135 |
| failed | 0 | — |
| missing | 0 | all 136 IDs are present, in order, with Spec Kit artifacts under `specs/` |

Ledger rules enforced by the validator:
- **Ordering:** a feature passes only after its predecessor passes, unless a divergence note records why it is independent. MG-103, MG-129 and MG-130–133 carry such notes.
- **Evidence:** every pass needs a native-Windows gate log whose SHA-256 matches its manifest.
- **Revision:** the source revision of every pass must be an ancestor of HEAD.

### Blocked features (owner actions)

| ID | Why blocked | What unblocks it |
|---|---|---|
| MG-008 CI | Running the workflow requires pushing to GitHub; that is not authorised. `.github/workflows/windows-ci.yml` is committed but has never run | Authorise a push. Confirm the SHA pin for the install-qt action |
| MG-102 MusicXML | Well-formedness, structural checks and fixtures pass. Formal MusicXML 4.0 XSD validation needs the W3C XSD, which is not available offline | Approve obtaining the official XSD |
| MG-128 Hybrid composition | No LLM or neural model is approved or configured. The offline fallback is validated, and the studio LLM path is gated and tested against a local fake server | Approve one exact model, e.g. a Qwen3 instruct build in LM Studio on 127.0.0.1, and configure it as the local endpoint in the Models panel (the repository model manifest was removed on 2026-12-03). A real run then records model id, runtime and timings |
| MG-135 Release candidate | The ZIP builds and launches with Qt and the toolchain removed from PATH. Acceptance requires an install on a clean Windows machine, and tagging needs your authorisation. Distribution is on license hold | Run the ZIP on a clean Windows 11 VM, resolve the license-hold actions, authorise the `v0.1.0` tag |

## 2. Real versus mock or automated-only

Automated gates never count mocks as real model, DAW, device or listening results. These real-world checks
are recorded as separate sub-gates:

| Item | State | Note |
|---|---|---|
| MG-063 Qwen planning, MG-070–074 neural adapters, MG-075 native inference | blocked | No rights review was done; no weights or runtime are installed (no CUDA toolkit, PyTorch or ONNX Runtime). Adapters run only against the mock worker |
| MG-098 FluidSynth | blocked | Not installed or approved; no approved SoundFont. The original oscillator synth is used |
| MG-104 DAW import | blocked | No DAW installed. An independent Python SMF parser validates every bundle |
| MG-130 VisualCore/projectM | blocked | Neither is installed. A v1 interchange and a stdlib sample adapter are delivered |
| MG-093 blind listening | blocked | Requires human participants |
| MG-092, MG-127 listening reviews | pending | No human listening was done |
| MG-099 device audio | pending | The API-level smoke on the default output ("Remote Audio") consumed 142,404 bytes. Audibility was not confirmed by a person |
| MG-119 manual accessibility | pending | Automated QtTest smoke passes. No screen-reader or keyboard-only walkthrough by a person yet |
| MG-123 clean VM | pending | Only a clean-PATH launch on the dev host was done |
| MG-129 overnight campaign | pending | A real 8-job campaign (about 48 s) was interrupted and resumed with measured CPU and GPU. No overnight run was done |

## 3. Measured performance

Measured on an i9-14900K with 64 GB RAM and an RTX A6000 (unused by the engines), MSVC Release.
Details: [performance.md](performance.md).

**Reference song** (160 bars, about 5 min, 6,963 notes), 30 runs. These ran while other compiles were
in progress; p50 is representative.

| Stage | p50 |
|---|---|
| Compose | 7.4 ms |
| Analysis | 20.9 ms |
| WAV render | 1.55 s |
| Full bundle export | 1.69 s |
| MIDI re-read | 1.3 ms |

Peak working set: 272 MiB.

**Other measurements:**
- Compose alone with no concurrent load: p50 8.63 ms, p95 9.06 ms.
- Mock worker IPC round trip: p50 53.7 µs. This measures IPC only, not inference.
- Campaign (8 full-length jobs, population 32): 48.2 s wall and 47.5 s CPU. It used one core, about 3.1 % of the machine. GPU utilisation stayed at or below 14 %, whole-device, not caused by the engine.

## 4. Build, test and package status (MG-134 clean regression, HEAD of the run)

All 15 steps passed from an empty build tree. Evidence: `.autonomy/evidence/MG-134/20261130T050905Z/`.
1. Preflight.
2. Debug build and CTest: 55/55.
3. Release build and CTest: 55/55.
4. Qt-free core build and CTest: 27/27.
5. Install stage.
6. Clean-PATH launch of the installed CLI and studio.
7. CPack ZIP (`MidiGenesis-0.1.0-win64.zip`), extracted and launched.
8. Reproducible rebuild (`/Brepro`).
9. Ledger validation.

**SBOM** (`scripts/sbom.py`): 0 unresolved files in the package.

**Release hold:** remains until the license actions in
[review-register.md](../licenses-review/review-register.md) are resolved:
- the LGPL corresponding-source mechanism for Qt 6.11.1 and FFmpeg 7.1.3;
- confirmation of the VC++ redistribution terms.

## 5. Known limitations

- **Audio:** previews use an original oscillator synth (no samples or SoundFonts), so it is not production audio.
- **Engines:** all 118 strategies are algorithmic and run on the CPU. There is no neural generation until a model is approved.
- **MusicXML:** covers notes, meter, key, parts and ties. Unsupported expression is listed in `quality_report.json`.
- **Studio:** the studio is functional (timeline, piano roll, chords, tracks, transport, variations, library, extensions, local-LLM gating). A first-time-user usability review has not been done.
- **Testing order:** for GUI-only features MG-107–109, 114–119 and 122, the tests were written after the widgets. The ledger records this as a test-first divergence.
- **Wiring gaps, now fixed:** the MG-126 documentation review found studio wiring gaps (recovery prompt, variations, library, export request, LLM path, extensions UI). They were fixed and re-gated in MG-134.
- **Platforms:** Windows x64 MSVC is the only built and tested platform. See [portability.md](../../reference/architecture/portability.md).

## 6. Owner actions (consolidated)

1. **Models:** approve one model license and configure a loopback endpoint (unblocks MG-128 and MG-063). For MG-070–075, do rights reviews, then approve a runtime and specific downloads.
2. **CI:** authorise a push so CI can run (MG-008).
3. **MusicXML:** approve obtaining the MusicXML 4.0 XSD (MG-102).
4. **Clean install:** run the ZIP on a clean Windows 11 VM (MG-123, MG-135).
5. **License hold:** decide the LGPL source-offer mechanism and confirm the VC++ redistribution terms.
6. **Human checks:** listening review (MG-092, MG-127), blind listening (MG-093), screen-reader walkthrough (MG-119), DAW imports (MG-104), and audibility on a local speaker (MG-099).
7. **Optional installs:** install and approve FluidSynth plus a SoundFont (MG-098), and VisualCore/projectM (MG-130).
8. **Release:** after 1–5, authorise tagging `v0.1.0` (MG-135). No tag has been created and nothing has been published.

## 7. Exact next step

Start the local LLM server in LM Studio on `127.0.0.1:1234` and provide the exact model id, quantisation,
license and approval. Then configure it as the local LLM endpoint in the Models panel (the repository model
manifest was removed on 2026-12-03; the endpoint is gated by loopback validation, network mode and consent) and run
`ctest --preset windows-msvc-release` plus a studio "Plan with local LLM" composition. Record MG-128
with the model identity and timings.


> This report is historical round-1 evidence. The active round-2 plan and appended pending ledger are described in [round2-migration.md](../rounds/migrations.md#round-2-scope-migration); this report does not claim any round-2 implementation or current release readiness.
