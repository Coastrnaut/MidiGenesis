# Quickstart: A credential in a tool result is hidden like one in a tool call (MG-4297)

Made-up values, a scripted provider. Nothing is sent.

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.mg_4297\..*|core\.r6_tool_result_redaction|core\.redaction_parity|core\.secret_scan.*|core\.transcript_vault.*)$"
```

Expected: all pass. Planted faults:

| Patch | Fails |
|---|---|
| `planted-4297-text-scan-alone.patch` (the search of today) | `backlog.mg_4297.sent_without_credential` |
| `planted-4297-not-inside-texts.patch` | `backlog.mg_4297.pasted_in_a_comment` |
| `planted-4297-kept-raw.patch` (the task record as today) | `backlog.mg_4297.kept_without_credential` |
| `planted-4297-token-too.patch` (`token` in the list) | `backlog.mg_4297.music_unchanged` |
