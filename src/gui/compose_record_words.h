#pragma once
// MG-5309: every sentence about the cost record of songs without a song folder, in one place (defaults for the owner; all of them speak
// about cost, limits or a request that may have been billed). `path`: the file or the folder that the sentence names.
#include <QString>
#include <vector>

#include "midigenesis/workspace/utc_time.h"

namespace mg::gui::composewords {

struct Asked {  // one request that has no recorded end
    std::string model;
    mg::ws::UtcTime at;
};

// ---- Compose with Claude sends nothing ----
QString cannotWrite(const QString& folder);
QString missing(const QString& path);
QString damaged(const QString& path);
QString newer(const QString& path);
QString busy(const QString& path);
QString notNow(const QString& path);
QString useNotEntered(const QString& path, bool replaced);  // the answer came, so no second request goes
QString signSentence();                                     // the content of compose-calls-begun.txt; no path

// ---- the start of the studio ----
QString interrupted(const std::vector<Asked>& all);  // the oldest first; at most 10 lines
QString startMissingOrDamaged(const QString& path);
QString startNewer(const QString& path);
QString startNotNow(const QString& path);

// ---- MG-4878: a model on this computer ----
QString localMayBeLost(const std::vector<Asked>& all);  // the oldest first; at most 10 lines
QString localNotNoted(const QString& path);

// ---- Start a new count ----
QString newCountQuestion(const QString& path, const std::vector<Asked>& open, bool complete);
QString nothingChanged();
QString newCountStarted(mg::ws::UtcTime at);
QString newCountOfWindowOnly(const QString& path, mg::ws::UtcTime at);
QString newCountRefused(const QString& path);
QString newCountNotRenamed(const QString& path);
QString newCountNotWritten(const QString& path, bool damagedKept);

}  // namespace mg::gui::composewords
