# Data model: MG-2695

No new entity. `Diagnostic` (code, severity, message, hint, location, path) keeps every field; only `message` text of
the thirteen codes changes. The census row (MG-735) is regenerated, not changed in shape. The registry entry's
message template (`resources/mgl/diagnostics.json`) follows the new messages.
