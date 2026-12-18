# Data model: MG-3698

## Ordered value

An ordered value is one of these:
- null;
- bool;
- a number, kept as its source token, plus a kind (int when it has no `.`, `e`, `E` or letters; float otherwise,
  including NaN, Infinity and -Infinity);
- a string, kept as code points (lone surrogates kept);
- an array;
- an object, kept as a list of (key, value) pairs in source order.

Each value also keeps its raw source span, so the listing can re-emit the native tools unchanged. Values deeper than
the checks need are skipped without recursion.

## Check request (stdin of `check`)

`{"arguments": <any>, "alnum": [<selector key>...]}`.

## Listing

An ordered JSON array. Each tool has name, description and inputSchema (and annotations where the old adapter had
them).
- Order: morph, morph.opportunities, chart.suggest, engines.search, generator.describe, chart.check, chart.extract,
  chart.analyze, chart.review.
- With the handoff root, chart.deliver and chart.experiment follow.

## Rule tables (from the old adapter)

| Tool | Allowed keys | Required keys |
|---|---|---|
| morph | PARAMS, 20 keys | source, sha256, dialect, weights, lane, lead, section |
| morph.opportunities | source, sha256, dialect, lead, scopes, plan, filters, compact | not checked (KeyError stays in Python) |
| chart.suggest | source, sha256, dialect, weights, lead, lane, reference_base64, midi_sha256, bar, limit, prior, plan, require_above | source, sha256, reference_base64, midi_sha256, dialect, weights, lead |
| chart.review and chart.deliver | the 7 required morph keys, lead_section, seconds, diagnostics, diagnostic_rows, compact, reference_base64, midi_sha256, edits, plan, roles, patches, require_above | the 7 required morph keys, reference_base64, midi_sha256, edits |
| chart.experiment | action, run_id, plan, inputs, budget | none |
