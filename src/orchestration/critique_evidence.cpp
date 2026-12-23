// MG-2705: sources, citations and error rates of the critique check. See
// include/midigenesis/orchestration/critique_evidence.h.
#include "midigenesis/orchestration/critique_evidence.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <set>
#include <sstream>
#include <utility>

namespace mg::orch {

namespace {

std::string lower(const std::string& s) {
    std::string out;
    for (char c : s) out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string upperName(const std::string& s) {
    std::string out;
    for (char c : s) out += c == ' ' ? '_' : static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return out;
}

bool isLetterOrDigit(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }
bool isIdChar(char c) { return isLetterOrDigit(c) || c == '_' || c == '-' || c == '.' || c == ':'; }

bool validId(const std::string& id) {
    return !id.empty() && id.size() <= kMaxResultIdBytes && std::all_of(id.begin(), id.end(), isIdChar);
}

std::string shortNumber(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.4g", v);
    return buf;
}

// The id as a whole word: "r1" is not found in "r10" or "call-r1". A full stop or colon after it may end the sentence.
bool namesId(const std::string& text, const std::string& id) {
    for (std::size_t at = text.find(id); at != std::string::npos; at = text.find(id, at + 1)) {
        const std::size_t end = at + id.size();
        const bool afterMarker = at >= 8 && text.compare(at - 8, 8, "[result:") == 0;
        const bool startOk = at == 0 || afterMarker || !isIdChar(text[at - 1]);
        const bool punctuation = end < text.size() && (text[end] == '.' || text[end] == ':');
        const bool wordGoesOn =
            end < text.size() && isIdChar(text[end]) && !(punctuation && (end + 1 >= text.size() || !isIdChar(text[end + 1])));
        if (startOk && !wordGoesOn) return true;
    }
    return false;
}

// The ids written as [result:ID], in text order, each once.
std::vector<std::string> markedIds(const std::string& text) {
    static const std::string kOpen = "[result:";
    std::vector<std::string> ids;
    for (std::size_t at = text.find(kOpen); at != std::string::npos; at = text.find(kOpen, at + 1)) {
        const std::size_t begin = at + kOpen.size();
        const std::size_t close = text.find(']', begin);
        if (close == std::string::npos) break;
        const std::string id = text.substr(begin, close - begin);
        if (!id.empty() && std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
    }
    return ids;
}

const CritiqueFact* factById(const CritiqueFactSet& set, const std::string& id) {
    for (const CritiqueFact& f : set.facts)
        if (f.id == id) return &f;
    for (const CritiqueFact& f : set.postFacts)
        if (f.id == id) return &f;
    return nullptr;
}

// beyondSection: the fact was measured over more bars than the section it starts in.
std::string sourceText(const CritiqueSource& s, bool beyondSection) {
    if (s.note == kOutsideTheScore) return "No fact: this is about audio production, which a score does not hold.";
    if (s.reason == "no_finding_at_place") return "The critic has no finding at this place, so the value could not be compared.";
    if (s.reason == "track_without_place") return "The statement names a track but no bars or section, so it is not clear which value it means.";
    if (s.factId.empty())
        return s.label == "not_checkable" ? "No fact is needed: the statement cannot be measured."
                                          : "No measured fact was found for this statement.";
    std::string t = "Fact " + s.factId + ": " + s.metric + " measured " + shortNumber(s.measured.value_or(0.0));
    if (s.section.empty() && !s.firstBar) return t + ", whole song.";
    if (s.firstBar && s.lastBar)
        t += *s.firstBar == *s.lastBar ? ", bar " + std::to_string(*s.firstBar)
                                       : ", bars " + std::to_string(*s.firstBar) + "-" + std::to_string(*s.lastBar);
    if (s.section.empty()) return t + ".";
    return t + (beyondSection ? " (from " : " (") + s.section + ").";
}

Json textList(const std::vector<std::string>& items) {
    Json a = Json::array();
    for (const std::string& x : items) a.push(Json(x));
    return a;
}

Json count(std::size_t n) { return Json(static_cast<std::int64_t>(n)); }

bool knownLabel(const std::string& label) {
    return label == "supported" || label == "contradicted" || label == "unsupported" || label == "not_checkable";
}

Json rateJson(const CritiqueErrorRate& r) {
    Json o = Json::object();
    o["count"] = count(r.count);
    o["total"] = count(r.total);
    const auto rate = r.rate();
    o["rate"] = rate ? Json(*rate) : Json();
    o["ids"] = textList(r.ids);
    return o;
}

}  // namespace

bool namesAudioProduction(const std::string& text) {
    static const std::set<std::string> kWords{"reverb", "delay",   "echo",      "compression", "compressor", "equaliser", "equalizer",
                                              "eq",     "limiter", "mastering", "loudness",    "mix"};
    const std::string low = lower(text);
    if (low.find("stereo width") != std::string::npos) return true;
    std::string word;
    for (std::size_t i = 0; i <= low.size(); ++i) {
        if (i < low.size() && isLetterOrDigit(low[i])) {
            word += low[i];
            continue;
        }
        if (kWords.count(word)) return true;
        word.clear();
    }
    return false;
}

std::vector<CritiqueSource> critiqueSources(const CritiqueCheck& check, const CritiqueFactSet& facts) {
    std::vector<CritiqueSource> out;
    for (std::size_t i = 0; i < check.statements.size() && i < check.matches.size(); ++i) {
        const CritiqueMatch& m = check.matches[i];
        CritiqueSource s;
        s.statement = check.statements[i].index;
        s.label = m.label;
        s.reason = m.reason;
        bool beyondSection = false;
        if (const CritiqueFact* f = m.factId.empty() ? nullptr : factById(facts, m.factId)) {
            s.factId = f->id;
            s.metric = f->metric;
            s.kind = f->kind;
            s.measured = f->value;
            s.section = f->section;
            if (f->firstBar > 0) {  // MG-4291: the bars of the fact itself
                s.firstBar = f->firstBar;
                s.lastBar = f->lastBar;
            }
            for (const CritiqueSection& section : facts.sections) {
                if (s.section.empty() || upperName(section.name) != upperName(s.section)) continue;
                if (f->firstBar > 0) {
                    if (f->firstBar < section.startBar || section.endBar < f->firstBar) continue;  // another section of that name
                    beyondSection = section.endBar < f->lastBar;
                } else {
                    s.firstBar = section.startBar;
                    s.lastBar = section.endBar;
                }
                break;
            }
        } else if (check.statements[i].metric.empty() && namesAudioProduction(check.statements[i].text)) {
            s.note = kOutsideTheScore;
        }
        s.text = sourceText(s, beyondSection);
        out.push_back(std::move(s));
    }
    return out;
}

Json critiqueSourcesJson(const std::vector<CritiqueSource>& sources) {
    Json entries = Json::array();
    for (const CritiqueSource& s : sources) {
        Json o = Json::object();
        o["statement"] = count(s.statement);
        o["label"] = Json(s.label);
        if (!s.reason.empty()) o["reason"] = Json(s.reason);
        if (!s.factId.empty()) {
            o["fact_id"] = Json(s.factId);
            o["metric"] = Json(s.metric);
            o["kind"] = Json(s.kind);
        }
        if (s.measured) o["measured"] = Json(*s.measured);
        if (!s.section.empty()) o["section"] = Json(s.section);
        if (s.firstBar) o["first_bar"] = Json(*s.firstBar);
        if (s.lastBar) o["last_bar"] = Json(*s.lastBar);
        if (!s.note.empty()) o["note"] = Json(s.note);
        o["text"] = Json(s.text);
        entries.push(o);
    }
    Json out = Json::object();
    out["schema"] = Json(kCritiqueSourcesSchema);
    out["entries"] = entries;
    return out;
}

Result<std::vector<std::string>> resultIdsFromJson(const Json& list) {
    using R = Result<std::vector<std::string>>;
    const auto refuse = [](const std::string& why) { return R::fail("critique.result_ids", why); };
    if (!list.isArray()) return refuse("the recorded results must be a list of ids, or of objects with an 'id'");
    if (list.size() > kMaxResultIds) return refuse("more than 4096 recorded results");
    std::vector<std::string> ids;
    std::set<std::string> seen;
    for (const Json& x : list.asArray()) {
        const Json id = x.isObject() ? x["id"] : x;
        const std::string where = "recorded result " + std::to_string(ids.size() + 1);
        if (!id.isString() || !validId(id.asString()))
            return refuse(where + ": an id is 1 to 128 characters of letters, digits, '_', '-', '.' and ':'");
        if (!seen.insert(id.asString()).second) return refuse(where + ": the id '" + id.asString() + "' is there twice");
        ids.push_back(id.asString());
    }
    return ids;
}

CritiqueCitations critiqueCitations(const CritiqueCheck& check, const std::vector<std::string>& recordedIds) {
    CritiqueCitations out;
    out.recorded = recordedIds.size();
    for (const CritiqueStatement& st : check.statements) {
        StatementCitations c;
        c.statement = st.index;
        for (const std::string& id : recordedIds)
            if (namesId(st.text, id)) c.cited.push_back(id);
        for (const std::string& id : markedIds(st.text))
            if (std::find(recordedIds.begin(), recordedIds.end(), id) == recordedIds.end()) c.unknown.push_back(id);
        if (!c.cited.empty()) ++out.cited;
        if (!c.unknown.empty()) ++out.unknown;
        if (c.cited.empty() && c.unknown.empty()) ++out.uncited;
        out.statements.push_back(std::move(c));
    }
    return out;
}

Json critiqueCitationsJson(const CritiqueCitations& citations) {
    Json rows = Json::array();
    for (const StatementCitations& c : citations.statements) {
        Json o = Json::object();
        o["statement"] = count(c.statement);
        o["cited_ids"] = textList(c.cited);
        o["unknown_ids"] = textList(c.unknown);
        rows.push(o);
    }
    Json out = Json::object();
    out["schema"] = Json(kCritiqueCitationsSchema);
    out["recorded"] = count(citations.recorded);
    out["cited"] = count(citations.cited);
    out["uncited"] = count(citations.uncited);
    out["unknown"] = count(citations.unknown);
    out["statements"] = rows;
    return out;
}

std::optional<double> CritiqueErrorRate::rate() const {
    if (total == 0) return std::nullopt;
    return static_cast<double>(count) / static_cast<double>(total);
}

Result<std::vector<LabelledStatement>> labelledStatementsFromJsonl(const std::string& text) {
    using R = Result<std::vector<LabelledStatement>>;
    std::vector<LabelledStatement> out;
    std::set<std::string> ids;
    std::istringstream in(text);
    std::string line;
    for (std::size_t number = 1; std::getline(in, line); ++number) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto refuse = [&](const std::string& why) {
            return R::fail("critique.labelled", "line " + std::to_string(number) + ": " + why);
        };
        const auto j = Json::parse(line);
        if (!j.ok() || !j.value().isObject()) return refuse("not a JSON object");
        LabelledStatement s;
        const std::vector<std::pair<const char*, std::string*>> members{{"id", &s.id}, {"song", &s.song}, {"text", &s.text}, {"label", &s.label}};
        for (const auto& [name, target] : members) {
            const Json& value = j.value()[name];
            if (!value.isString() || value.asString().empty()) return refuse(std::string("needs a text '") + name + "'");
            *target = value.asString();
        }
        if (!knownLabel(s.label)) return refuse("unknown label '" + s.label + "'");
        if (!ids.insert(s.id).second) return refuse("the id '" + s.id + "' is there twice");
        out.push_back(std::move(s));
    }
    if (out.empty()) return R::fail("critique.labelled", "the file holds no labelled statement");
    return out;
}

std::string overallLabel(const CritiqueCheck& check) {
    if (check.counts.contradicted > 0) return "contradicted";
    if (check.counts.unsupported > 0) return "unsupported";
    if (check.counts.supported > 0) return "supported";
    return "not_checkable";
}

Result<CritiqueErrorRates> critiqueErrorRates(const std::vector<LabelledStatement>& set, const std::map<std::string, CritiqueFactSet>& songs) {
    CritiqueErrorRates out;
    const auto add = [](CritiqueErrorRate& rate, bool wrong, const std::string& id) {
        ++rate.total;
        if (!wrong) return;
        ++rate.count;
        rate.ids.push_back(id);
    };
    for (const LabelledStatement& s : set) {
        const auto song = songs.find(s.song);
        if (song == songs.end())
            return Result<CritiqueErrorRates>::fail("critique.labelled", "statement '" + s.id + "': no facts for the song '" + s.song + "'");
        const std::string given = overallLabel(checkCritique(s.text, song->second));
        ++out.statements;
        ++out.labels[s.label][given];
        const bool rejected = given == "contradicted" || given == "unsupported";
        if (s.label == "contradicted" || s.label == "unsupported") add(out.falseAccept, given == "supported", s.id);
        if (s.label == "supported") add(out.falseReject, rejected, s.id);
        if (s.label != "not_checkable") add(out.abstain, given == "not_checkable", s.id);
    }
    return out;
}

Json critiqueErrorRatesJson(const CritiqueErrorRates& rates) {
    Json labels = Json::object();
    for (const auto& [right, given] : rates.labels) {
        Json row = Json::object();
        for (const auto& [label, n] : given) row[label] = count(n);
        labels[right] = row;
    }
    Json o = Json::object();
    o["schema"] = Json(kCritiqueRatesSchema);
    o["checker_version"] = Json(kCritiqueCheckerVersion);  // MG-4291: the rates of these rules
    o["statements"] = count(rates.statements);
    o["false_accept"] = rateJson(rates.falseAccept);
    o["false_reject"] = rateJson(rates.falseReject);
    o["abstain"] = rateJson(rates.abstain);
    o["labels"] = labels;
    o["basis"] = Json("errors of the checker on this labelled set; not musical quality");
    return o;
}

}  // namespace mg::orch
