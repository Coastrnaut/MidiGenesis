# Feature Specification: MG-002 Native toolchain

**Feature Branch**: `main` (spec directory `002-mg-002-native-toolchain`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-002 Native toolchain: Pin supported Visual Studio MSVC, Windows SDK, CMake and matching Qt 6 MSVC x64 ABI; discover via vswhere and Qt paths. Acceptance: Clean Windows host configures without WSL, MinGW or hardcoded developer paths."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which toolchain discovery order applies when several Qt kits exist? → A: CMAKE_PREFIX_PATH/Qt6_DIR, then QTDIR/MIDIGENESIS_QT_DIR, then highest <SystemDrive>/Qt/6.x/msvc20xx_64.
- Q: Must Visual Studio 2022 be supported? → A: Yes via the windows-msvc-vs2022 preset; only VS 2026 is verified on the reference host.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Contributor learns whether their machine can build (Priority: P1)

A contributor runs one preflight command and receives a machine-readable report of compiler, SDK, build tool, version control and UI toolkit kits, with every missing item named.

**Why this priority**: Toolchain mismatch is the most common first-day failure.

**Independent Test**: Run preflight; report lists all components and exits 0 on a complete host, non-zero with named problems otherwise.

**Acceptance Scenarios**:

1. **Given** a complete host, **When** preflight runs, **Then** the report has ok=true and lists the discovered kits
2. **Given** a host lacking the UI toolkit, **When** preflight runs, **Then** the report names the missing kit and exits non-zero while noting the core-only build still works

### User Story 2 - Configure without personal paths (Priority: P1)

Configuration discovers the toolchain from standard locations or explicit developer settings and refuses incompatible kits.

**Why this priority**: Committed personal paths break every other machine.

**Independent Test**: Configure from a clean tree with no user preset; run the ABI policy and hygiene tests.

**Acceptance Scenarios**:

1. **Given** no user settings, **When** the project is configured, **Then** the UI toolkit is found in the default location
2. **Given** a MinGW, 32-bit or pre-6.5 kit, **When** the ABI policy evaluates it, **Then** the kit is refused with a reason

### Edge Cases

- Several kits installed: highest compatible version wins unless overridden.
- Non-standard kit location: warning, not failure.
- Older Visual Studio only: use the VS 2022 preset; VS 2019 unsupported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide a preflight command that reports compiler, SDK, CMake, Git, UI toolkit kits, GPU (informational) and disk space as JSON.
- **FR-002**: Preflight MUST locate Visual Studio via its installer query tool, not fixed paths.
- **FR-003**: Configuration MUST refuse MinGW, 32-bit and pre-6.5 UI toolkit kits and warn on non-standard kit locations.
- **FR-004**: No tracked build or source file may contain a personal absolute path.
- **FR-005**: Configuration MUST NOT use WSL or MinGW at any step.
- **FR-006**: A preset for Visual Studio 2022 MUST exist alongside the default Visual Studio 2026 preset.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Preflight completes in under 30 seconds and lists 100% of required components.
- **SC-002**: 7/7 ABI policy cases classify correctly.
- **SC-003**: 0 personal paths across tracked build/source files.
- **SC-004**: Clean configure succeeds on the reference host with no user preset.

## Assumptions

- VS 2022 preset correctness is verified only by CI (MG-008), not on the reference host.
- GPU detection is informational and never required.
