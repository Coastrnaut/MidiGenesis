# Quickstart: MG-1459

Build `mg_core_tests mg_qt_tests midigenesis_ws mg_studio` (agent-ninja-release), then:

    ctest --preset agent-ninja-release -R "^(cli\.studio_critique\.local_qwen|core\.studio_critique_local_qwen|core\.r6_studio_critique_run|cli\.r6_studio_critique|core\.studio_critique_s5a|cli\.studio_critique_s5a_loopback)$"

Expected: all pass. The local_qwen test uses only a planted loopback stand-in and a closed port; it never contacts LM Studio.
