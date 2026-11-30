# Quickstart: MG-178 Local Qwen / LM Studio

## Automated (no LM Studio, no model, no network)

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_local_compatible|test_provider_local|test_llm_client|test_consent|test_endpoint_policy|test_netpolicy|test_resilience_http|test_budget_http"
```

Expected: model listing and chat against the 127.0.0.1 mock with no consent and no key; every
remote-policy refusal with zero connections; configuration range checks; no model id in presets.

## Manual, owner-run (MG-181, not part of this gate)

1. In LM Studio, load a model of your choice (for example the owner's planned Qwen 27B instruct
   model) and start the local server (Developer tab). MidiGenesis downloads nothing.
2. In MidiGenesis provider settings choose network mode "local only" and the LM Studio preset
   (`http://127.0.0.1:1234/v1`, adjust the port if changed in LM Studio).
3. Refresh the model list and select the loaded model; set context length and output limit to the
   values shown in LM Studio for that model.
4. Record the run in the MG-181 evidence. A run against a mock never counts as a real model result.
