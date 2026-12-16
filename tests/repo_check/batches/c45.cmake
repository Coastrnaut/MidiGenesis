# Chore C45 (2026-12-07, the platform plan L5a, WSL finding B3 guard): mg_repo_check source-bytes refuses a raw CR byte not
# followed by LF, and a NUL byte, in tracked *.cpp, *.h, *.cmake and CMakeLists.txt (tools/repo_check/checks/
# source_bytes.cpp). src/mgl/diagnostic.cpp (normalised by MG-985) is a temporary allowlist entry. The parity record
# tests/repo_check/parity/c45.json replaces no file.
mg_add_repo_check(NAME governance.r7_source_bytes CHECK source-bytes
    PASS_REGULAR_EXPRESSION "source bytes: OK")
mg_add_repo_check(NAME governance.r7_source_bytes_selftest CHECK source-bytes ARGS --self-test
    PASS_REGULAR_EXPRESSION "source-bytes self-test: OK")
