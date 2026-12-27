# Contract: lock changes by caller (MG-1622)

| Caller | Lock set | Lock clear without flag | Lock clear with flag |
|---|---|---|---|
| Studio person | ok | ok | ok |
| CLI person / script | ok | ws.service.lock_override_required | ok (author <driver>:lock-override) |
| CLI agent session | ws.service.not_permitted | ws.service.not_permitted | ws.service.not_permitted |
| Agent (MCP, roles) | ws.service.not_permitted | ws.service.not_permitted | ws.service.not_permitted |
