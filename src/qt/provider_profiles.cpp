// Settings adapter for provider profiles (MG-483) and role routing (MG-484). No network.
#include "midigenesis/qt/provider_profiles.h"

#include <QString>

#include "midigenesis/qt/claude.h"

namespace mg::qt {

namespace {
constexpr int kStoreVersion = 1;

Result<Json> readJson(QSettings& s, const char* group) {
    s.beginGroup(group);
    const int version = s.value("version", -1).toInt();
    const QString text = s.value("json").toString();
    s.endGroup();
    if (version != kStoreVersion || text.isEmpty()) return Error{"store.absent", "nothing stored or unsupported version"};
    return Json::parse(text.toStdString());
}
void writeJson(QSettings& s, const char* group, const Json& j) {
    s.beginGroup(group);
    s.setValue("version", kStoreVersion);
    s.setValue("json", QString::fromStdString(j.dump()));
    s.endGroup();
    s.sync();
}
}  // namespace

Result<mg::ai::ProviderProfile> profileFromSettings(const ProviderSettings& p) {
    const auto caps = capabilitiesFor(p);
    mg::ai::ProfileCapabilities c;
    c.remote = caps.remote;
    c.toolUse = caps.toolUse;
    c.structuredOutput = caps.structuredOutput;
    c.streaming = caps.streaming || (p.provider == ProviderChoice::Claude && p.streaming);
    c.maxOutputTokens = p.limits.maxOutputTokens;
    switch (p.provider) {
        case ProviderChoice::Offline: return mg::ai::offlineProviderProfile();
        case ProviderChoice::Claude: {
            const QString endpoint = p.claudeEndpoint.trimmed().isEmpty() ? QString(kAnthropicApiBase) : p.claudeEndpoint.trimmed();
            return mg::ai::makeProviderProfile(mg::ai::ProviderKind::Claude, endpoint.toStdString(), p.claudeModel.trimmed().toStdString(), c);
        }
        case ProviderChoice::LocalCompatible: {
            c.contextTokens = p.local.contextTokens;
            c.toolUse = p.local.supportsTools;
            c.structuredOutput = p.local.supportsStructuredOutput;
            return mg::ai::makeProviderProfile(mg::ai::ProviderKind::LocalCompatible, p.localEndpoint.trimmed().toStdString(),
                                               p.localModel.trimmed().toStdString(), c);
        }
    }
    return Error{"profile.kind", "unknown provider choice"};
}

mg::ai::ProviderProfileRegistry loadProviderProfiles(QSettings& s) {
    auto j = readJson(s, "providerProfiles");
    if (!j) return {};
    auto reg = mg::ai::ProviderProfileRegistry::fromJson(j.value());
    return reg ? reg.value() : mg::ai::ProviderProfileRegistry{};
}
void saveProviderProfiles(QSettings& s, const mg::ai::ProviderProfileRegistry& reg) { writeJson(s, "providerProfiles", reg.toJson()); }

mg::orch::RoutingTable loadRoutingTable(QSettings& s) {
    auto j = readJson(s, "routing");
    if (!j) return {};
    auto t = mg::orch::RoutingTable::fromJson(j.value());
    return t ? t.value() : mg::orch::RoutingTable{};
}
void saveRoutingTable(QSettings& s, const mg::orch::RoutingTable& t) { writeJson(s, "routing", t.toJson()); }

}  // namespace mg::qt
