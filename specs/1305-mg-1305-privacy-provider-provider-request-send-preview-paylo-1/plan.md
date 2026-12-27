# Implementation Plan: MG-1305 Field categories in the send preview, and a way to it from a failure notice

**Branch**: `feat/spec-ahead-3` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

| Part | Id | Scope | Estimate |
|------|----|-------|----------|
| Categories | MG-1305 | a Qt-free category list from the privacy policy, the redaction report and the request; `PayloadPreview` carries it and `renderPayloadPreview` prints it; a wire test with seeded details | about 2 h |
| Handoff | MG-1305-gui | payload failure notices offer `inspectPayload`; `NotificationHub::runAction` runs the MG-392 command `actionInspectPayload`, which opens the payload dialog on the failing provider session's last request | about 2 h |

## Technical Context

**Language/Version**: C++20; Qt 6 for mg_qt and mg_gui only
**Primary Dependencies**: mg_core (`mg::ai` privacy), mg_qt (payload preview, approval), mg_gui (provider studio, notices), mg_core `mg::shell` (dispatcher, notices)
**Storage**: none new; the failing session's last request is held in memory
**Testing**: QTest `mg_qt_tests test_payload_inspector <slot>` (loopback mock HTTP server, fake keys) and `mg_studio_tests` slots (offscreen)
**Constraints**: Qt-free core; zero outbound beyond loopback; no key read or logged; MG-487 digest gate unchanged

## Code facts (read 2026-12-22)

- include/midigenesis/qt/payload.h:31-46 `PayloadPreview` (destination, leavesComputer, body byte-identical to the
  transmitted body, `report`, url, `bodySha256`); `renderPayloadPreview` (src/qt/payload.cpp:109-135) prints destination,
  policy, digest and redaction counts, headers and the body, then `redactSecrets`.
- src/qt/payload.cpp:29-48 `defaultPrivacyPolicy` adds the user name and computer name as personal terms.
- include/midigenesis/ai/privacy.h:19-30 `PrivacyPolicy` (shareTitle, shareTrackNames, secrets, personalTerms) and
  31-38 `RedactionReport` (paths, emails, secrets, personal, trackNames).
- `PayloadApproval::consume` refuses `payload.mismatch` / `payload.not_approved`; `approve` refuses
  `payload.policy_refused` / `payload.empty` (payload.h:55-63). This is the existing guard for scenario 1.3 (FR-003).
- src/gui/provider_studio.cpp:1072-1079 `inspectPayload` opens `PayloadInspectorDialog` (or the injected inspector);
  callers at 602 (batch) and 1025 (connectivity check); `sessionId_` (provider_studio.h:130).
- src/gui/notification_area.h:21-41 `NotificationHub::runAction` handles only retrySave, openJobs, details, dismiss
  (notification_area.cpp:71-82): an action id it does not know does nothing, which is the "catalogue-only" fault.
- include/midigenesis/shell/commands.h:43-52 `CommandDispatcher::add(spec, handler, enabled)`; refusal order unknown ->
  disabled -> no_song -> read_only -> stale; src/gui/shell_presentation.h:23 owns one dispatcher per studio window.
- tests/qt/test_payload_inspector.cpp (slots 82-223) uses tests/support/mock_http_server.h on 127.0.0.1 with fake keys.

## Design

MG-1305 (categories):
1. Qt-free `std::vector<FieldCategory> payloadFieldCategories(const PrivacyPolicy&, const RedactionReport&, bool hasSongFacts, bool hasTitle, bool hasTrackNames)`
   in include/midigenesis/ai/privacy.h / src/ai/consent/privacy.cpp (the file that holds `RedactionReport`): one entry
   per category of contracts/field-categories.md, with `where` = sent | local and `present` = this request carries a value.
   Title and track names are `sent` only when the policy shares them; user name, computer name, paths, e-mails and keys
   are always `local` (they are redacted before sending).
2. `PayloadPreview::categories` filled by `previewClaudePayload`, `previewClaudeBatchPayload` and
   `previewCompatiblePayload` from the same policy and report they already use; `renderPayloadPreview` prints a
   "What leaves and what stays" block after the redaction line (contract wording).
3. No change to the approval gate: a preview built with other sharing choices has another digest and is refused by
   `consume` (`payload.mismatch`); the test plants exactly that (scenario 1.3).

MG-1305-gui (handoff):
4. `ProviderStudio` keeps, per session, the renderer of its last request (in memory) and, when a send ends with a payload
   failure code (`payload.not_approved`, `payload.mismatch`, `payload.policy_refused`, `privacy.*`), emits
   `payloadFailed(sessionId, code, message)`.
5. The studio window posts an MG-400 notice (source provider, key `payload:<session>`, severity error) with action
   `{id "inspectPayload", label "Show what would be sent"}` and registers the MG-392 command `actionInspectPayload`
   (enabled while the notice's session is open). `NotificationHub::runAction("inspectPayload", notice)` dispatches that
   command; the command search reaches the same command.
6. The command opens `PayloadInspectorDialog` with the failing session's renderer; when that session is closed it shows
   "That provider session is closed; nothing was opened." and opens no dialog.

## Constitution Check

- Qt-free core: item 1 in mg_core, no Qt. PASS.
- Offline and consent: nothing sends; "Do not send" stays default; MG-487 gate unchanged. PASS.
- Privacy: keys only as a category; fake keys planted at run time; no log of a key. PASS.
- Replay: no stored format changes (FR-008). PASS.
- GUI split: items 4-6 are MG-1305-gui. PASS.

## Project Structure

```text
include/midigenesis/ai/privacy.h, src/ai/consent/privacy.cpp   # FieldCategory, payloadFieldCategories
include/midigenesis/qt/payload.h, src/qt/payload.cpp           # PayloadPreview::categories, rendering
src/gui/provider_studio.{h,cpp}                                # last request per session, payloadFailed (gui part)
src/gui/notification_area.cpp, src/gui/shell_presentation.cpp  # notice action, command (gui part)
tests/qt/test_payload_inspector.cpp                            # slots fieldCategoriesMatchTheWire, previewMismatchSendsNothing
tests/gui/test_payload_failure_handoff.cpp                     # new, gui part
tests/privacy_provider_r7.cmake                                # registrations
```

## Complexity Tracking

None.
