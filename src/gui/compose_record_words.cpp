#include "compose_record_words.h"

#include <QCoreApplication>
#include <QDir>
#include <QStringList>
#include <algorithm>

namespace mg::gui::composewords {

namespace {
QString words(const char* text) { return QCoreApplication::translate("ComposeRecord", text); }
QString shown(const QString& path) { return QDir::toNativeSeparators(path); }
// "2026-12-28 09:00"
QString minuteOf(mg::ws::UtcTime at) {
    const std::string t = mg::ws::formatUtc(at);
    return QString::fromStdString(t.substr(0, 10) + " " + t.substr(11, 5));
}
// One line each, then the number of the others.
QString lines(const std::vector<Asked>& all) {
    constexpr std::size_t kShown = 10;
    QStringList out;
    for (std::size_t i = 0; i < std::min(all.size(), kShown); ++i)
        out << words("%1, %2 UTC").arg(QString::fromStdString(all[i].model), minuteOf(all[i].at));
    if (all.size() > kShown) out << words("and %1 more").arg(all.size() - kShown);
    return out.join(QLatin1Char('\n'));
}
}  // namespace

QString cannotWrite(const QString& folder) {
    return words("Not sent: this song has no song folder, and the request could not be entered in the cost record for such songs (%1 cannot be written). "
                 "Make sure that MidiGenesis can write to that folder.").arg(shown(folder));
}
QString missing(const QString& path) {
    return words("Not sent: the cost record for songs without a song folder (%1) is missing, so it is not known how much of your limits is used. Put the "
                 "file back, or choose Start a new count beside your limits.").arg(shown(path));
}
QString damaged(const QString& path) {
    return words("Not sent: the cost record for songs without a song folder (%1) can't be read, so it is not known how much of your limits is used. Put a "
                 "good copy back, or choose Start a new count beside your limits; the damaged file is kept.").arg(shown(path));
}
QString newer(const QString& path) {
    return words("Not sent: the cost record for songs without a song folder (%1) was written by a newer version of MidiGenesis. Use that version for this "
                 "song, or make a song folder with File > New song...").arg(shown(path));
}
QString busy(const QString& path) {
    return words("Not sent: another MidiGenesis studio was using the cost record for songs without a song folder (%1). Try again.").arg(shown(path));
}
QString notNow(const QString& path) {
    return words("Not sent: the cost record for songs without a song folder (%1) can't be opened at the moment, so it is not known how much of your limits "
                 "is used. Nothing in it was changed. Try again, or make a song folder with File > New song...").arg(shown(path));
}
QString useNotEntered(const QString& path, bool replaced) {
    return words("The use of this answer could not be entered in the cost record for songs without a song folder (%1), so no second request was sent.")
               .arg(shown(path)) +
           QLatin1Char(' ') +
           (replaced ? words("The cost record was replaced meanwhile, so this request no longer counts against your limits.")
                     : words("The request counts with its highest possible cost."));
}
QString signSentence() {
    return words("MidiGenesis keeps the record of requests from songs without a song folder in the folder compose-calls beside this file: Compose with "
                 "Claude, and requests of the composer session to a model on this computer.");
}

QString interrupted(const std::vector<Asked>& all) {
    if (all.size() == 1)
        return words("MidiGenesis ended before this request of Compose with Claude had a recorded end: %1, asked %2 UTC. It may have been billed. It counts "
                     "against your limits for songs without a song folder and is not sent again.")
            .arg(QString::fromStdString(all[0].model), minuteOf(all[0].at));
    return words("MidiGenesis ended before these requests of Compose with Claude had a recorded end. They may have been billed. They count against your "
                 "limits for songs without a song folder and are not sent again.") +
           QLatin1Char('\n') + lines(all);
}
QString startMissingOrDamaged(const QString& path) {
    return words("The cost record for songs without a song folder (%1) is missing or can't be read, so Compose with Claude sends nothing for such songs. At "
                 "this start it can't be shown whether an earlier request may have been billed. Put a good copy back, or open a song without a song folder "
                 "and choose Start a new count beside your limits.").arg(shown(path));
}
QString startNewer(const QString& path) {
    return words("The cost record for songs without a song folder (%1) was written by a newer version of MidiGenesis, so Compose with Claude sends nothing "
                 "for such songs here. Use that version, or make a song folder with File > New song...").arg(shown(path));
}
QString startNotNow(const QString& path) {
    return words("The cost record for songs without a song folder (%1) can't be opened or written at the moment, so Compose with Claude sends nothing for "
                 "such songs until that works. At this start it can't be shown whether an earlier request may have been billed.").arg(shown(path));
}

QString localMayBeLost(const std::vector<Asked>& all) {
    if (all.size() == 1)
        return words("MidiGenesis ended before you had decided about an answer of the model on this computer, so the answer may have been lost: %1, asked "
                     "%2 UTC. The song had no song folder, and without one such answers aren't stored. It cost nothing, and nothing is sent again.")
            .arg(QString::fromStdString(all[0].model), minuteOf(all[0].at));
    return words("MidiGenesis ended before you had decided about answers of the model on this computer, so they may have been lost. The song had no song "
                 "folder, and without one such answers aren't stored. They cost nothing, and nothing is sent again.") +
           QLatin1Char('\n') + lines(all);
}
QString localNotNoted(const QString& path) {
    return words("The request to the model on this computer couldn't be noted (%1). If MidiGenesis ends unexpectedly, the next start can't tell you that an "
                 "answer may have been lost.").arg(shown(path));
}

QString newCountQuestion(const QString& path, const std::vector<Asked>& open, bool complete) {
    QString text = words("The cost record for songs without a song folder (%1) is missing or can't be read. Start a new one? Earlier requests are then no "
                         "longer counted against your limits. A damaged file is kept beside the new one. Nothing is sent.").arg(shown(path));
    if (!open.empty())
        text += QStringLiteral("\n\n") + words("These requests of Compose with Claude have no recorded end. They may have been billed:") + QLatin1Char('\n') +
                lines(open);
    if (!complete) text += QStringLiteral("\n\n") + words("It can't be shown whether an earlier request may have been billed.");
    return text;
}
QString nothingChanged() { return words("Nothing was changed."); }
QString newCountStarted(mg::ws::UtcTime at) {
    return words("A new count of all your songs without a song folder and of this window started at %1 UTC.").arg(minuteOf(at));
}
QString newCountOfWindowOnly(const QString& path, mg::ws::UtcTime at) {
    return words("A new count of this window started at %1 UTC. The cost record for songs without a song folder (%2) was written by a newer version of "
                 "MidiGenesis and was left as it is, so Compose with Claude still sends nothing for such songs. Use that version, or make a song folder "
                 "with File > New song...").arg(minuteOf(at), shown(path));
}
QString newCountRefused(const QString& path) {
    return words("Nothing was changed: the cost record for songs without a song folder (%1) can't be opened or written at the moment. Try again.").arg(shown(path));
}
QString newCountNotRenamed(const QString& path) {
    return words("Nothing was changed: the damaged cost record (%1) could not be renamed. Another MidiGenesis studio or another program may be using it. "
                 "Close it and choose Start a new count again.").arg(shown(path));
}
QString newCountNotWritten(const QString& path, bool damagedKept) {
    return words("The new cost record (%1) could not be written, so Compose with Claude still sends nothing for songs without a song folder.").arg(shown(path)) +
           QLatin1Char(' ') + (damagedKept ? words("The damaged file was kept beside it.") + QLatin1Char(' ') : QString()) +
           words("Make sure that MidiGenesis can write to that folder, and choose Start a new count again.");
}

}  // namespace mg::gui::composewords
