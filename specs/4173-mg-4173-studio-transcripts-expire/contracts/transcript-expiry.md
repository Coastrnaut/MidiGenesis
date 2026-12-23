# Contract: studio transcript expiry (`midigenesis/qt/transcripts.h`, namespace `mg::qt`)

```cpp
struct TranscriptExpiry {
    int entriesRemoved = 0, filesDeleted = 0, filesShortened = 0;
    QStringList failed, undated, foreign;   // file names (no folder part), sorted
    QDateTime oldestRemoved, newestRemoved; // dates of the removed entries that have one; invalid when none
    int entriesHeld; QStringList held;      // expired but dated before keepUpTo (retention 0: all): kept (the person said no)
    bool changedNothing() const;
    QString text() const;                   // "" when changedNothing()
};
TranscriptExpiry TranscriptStore::planExpiry(const QDateTime& now, const QDateTime& keepUpTo = {}) const;  // deletes nothing
TranscriptExpiry TranscriptStore::expire(const QDateTime& now, const QDateTime& keepUpTo = {});           // deletes and rewrites
int TranscriptStore::purgeExpired(const QDateTime& now);                  // = expire(now).entriesRemoved (MG-179 callers)
bool TranscriptStore::deleteSession(const QString& id);                   // only a studio transcript file
int TranscriptStore::deleteAll();                                         // only studio transcript files
Result<bool> TranscriptStore::append(const TranscriptEntry&);             // new: transcript.io when <id>.json exists
                                                                          // and is not a studio transcript
```

Guarantees:
- Only regular, non-link `*.json` files directly in `directory()` are listed; nothing else is opened.
- A file not classified as a studio transcript is never written or deleted.
- No network, no provider, no other folder.

## Stored retention (`midigenesis/qt/studioprefs.h`, namespace `mg::qt`; reader a44 faults 1 and 2)

```cpp
enum class RetentionState { Stored, NotStored, UnknownVersion, Damaged, OutOfRange, Unreadable };
struct StoredRetention {
    RetentionState state; int days;               // days only when stored()
    std::optional<int> confirmedDays, declinedDays;  // the person's answer, per setting
    std::optional<QDateTime> declinedAt;          // the time of the no; nullopt with declinedDays set = unreadable
    bool stored() const; QString reason() const;  // reason "" when stored()
};
StoredRetention readStoredRetention(QSettings&);      // never falls back to a default
void saveRetentionAnswer(QSettings&, int days, bool agreed, const QDateTime& at = {});  // yes: confirmed, clears the no; no: declined at `at`
void saveStudioProviderPrefs(QSettings&, const StudioProviderPrefs&, bool writeRetention = true);
```

Keys in group `studio/`: `transcriptRetentionDays` (0..365), `transcriptRetentionConfirmedDays`,
`transcriptRetentionDeclinedDays` (0..365; anything else counts as no answer), `transcriptRetentionDeclinedAt` (ISO 8601
UTC with milliseconds). Stored only when `QSettings::status()` is
`NoError`, the settings file (INI) is a readable file or absent, `version` is stored and equals 1, and the retention is a
whole number in 0..365. `loadStudioProviderPrefs` is unchanged (per-field defaults) and is never used to delete.

## Provider studio (src/gui/provider_studio.h)

```cpp
qt::TranscriptExpiry expireTranscripts();                              // runs now; updates the note
void setTranscriptClock(std::function<QDateTime()> clock);             // tests; default current UTC time
void setTranscriptDeleteConfirmation(std::function<bool(const QString&)> confirm);  // tests; default Yes/No box
bool setTranscriptRetention(int days);  // something to delete: asks; false when declined or invalid; a set value is confirmed
QString transcriptNoteText() const;
```

Expiry runs at construction, in `setTranscriptDirectory`, after every transcript write and every 60 minutes
(`studioTranscriptExpiryTimer`). Each run reads the stored retention again (`readStoredRetention`); not stored: deletes
nothing, note "Transcripts not expired: the stored transcript retention cannot be used (<reason>); nothing was
deleted." Stored but not confirmed and the preview not empty: declined for this setting → nothing, note "... kept: you
said no ... not asked again until you change the setting."; otherwise the question (entries, files, folder, oldest and
newest local date; at construction it waits for the event loop) through `confirmDelete_`; the answer is saved; yes →
expire with the same `now`. Only `setTranscriptRetention` writes the retention; other saves keep the stored value. A
write reads the stored retention first and is refused ("Transcript not written: ...") when it cannot be used.
A no holds back only the entries it named (`keepUpTo = declinedAt - days`); `keptTranscriptEntries()` counts them,
`deleteKeptTranscripts()` and the button `studioDeleteKeptTranscripts` (visible only while some are kept) delete them
and confirm the setting. `asking_` guards both questions: while one is open, `expireTranscripts()` returns at once. Transcript note (`studioTranscriptNote`) shows the latest non-empty expiry result
after the retention sentence.
