// MG-585 per-user online-offer choice. See online_offer_store.h.
#include "online_offer_store.h"

#include <QSettings>
#include <QString>

namespace mg::gui {

namespace {
QString key() {
    return QString::fromUtf8(mg::ai::kOfferChoiceSettingKey.data(), int(mg::ai::kOfferChoiceSettingKey.size()));
}
}  // namespace

mg::ai::OfferChoice loadOfferChoice(const QSettings& s) {
    const QVariant v = s.value(key());
    if (!v.isValid()) return mg::ai::OfferChoice::Undecided;
    return mg::ai::parseOfferChoice(v.toString().toStdString());
}

void saveOfferChoice(QSettings& s, mg::ai::OfferChoice c) {
    const auto t = mg::ai::offerChoiceText(c);
    s.setValue(key(), QString::fromUtf8(t.data(), int(t.size())));
}

}  // namespace mg::gui
