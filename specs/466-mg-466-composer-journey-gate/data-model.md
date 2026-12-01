# Data model: MG-466 Composer journey gate

## Journey fingerprint (compared across close/reopen)

| Field | Source |
|---|---|
| mainToken | head token of `main` |
| branches | sorted (name, head revision) of all branches |
| decisions | number of decision records |
| candidates | sorted candidate record hashes of the revised task |
| assignments | provider profile of the switched and the offline task |
| brief | canonical brief draft text |
| instructions | hashes of stored region instructions |
| costs | cost-view totals text of the journey's budget period |
| auditRows | number of provider audit rows (must stay 0) |

## Report (report.json)

`{ "steps": [{"name","ok","detail"}], "fingerprint": {...}, "mock": "...", "real_api": "owner-pending",
"listening": "owner-pending", "network_requests": 0, "divergences": [...] }`
