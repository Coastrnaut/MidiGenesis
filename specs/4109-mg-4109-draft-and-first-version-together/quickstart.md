# Quickstart: MG-4109

```powershell
ctest --preset agent-ninja-release -R "^ws\.mg4109_" --output-on-failure
```

Expected: `ws.mg4109_draft_together` prints "PF-1 old order: 1 branch and 1 record more (caught)" and ends
`mg4109_draft_together_check: OK`; `ws.mg4109_draft_together_mcp` ends `mg4109_draft_together_mcp_check: OK`;
`ws.mg4109_draft_second_reader` prints "PF-1 old order: the second reader saw an empty draft (caught)" and ends
`mg4109_draft_second_reader_check: OK`.
