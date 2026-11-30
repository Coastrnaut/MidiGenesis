#pragma once
// Settings adapter for provider profiles (MG-483). Service layer only: derives the nonsecret
// profile of the current provider settings (MG-172) and persists the profile registry per user
// in QSettings group providerProfiles/ (version 1, JSON text). Keys, tokens, e-mails and paths are never
// written: profiles refuse them by construction. Invalid or newer stored data loads as the default (offline only).
// Nothing here opens a connection. The durable workspace (MG-317+) will store the same JSON.
#include <QSettings>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/providersettings.h"

namespace mg::qt {

// Offline -> the offline profile; Claude -> official origin when no endpoint is set; local -> the local endpoint.
Result<mg::ai::ProviderProfile> profileFromSettings(const ProviderSettings& p);

mg::ai::ProviderProfileRegistry loadProviderProfiles(QSettings& s);
void saveProviderProfiles(QSettings& s, const mg::ai::ProviderProfileRegistry& reg);

}  // namespace mg::qt
