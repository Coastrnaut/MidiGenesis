# Quickstart: MG-2338
Build `mg_core_tests mg_repo_check`; run `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_065\.ac01|governance\.threat_model(_negative)?|docs\.guide_privacy_security)$"`.
Expected: `model_mgl_validation_check: OK` and the threat-model check clean. See [contracts/threat-register-change.md](contracts/threat-register-change.md).
