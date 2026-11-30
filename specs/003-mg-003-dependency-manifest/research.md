# Research: MG-003 Dependency manifest

## Package manager
- **Decision**: No vcpkg; official Qt installer
- **Rationale**: Only one third-party runtime dependency; vcpkg Qt is a multi-hour source build
- **Alternatives**: vcpkg manifest with Qt port; Conan
