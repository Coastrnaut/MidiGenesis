#pragma once
// Per-user storage of the online-offer choice (MG-585). The rule lives in the Qt-free core
// (midigenesis/ai/online_offer.h); this file only reads and writes its text under kOfferChoiceSettingKey. The choice is
// written only on an explicit person's choice (accept AI, choose offline) and never holds a provider name, key or
// prompt text. Reading "ai" never allows contact by itself: OnlineOfferPolicy starts every session refused.
#include "midigenesis/ai/online_offer.h"

class QSettings;

namespace mg::gui {

mg::ai::OfferChoice loadOfferChoice(const QSettings& s);  // missing or damaged -> Undecided
void saveOfferChoice(QSettings& s, mg::ai::OfferChoice c);

}  // namespace mg::gui
