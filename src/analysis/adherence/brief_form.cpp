// MG-1968: the brief form check. Contract:
// specs/1968-mg-1968-mgl-plan-and-diagnostics-system-guard-part-2-of--part-2/contracts/brief-form.md.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

#include "adherence_util.h"
#include "midigenesis/analysis/brief_adherence.h"

namespace mg::analysis {

namespace {

Error formError(const std::string& code, const std::string& message) { return Error{"brief_form." + code, message}; }

std::string num(double v, int digits) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", digits, v);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    return s;
}

std::string modeName(const std::string& scale) {
    const std::string m = adherence_detail::lower(scale);
    if (m == "aeolian") return "minor";
    if (m == "ionian") return "major";
    return m;
}

std::string keyText(const KeySignature& k) {
    static const char* names[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return std::string(names[((k.tonic % 12) + 12) % 12]) + " " + modeName(k.scale);
}

std::string meterText(int n, int d) { return std::to_string(n) + "/" + std::to_string(d); }

Result<int> countFrom(const Json& j, const std::string& field) {
    if (!j.isNumber() || !std::isfinite(j.asDouble()) || j.asDouble() != std::floor(j.asDouble()))
        return formError("type", field + " must be a whole number");
    if (j.asDouble() < 0 || j.asDouble() > 100000) return formError("value", field + " must be 0..100000");
    return static_cast<int>(j.asDouble());
}

}  // namespace

Result<BriefForm> briefFormFromJson(const Json& j) {
    if (!j.isObject()) return formError("type", "a brief form must be a JSON object");
    static const std::set<std::string> known{"schema", "key", "tempo", "meter", "sections", "length_seconds", "length_tolerance_seconds"};
    for (const auto& [k, v] : j.asObject())
        if (!known.count(k)) return formError("field", "unknown brief form field '" + k + "'");
    BriefForm f;
    if (j.contains("schema") && (!j["schema"].isString() || j["schema"].asString() != kBriefFormSchema))
        return formError("schema", std::string("the schema must be ") + kBriefFormSchema);
    if (j.contains("key")) {
        if (!j["key"].isString()) return formError("type", "key must be a string such as \"D minor\"");
        auto k = adherence_detail::keyFromText(j["key"].asString(), "key");
        if (!k.ok()) return formError("value", k.error().message);
        f.key = k.value();
    }
    if (j.contains("tempo")) {
        if (!j["tempo"].isNumber() || !std::isfinite(j["tempo"].asDouble())) return formError("type", "tempo must be a number");
        if (j["tempo"].asDouble() < 1.0 || j["tempo"].asDouble() > 1000.0) return formError("value", "tempo must be 1..1000 BPM");
        f.tempo = j["tempo"].asDouble();
    }
    if (j.contains("meter")) {
        if (!j["meter"].isString()) return formError("type", "meter must be a string such as \"3/4\"");
        auto m = adherence_detail::meterFromText(j["meter"].asString(), "meter");
        if (!m.ok()) return formError("value", m.error().message);
        f.meter = m.value();
    }
    if (j.contains("sections")) {
        const Json& s = j["sections"];
        if (!s.isObject()) return formError("type", "sections must be an object {min, max}");
        for (const auto& [k, v] : s.asObject())
            if (k != "min" && k != "max") return formError("field", "unknown sections field '" + k + "'");
        if (s.contains("min")) {
            auto n = countFrom(s["min"], "sections.min");
            if (!n.ok()) return n.error();
            f.sectionsMin = n.value();
        }
        if (s.contains("max")) {
            auto n = countFrom(s["max"], "sections.max");
            if (!n.ok()) return n.error();
            f.sectionsMax = n.value();
        }
        if (!f.sectionsMin && !f.sectionsMax) return formError("value", "sections needs min, max or both");
        if (f.sectionsMin && f.sectionsMax && *f.sectionsMin > *f.sectionsMax) return formError("value", "sections.min is greater than sections.max");
    }
    for (const char* name : {"length_seconds", "length_tolerance_seconds"}) {
        if (!j.contains(name)) continue;
        const Json& v = j[std::string_view(name)];
        if (!v.isNumber() || !std::isfinite(v.asDouble())) return formError("type", std::string(name) + " must be a number");
        const bool length = std::string(name) == "length_seconds";
        if (length ? v.asDouble() <= 0.0 : v.asDouble() < 0.0)
            return formError("value", std::string(name) + (length ? " must be above 0" : " must be 0 or more"));
        (length ? f.lengthSeconds : f.lengthToleranceSeconds) = v.asDouble();
    }
    if (f.lengthToleranceSeconds && !f.lengthSeconds) return formError("value", "length_tolerance_seconds needs length_seconds");
    if (!f.key && !f.tempo && !f.meter && !f.sectionsMin && !f.sectionsMax && !f.lengthSeconds)
        return formError("empty", "the brief form states none of key, tempo, meter, sections, length_seconds");
    return f;
}

BriefFormVerdict checkBriefForm(const BriefForm& form, const Composition& song) {
    BriefFormVerdict v;
    const auto add = [&](const std::string& field, bool stated, bool pass, std::string requested, std::string delivered) {
        BriefFormField f;
        f.field = field;
        f.status = !stated ? "not_stated" : pass ? "pass" : "fail";
        f.requested = stated ? std::move(requested) : std::string();
        f.delivered = std::move(delivered);
        v.fields.push_back(std::move(f));
    };
    // key
    {
        const std::string delivered = song.keyDeclared ? keyText(song.key) : std::string("not declared");
        const bool pass = form.key && song.keyDeclared && form.key->tonic == song.key.tonic && modeName(form.key->scale) == modeName(song.key.scale);
        add("key", form.key.has_value(), pass, form.key ? keyText(*form.key) : std::string(), delivered);
    }
    // tempo
    {
        const auto& tempos = song.timeMap.tempos();
        std::optional<std::uint32_t> opening;
        for (const auto& t : tempos)
            if (t.tick == 0) opening = t.microsPerQuarter;
        if (!opening && tempos.empty()) opening = TempoChange{}.microsPerQuarter;
        if (!song.tempoDeclared) opening.reset();
        v.tempoChanges = 0;
        for (const auto& t : tempos)
            if (t.tick > 0) ++v.tempoChanges;
        const std::string delivered = opening ? num(60'000'000.0 / static_cast<double>(*opening), 3) : std::string("not declared");
        const bool pass = form.tempo && opening && TempoChange::microsFromBpm(*form.tempo) == *opening;
        add("tempo", form.tempo.has_value(), pass, form.tempo ? num(*form.tempo, 3) : std::string(), delivered);
    }
    // meter: every metre of the song
    {
        std::vector<std::pair<int, int>> metres;
        for (const auto& m : song.timeMap.meters())
            if (std::find(metres.begin(), metres.end(), std::pair<int, int>{m.numerator, m.denominator}) == metres.end())
                metres.emplace_back(m.numerator, m.denominator);
        if (metres.empty()) metres.emplace_back(4, 4);
        std::string delivered;
        for (const auto& m : metres) delivered += (delivered.empty() ? "" : ", ") + meterText(m.first, m.second);
        const bool pass = form.meter && metres.size() == 1 && metres[0] == *form.meter;
        add("meter", form.meter.has_value(), pass, form.meter ? meterText(form.meter->first, form.meter->second) : std::string(), delivered);
    }
    // sections
    {
        const bool stated = form.sectionsMin || form.sectionsMax;
        const int n = static_cast<int>(song.sections.size());
        const bool pass = stated && (!form.sectionsMin || n >= *form.sectionsMin) && (!form.sectionsMax || n <= *form.sectionsMax);
        std::string requested;
        if (stated) {
            if (form.sectionsMin && form.sectionsMax && *form.sectionsMin == *form.sectionsMax) requested = std::to_string(*form.sectionsMin);
            else requested = (form.sectionsMin ? std::to_string(*form.sectionsMin) : std::string()) + ".." +
                             (form.sectionsMax ? std::to_string(*form.sectionsMax) : std::string());
        }
        add("sections", stated, pass, requested, std::to_string(n));
    }
    // length
    {
        const double seconds = song.timeMap.tickToSeconds(song.endTick());
        const double tol = form.lengthToleranceSeconds.value_or(form.lengthSeconds.value_or(0.0) * 0.1);
        const bool pass = form.lengthSeconds && std::abs(seconds - *form.lengthSeconds) <= tol + 1e-9;
        add("length", form.lengthSeconds.has_value(), pass,
            form.lengthSeconds ? num(*form.lengthSeconds, 1) + " s +- " + num(tol, 1) : std::string(), num(seconds, 1) + " s");
    }
    v.status = "pass";
    for (const auto& f : v.fields)
        if (f.status == "fail") v.status = "fail";
    return v;
}

Json BriefFormVerdict::toJson() const {
    Json j = Json::object();
    j["schema"] = Json(kBriefFormVerdictSchema);
    j["status"] = Json(status);
    j["tempo_changes"] = Json(static_cast<std::int64_t>(tempoChanges));
    Json a = Json::array();
    for (const auto& f : fields) {
        Json o = Json::object();
        o["field"] = Json(f.field);
        o["status"] = Json(f.status);
        o["requested"] = Json(f.requested);
        o["delivered"] = Json(f.delivered);
        a.push(o);
    }
    j["fields"] = a;
    return j;
}

}  // namespace mg::analysis
