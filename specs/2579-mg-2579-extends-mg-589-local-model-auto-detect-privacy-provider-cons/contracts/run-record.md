# Contract: routed run record (dispatchRecordToJson)

Keys (existing unchanged): role, task, source, offline, profileId, kind, requestedModel, responseModel, provider, mock,
sent, ok, failureCode, message. New: `origin` = the profile's canonical origin ("http://127.0.0.1:1234"), "" when no
profile was found or the route is offline.

| Case | origin | requestedModel | responseModel |
|---|---|---|---|
| local 1234, answer reports key | http://127.0.0.1:1234 | qwen/qwen3.8-27b:2 | qwen/qwen3.8-27b |
| local 1235, answer reports none | http://127.0.0.1:1235 | qwen/qwen3.8-27b:2 | "" |
| offline route | "" | "" | "" |
