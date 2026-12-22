# Quickstart: MG-2207

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset
   agent-ninja-release -j 5 --target mg_core_tests midigenesis`
2. Test: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0566\.ac01_name_unsupported_prompt_words|core\.prompt_key|core\.prompt_tempo)$"`
   (through the test token). Expect all pass.
3. Planted fault: `mg_core_tests prompt_key_check unsupported-planted` exits 1 and names the prompts with a missing notice.
4. By hand: `midigenesis generate --prompt "fast dark techno with a wobbly 808 bass" --out x.mid` prints
   `notice: unsupported words ignored: ...` after the key and tempo lines.
