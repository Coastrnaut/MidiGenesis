# Contract: studio transcript expiry (`midigenesis/qt/transcripts.h`, namespace `mg::qt`)

```cpp
struct TranscriptExpiry {
    int entriesRemoved = 0, filesDeleted = 0, filesShortened = 0;
    QStringList failed, undated, foreign;   // file names (no folder part), sorted
    bool changedNothing() const;
    QString text() const;                   // "" when changedNothing()
};
TranscriptExpiry TranscriptStore::planExpiry(const QDateTime& now) const;  // deletes and writes nothing
TranscriptExpiry TranscriptStore::expire(const QDateTime& now);           // deletes and rewrites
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

## Provider studio (src/gui/provider_studio.h)

```cpp
qt::TranscriptExpiry expireTranscripts();                              // runs now; updates the note
void setTranscriptClock(std::function<QDateTime()> clock);             // tests; default current UTC time
void setTranscriptDeleteConfirmation(std::function<bool(const QString&)> confirm);  // tests; default Yes/No box
bool setTranscriptRetention(int days);  // lower + something to delete: asks; false when declined or invalid
QString transcriptNoteText() const;
```

Expiry runs at construction, in `setTranscriptDirectory`, after every transcript write and every 60 minutes
(`studioTranscriptExpiryTimer`). Transcript note (`studioTranscriptNote`) shows the latest non-empty expiry result
after the retention sentence.
