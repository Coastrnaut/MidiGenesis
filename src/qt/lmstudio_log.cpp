// LM Studio server settings location and the local server prompt log notice (read-only probe; see lmstudio_log.h).
#include "midigenesis/qt/lmstudio_log.h"

#include <QtGlobal>

namespace mg::qt {

std::vector<std::filesystem::path> lmStudioServerConfigPaths() {
    if (qEnvironmentVariableIsSet(kLmStudioServerConfigEnv)) {
        const QString p = qEnvironmentVariable(kLmStudioServerConfigEnv).trimmed();
        if (p.isEmpty()) return {};
        return {std::filesystem::path(p.toStdWString())};
    }
    if (qEnvironmentVariableIsSet("MIDIGENESIS_TEST_SYSTEM_PREFS")) return {};
    const QString profile = qEnvironmentVariable("USERPROFILE").trimmed();
    if (profile.isEmpty()) return {};
    return mg::ai::lmStudioServerConfigCandidates(std::filesystem::path(profile.toStdWString()));
}

mg::ai::PromptLogProbe probeLmStudioPromptLogSetting() { return mg::ai::probeLmStudioPromptLog(lmStudioServerConfigPaths()); }

QString lanServerLogNoteText() {
    return QStringLiteral("The server on that computer may keep its own prompt log; MidiGenesis cannot check its settings.");
}

QString localServerLogNoticeText() {
    return QString::fromStdString(mg::ai::localServerLogNoticeWith(probeLmStudioPromptLogSetting().setting));
}

}  // namespace mg::qt
