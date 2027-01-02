// MG-1637: reference licence declarations kept in the song's metadata (see the header).
#include "midigenesis/core/reference_licence.h"

namespace mg {
namespace {

Error fieldError(const std::string& field, const std::string& why) {
    return Error{"ws.licence.field", "the declaration's " + field + " " + why + "; nothing was stored"};
}

bool hasControl(const std::string& s) {
    for (unsigned char ch : s)
        if (ch < 0x20 || ch == 0x7f) return true;
    return false;
}

Status textField(const std::string& name, const std::string& value, std::size_t maxBytes) {
    if (value.empty() || value.size() > maxBytes)
        return fieldError(name, "must be 1 to " + std::to_string(maxBytes) + " bytes");
    if (hasControl(value)) return fieldError(name, "must not contain control characters");
    return okStatus();
}

bool realDate(const std::string& d) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (std::size_t i : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u})
        if (d[i] < '0' || d[i] > '9') return false;
    const int y = std::stoi(d.substr(0, 4)), m = std::stoi(d.substr(5, 2)), day = std::stoi(d.substr(8, 2));
    if (y < 1 || m < 1 || m > 12 || day < 1) return false;
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return day <= days[m - 1] + (m == 2 && leap ? 1 : 0);
}

}  // namespace

Status validateLicenceDeclaration(const LicenceDeclaration& d) {
    if (auto s = textField("reference", d.reference, 200); !s.ok()) return s;
    if (auto s = textField("licence", d.licence, 300); !s.ok()) return s;
    if (auto s = textField("declared_by", d.declaredBy, 100); !s.ok()) return s;
    if (d.url.size() > 2000 || hasControl(d.url) || d.url.find(' ') != std::string::npos)
        return fieldError("url", "must be at most 2000 bytes with no spaces or control characters");
    const std::size_t scheme = d.url.rfind("https://", 0) == 0 ? 8 : d.url.rfind("http://", 0) == 0 ? 7 : 0;
    if (scheme == 0 || d.url.size() == scheme || d.url[scheme] == '/')
        return fieldError("url", "must be a web address starting with http:// or https:// and a host");
    if (!realDate(d.date)) return fieldError("date", "must be a real calendar date written YYYY-MM-DD");
    return okStatus();
}

Json licenceDeclarationJson(const LicenceDeclaration& d) {
    Json o = Json::object();
    o["reference"] = d.reference;
    o["licence"] = d.licence;
    o["declared_by"] = d.declaredBy;
    o["url"] = d.url;
    o["date"] = d.date;
    return o;
}

Json licenceDeclarationsJson(const std::vector<LicenceDeclaration>& list) {
    Json a = Json::array();
    for (const auto& d : list) a.push(licenceDeclarationJson(d));
    return a;
}

Result<std::vector<LicenceDeclaration>> licenceDeclarationsOf(const Composition& c) {
    using R = Result<std::vector<LicenceDeclaration>>;
    std::vector<LicenceDeclaration> out;
    const auto it = c.metadata.find(kLicenceMetadataKey);
    if (it == c.metadata.end()) return out;
    const auto unreadable = R::fail("ws.licence.unreadable", "the song's reference licence declarations could not be read; the song itself is unchanged");
    auto parsed = Json::parse(it->second);
    if (!parsed.ok() || !parsed.value().isArray() || parsed.value().size() > kMaxLicenceDeclarations) return unreadable;
    for (const auto& item : parsed.value().asArray()) {
        if (!item.isObject() || item.size() != 5) return unreadable;
        for (const char* k : {"reference", "licence", "declared_by", "url", "date"})
            if (!item.contains(k) || !item[k].isString()) return unreadable;
        LicenceDeclaration d{item["reference"].asString(), item["licence"].asString(), item["declared_by"].asString(),
                             item["url"].asString(), item["date"].asString()};
        if (!validateLicenceDeclaration(d).ok()) return unreadable;
        out.push_back(std::move(d));
    }
    return out;
}

Result<Composition> withLicenceDeclaration(Composition c, const LicenceDeclaration& d) {
    if (auto s = validateLicenceDeclaration(d); !s.ok()) return s.error();
    auto list = licenceDeclarationsOf(c);
    if (!list.ok()) return list.error();
    if (list.value().size() >= kMaxLicenceDeclarations)
        return Error{"ws.licence.full", "the song already keeps " + std::to_string(kMaxLicenceDeclarations) +
                                            " reference licence declarations; nothing was stored"};
    list.value().push_back(d);
    c.metadata[kLicenceMetadataKey] = licenceDeclarationsJson(list.value()).dump();
    return c;
}

void keepSongRights(Composition& to, const Composition& from) {
    for (const char* key : {kLicenceMetadataKey, "licence", "ai_provenance"})
        if (const auto it = from.metadata.find(key); it != from.metadata.end()) to.metadata[key] = it->second;
}

}  // namespace mg
