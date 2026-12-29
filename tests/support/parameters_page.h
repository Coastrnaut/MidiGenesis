#pragma once
// MG-4650, MG-5309: Settings > AI > Provider parameters of a test's studio window, opened as the person does it.
#include "ai_connection_wiring.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/provider_parameters.h"
#include "provider_parameters_panel.h"
#include "settings_window.h"
#include "studio_accounts.h"

namespace mgtest {

// No local model on this computer: the AI settings page looks for one when it opens; nothing is reached.
inline mg::qt::LocalDetectResult noLocalModel(const mg::qt::LocalDetectOptions& o, const std::atomic<bool>&) {
    mg::qt::LocalDetectResult r;
    r.trigger = o.trigger;
    r.state = mg::qt::DetectState::NoServer;
    return r;
}
// A connected Claude model (MG-588): without one the parameters page is greyed out and says "Connect a model first". Its own
// request limit is set high, so that the Provider studio's limit is the one that counts.
inline void connectedModel(StudioWindow& s) {
    mg::ai::ModelMetadata m = mg::ai::metadataFromLocalModel(kStudioModel, 200000);
    m.kind = mg::ai::ProviderKind::Claude;
    m.displayName = "Test Model";
    mg::qt::ProviderParameterStore store(s.ini());
    QVERIFY(store.deriveAndApply(m).ok());
    mg::ai::ParameterOverrides o;
    o.maxRequestsPerSession = 100;
    const auto applied = store.applyOverrides(mg::ai::ProviderKind::Claude, o);
    QVERIFY2(applied.ok(), applied.ok() ? "" : applied.error().message.c_str());
}
// Settings > AI > Provider parameters of the window, as the person opens it (the window's own settings window and page factory).
inline mg::gui::ProviderParametersPanel* parametersPage(StudioWindow& s) {
    auto* wiring = s.w->findChild<mg::gui::AiConnectionWiring*>("aiConnectionWiring");
    if (!wiring) return nullptr;
    wiring->setDetectRunner(noLocalModel);
    if (!wiring->openAiSettings()) return nullptr;
    return qobject_cast<mg::gui::ProviderParametersPanel*>(mg::gui::settingsWindowFor(s.w.get())->page(QStringLiteral("providerParameters")));
}

}  // namespace mgtest
