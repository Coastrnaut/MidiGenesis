# Contract: privacy notice out-of-date mark and Refresh notice (AI settings page)

Widgets: mark label `aiPrivacyStale` (accessible name "Notice status", hidden while current); button `aiPrivacyRefresh`
"Refresh notice" (accessible name "Refresh notice", always shown and enabled, tab-reachable after the notice).

Public methods (src/gui/ai_settings_page.h):
- `QStringList checkNotice()`: runs the check now, updates the mark, returns the changed line ids (core order).
- `QString noticeMark() const`: the mark text, empty while current.
- `void refreshPrivacy()` (existing): rebuilds the notice; now also stores it and clears the mark. The button calls it.
- `static QString noticeLineName(const std::string& id)`.

Mark text: `Out of date: <N> line<s> of this notice no longer match<es> the current settings (<names>). Choose Refresh
notice to read it again.` where N = 1 gives "1 line ... no longer matches" and N > 1 gives "N lines ... no longer
match"; <names> joined by ", ".

Line names: recipient_header "who receives it", retention_facts "retention facts", title "song title", track_names
"track names", score_context "song summary"; others: the id with "_" read as " ".

Alert (post, not assertive): `The privacy notice in AI settings is out of date; choose Refresh notice to read it again.`
once per new non-empty changed-line set.

Never: a network request, a detection start, a key test, a credential read, a change of the notice text without Refresh
notice (except the page's own setting changes, which rebuild at once as before).
