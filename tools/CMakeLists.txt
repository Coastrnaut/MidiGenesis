# Development tools built with the normal presets and never installed (MG-836, R6-260; MG-837, R6-261).
# Portable rule (owner 2026-12-04): standard C++20 plus CMake and CTest only; no Windows-only headers or calls.
add_subdirectory(repo_check)
add_subdirectory(ledger)
# MG-860 (R6-285): MusicXML schema validator on libxml2 (built only when libxml2 is installed; tests skip otherwise).
add_subdirectory(musicxml_xsd)
