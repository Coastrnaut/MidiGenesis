# Contract: session view restore (MG-404)

Service: `Result<std::optional<std::string>> viewPreference(scope, key)`; `Status setViewPreference(scope, key, value)`
- errors `ws.service.view_scope`, `ws.service.view_key`, `ws.service.view_value` (limits), `ws.service.read_only`.

Shell: on `StudioDocument::projectOpened` the shell restores the view of the opened project's branch (or the file's);
view changes save after 1 s and at close. Restoring never commits; the revision token is unchanged.

Text example: `{"active":5,"hidden":[3,7],"inspector":true,"level":"professional","rowHeight":10,"scrollX":3840,
"scrollY":400,"v":1,"workspace":"edit","zoomDen":8,"zoomNum":1}`
