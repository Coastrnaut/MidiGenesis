# Implementation Plan: MG-400 Progress and notifications

**Branch**: `worktree-agent-ade5b958be22aaf8b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free notification center keeps a bounded list of notices (severity, source, key, MG-313 fields, actions, details,
count, sticky, resolved) with coalescing by key, sticky errors resolved by their source, a "banner" query (most severe
unresolved warning/error, newest first) and a job summary from job states. In studio2 a banner row under the project
header shows the banner notice with its actions; a Notifications dock lists the history with details and the job
summary. Sources: document save state (save failure / resolution, MG-313 save-failed text), JobManager::jobFinished
(one notice per job with the actual state) and status-bar messages (coalesced info). Nothing is modal.

Core (`include/midigenesis/shell/notifications.h`, `src/shell/notifications.cpp`, mg_core):
- `enum class Severity {Info, Success, Warning, Error}`; `enum class NoticeSource {Status, Job, Save, Export,
  Provider}`; `struct NoticeAction {id, label}`; `struct Notice {id, key, severity, source, title, happened, safe,
  notSaved, actions, details, count, sticky, resolved, timeMs}`.
- `class NotificationCenter`: `post(Notice) -> id` (coalesces by key: count++, text replaced, unresolved again),
  `resolve(key)`, `dismiss(id)` (only non-sticky or explicitly by the person: errors may be dismissed, which marks them
  resolved), `banner()` (optional most severe unresolved notice >= Warning), `notices()` newest first,
  `kMaxNotices = 200` (oldest resolved/routine dropped first), `subscribe`.
- `struct JobCounts {queued, running, done, failed, cancelled, timeout}`; `JobCounts countJobs(std::vector<std::string>
  states)`; `std::string jobSummaryText(JobCounts)` ("2 running, 1 queued, 1 failed" / "No background jobs").
- `Notice saveFailedNotice(std::optional<std::uint64_t> safeRevision, std::string message)` (MG-313 fields);
  `Notice jobNotice(int id, std::string name, std::string state, std::string message)` (done -> Success, failed/timeout
  -> Error sticky, cancelled -> Info).

Qt:
- `src/gui/notification_area.{h,cpp}`: `NotificationBanner` (`notificationBanner`: title, happened/safe/notSaved
  text, action buttons, Dismiss, Details; hidden when no banner; on a new error posts QAccessibleEvent Alert) and
  `NotificationsPanel` (`notificationsPanel` in dock `dockNotifications`: list `notificationList`, details browser
  `notificationDetails` read-only and focusable, job summary label `jobSummary`, Open Jobs button).
- `NotificationHub` (in notification_area): owns the center, connects to document saveStateChanged, JobManager
  jobFinished/started (JobManager gains `states()` returning all job states and a `jobStarted(int)` signal), and
  QStatusBar::messageChanged; action "retrySave" triggers actionRetrySave.
- StudioShell: banner row under the project header; dock in the catalog (Bottom, shell-only, tabbed with Jobs);
  View > Panels > Notifications (`actionShowNotifications`).

## Technical Context

C++20 MSVC /W4 /WX, Qt 6. Tests: `core.shell_notifications` (coalescing, sticky/resolve/dismiss, banner choice,
bound 200 with routine dropped first, job counting vs an oracle over random state sequences, jobSummaryText, MG-313
fields in saveFailedNotice, jobNotice severities); `test_notifications` (studio2: routine sequence - compose job done,
failing job, export to a temp dir, autosave commit, status message - opens 0 modal windows (application event filter)
and produces the expected notices; injected save failure -> sticky banner with Retry save -> resolved after retry;
job summary equals JobManager states; details have spoken names and keyboard focus; classic unchanged) RUN_SERIAL.
Regression: test_jobs/test_studio (JobManager), test_studio_autosave, keyboard map, focus traversal, naming.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| VI Honest claims | Pass (actual job states, no percentages or estimates) |
| Accessibility | Pass (nonmodal status, alert event for errors, keyboard-reachable details) |

## Project Structure

```text
include/midigenesis/shell/notifications.h, src/shell/notifications.cpp, src/shell/layout.cpp (catalog)
src/gui/notification_area.{h,cpp}, src/gui/studio_shell.{h,cpp}, src/gui/panels.{h,cpp} (JobManager states/jobStarted)
tests/core_standalone/shell_notifications_check.cpp, tests/gui/test_notifications.cpp, tests/shell.cmake
docs/round3/ux/keyboard.md, capability-map.md, inventory; docs/round3/research/notifications.md; source S724
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
