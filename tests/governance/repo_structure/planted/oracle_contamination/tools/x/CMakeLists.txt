# MG-1026 planted contamination (never built): a tool target that compiles an oracle source. The check must report it.
add_executable(planted_tool main.cpp "${PROJECT_SOURCE_DIR}/tests/oracles/fileformat/sha256.cpp")
