# Data model: MG-731
- Critique record (event `studio.critique.recorded`, payload schema `mg.studio.critique/1`, subject the revision id): id (the event id), critic (independent|role), role, revision, content_hash, state (recorded|staged), basis, thresholds {flag_threshold, max_findings, metrics[]}, findings (count), report (criticReportToJson), provenance {source offline|mock|replay, provider_class, is_mock, live, cost_usd 0, calls, fallback_reason}, at (UTC).
- No transcript, prompt or credential is stored.
