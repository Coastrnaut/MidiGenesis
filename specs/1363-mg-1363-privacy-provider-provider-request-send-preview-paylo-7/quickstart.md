# Quickstart: MG-1363

After implement (build with the agent preset through the build token):

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0077\.|^core\.final_turn$|^core\.budget_deadline$" -j 8
```

Expected: the ceiling cases pass, the planted hidden retry is reported as `ceiling.hidden_call`, the 429 case shows one
request, `arm_wait=1500`, the fake clock at +1500 ms before the next send, and no rollover record.
