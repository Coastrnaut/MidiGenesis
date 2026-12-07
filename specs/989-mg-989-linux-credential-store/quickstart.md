# Quickstart: MG-989

Windows (slot root, through the build token):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"
... ctest --preset agent-ninja-release -R "^(qt\.r7_credential_store|qt\.r7_transcript_cipher_linux|test_credentials|test_credentials_multikey|test_key_file|test_ai_account|test_transcript_dpapi|test_audit_replay)$" --timeout 900
```

Expected: all pass; on Windows the real-keyring case reports `SKIP no Secret Service on this machine`.

Linux (after L1/L4): the same two tests; with a running keyring the real round trip runs with a mock key and removes it.
