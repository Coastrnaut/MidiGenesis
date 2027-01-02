// MG-2151: the stored references and their rules (references.h).
#include "references.h"

#include "clock.h"
#include "text.h"

#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <map>
#include <optional>
#include <set>

namespace mgledger {

namespace {

constexpr std::array<const char*, 5> kOriginFields = {"obtained_from", "obtained_how", "obtained_on", "recorded_by", "licence_source"};
constexpr const char* kKinds = "dataset, paper, soundfont, library or other";

bool isBlank(const std::string& s) { return s.find_first_not_of(" \t\r\n") == std::string::npos; }
bool isDigit(char c) { return c >= '0' && c <= '9'; }

bool isKind(const std::string& s) {
    static const std::set<std::string> kinds = {"dataset", "paper", "soundfont", "library", "other"};
    return kinds.count(s) > 0;
}

// YYYY-MM-DD, a day that exists.
bool isDay(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (i != 4 && i != 7 && !isDigit(s[i])) return false;
    const std::chrono::year_month_day day{std::chrono::year{std::stoi(s.substr(0, 4))}, std::chrono::month{static_cast<unsigned>(std::stoi(s.substr(5, 2)))},
                                          std::chrono::day{static_cast<unsigned>(std::stoi(s.substr(8, 2)))}};
    return day.ok();
}

// A place the ledger never names, with "\" read as "/" and in any letter case.
bool namesForbiddenPlace(const std::string& s) {
    std::string t;
    for (char c : s) t += c == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const char* place : {"holdout", "midigenesis-out", "chart2/lock"})
        if (t.find(place) != std::string::npos) return true;
    return false;
}

// name@host.tld anywhere in the text; "%40" is read as "@", and a full stop after the address does not hide it.
bool holdsEmail(std::string s) {
    for (std::size_t at = s.find("%40"); at != std::string::npos; at = s.find("%40", at)) s.replace(at, 3, "@");
    for (std::size_t at = s.find('@'); at != std::string::npos; at = s.find('@', at + 1)) {
        if (at == 0 || s[at - 1] == '/' || std::isspace(static_cast<unsigned char>(s[at - 1]))) continue;
        std::size_t end = at + 1;
        while (end < s.size() && (static_cast<unsigned char>(s[end]) >= 0x80 || std::isalnum(static_cast<unsigned char>(s[end])) || s[end] == '.' || s[end] == '-')) ++end;
        std::string host = s.substr(at + 1, end - at - 1);
        while (!host.empty() && (host.back() == '.' || host.back() == '-')) host.pop_back();
        const std::size_t dot = host.rfind('.');
        if (dot == std::string::npos || dot == 0) continue;
        const std::string last = host.substr(dot + 1);
        if (last.size() >= 2 && !isDigit(last[0])) return true;
    }
    return false;
}

// Seven or more digits with only spaces and + - ( ) . / between them.
bool holdsPhoneNumber(const std::string& s) {
    int digits = 0;
    for (char c : s) {
        if (isDigit(c)) {
            if (++digits >= 7) return true;
        } else if (std::string(" +-()./").find(c) == std::string::npos) {
            digits = 0;
        }
    }
    return false;
}

struct Problem {
    const char* code;  // the part after "ledger.reference."
    std::string why;   // names the field, never the value
};

// The rules of one text field; `missing` is the code of an empty one.
std::optional<Problem> fieldProblem(const std::string& field, const std::string& value, const char* missing) {
    if (isBlank(value)) return Problem{missing, field + " is missing or empty"};
    if (namesForbiddenPlace(value)) return Problem{"forbidden_path", field + " names a place that the ledger never records"};
    if (holdsEmail(value)) return Problem{"contact", field + " holds an e-mail address; name a role or a project instead"};
    if (field == "recorded_by" && holdsPhoneNumber(value)) return Problem{"contact", "recorded_by holds a phone number; name a role or a project instead"};
    if (field == "obtained_on" && !isDay(value)) return Problem{"origin_missing", "obtained_on is not a day in the form YYYY-MM-DD"};
    if (field == "kind" && !isKind(value)) return Problem{"kind", std::string("kind must be ") + kKinds};
    return std::nullopt;
}

std::string textOf(const Value& object, const char* key) {
    const Value* v = object.find(key);
    return v && v->isString() ? v->text : std::string();
}

// The origin an import may leave: exactly {"state": "unrecorded"}.
bool isUnrecorded(const Value* origin) {
    return origin && origin->isObject() && origin->obj.size() == 1 && textOf(*origin, "state") == "unrecorded";
}

int refuse(const Problem& p) {
    std::fflush(stdout);
    std::fprintf(stderr, "ledger.reference.%s: %s; nothing was saved\n", p.code, p.why.c_str());
    return 2;
}

int usage(const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr,
                 "mg_ledger reference: %s\n"
                 "usage: mg_ledger [--root DIR] reference add ID --kind K --title T --licence L --from F --how H --on YYYY-MM-DD --by ROLE --licence-source S\n"
                 "       mg_ledger [--root DIR] reference relabel ID --licence L --from F --how H --on YYYY-MM-DD --by ROLE --licence-source S\n"
                 "       mg_ledger [--root DIR] reference list [--json]\n",
                 why.c_str());
    return 2;
}

// An argument as UTF-8: Windows hands non-ASCII arguments over in its code page.
std::string argText(const std::string& s) {
    if (decodeUtf8Strict(s)) return s;
    const auto wide = decodeCp1252(s);
    return wide ? u32ToWtf8(*wide) : u32ToWtf8(decodeUtf8Replace(s));
}

// add and relabel: the id and the options, by the name of the field each one fills.
int saveReference(const Paths& paths, const std::vector<std::string>& rest, bool isNew) {
    std::map<std::string, std::string> fieldOf = {{"--licence", "licence"}, {"--from", "obtained_from"}, {"--how", "obtained_how"}, {"--on", "obtained_on"},
                                                  {"--by", "recorded_by"}, {"--licence-source", "licence_source"}};
    if (isNew) {
        fieldOf["--kind"] = "kind";
        fieldOf["--title"] = "title";
    }
    std::map<std::string, std::string> given;
    for (std::size_t i = 1; i < rest.size(); ++i) {
        std::string name = rest[i], value;
        const bool isOption = name.rfind("--", 0) == 0;
        const std::size_t eq = isOption ? name.find('=') : std::string::npos;
        if (eq != std::string::npos) {
            value = name.substr(eq + 1);
            name.resize(eq);
        }
        if (!isOption) {
            if (given.count("id")) return usage("give exactly one ID");
            given["id"] = argText(name);
            continue;
        }
        const auto field = fieldOf.find(name);
        if (field == fieldOf.end()) return usage("unknown option " + name);
        if (given.count(field->second)) return usage(name + " was given more than once");
        if (eq == std::string::npos) {
            if (i + 1 >= rest.size() || rest[i + 1].rfind("--", 0) == 0) return usage(name + " needs a value");
            value = rest[++i];
        }
        given[field->second] = argText(value);
    }

    // Every rule before the ledger is read, so a refusal cannot touch it.
    std::vector<const char*> plain = {"id"};
    if (isNew) plain.insert(plain.end(), {"kind", "title"});
    plain.push_back("licence");
    for (const char* f : plain)
        if (auto p = fieldProblem(f, given[f], "missing")) return refuse(*p);
    Value origin;
    origin.kind = Value::Kind::Object;
    for (const char* f : kOriginFields) {
        if (auto p = fieldProblem(f, given[f], "origin_missing")) return refuse(*p);
        origin.set(f, Value::str(given[f]));
    }
    Value label;
    label.kind = Value::Kind::Object;
    label.set("licence", Value::str(given["licence"]));
    label.set("origin", std::move(origin));

    LoadedLedger ledger = loadLedger(paths.ledger);
    Value* list = ledger.doc.find(kReferencesKey);
    if (list && !list->isArray()) return refuse({"invalid", "the stored references are not a list; run validate"});
    Value* entry = nullptr;
    if (list)
        for (auto& e : list->arr)
            if (e.isObject() && textOf(e, "id") == given["id"]) entry = &e;
    if (isNew) {
        if (entry) return refuse({"duplicate", given["id"] + " exists; reference relabel gives it a new label"});
        Value labels;
        labels.kind = Value::Kind::Array;
        labels.arr.push_back(std::move(label));
        Value added;
        added.kind = Value::Kind::Object;
        for (const char* f : {"id", "kind", "title"}) added.set(f, Value::str(given[f]));
        added.set("labels", std::move(labels));
        if (!list) {
            Value empty;
            empty.kind = Value::Kind::Array;
            ledger.doc.set(kReferencesKey, std::move(empty));
            list = ledger.doc.find(kReferencesKey);
        }
        list->arr.push_back(std::move(added));
    } else {
        if (!entry) return refuse({"unknown", "no reference " + given["id"]});
        Value* labels = entry->find("labels");
        if (!labels || !labels->isArray()) return refuse({"invalid", given["id"] + " has no list of labels; run validate"});
        labels->arr.push_back(std::move(label));
    }
    saveLedger(paths.ledger, ledger.doc, ledger.crlf, nowIso());
    std::printf("%s %s: %s\n", isNew ? "added" : "relabelled", given["id"].c_str(), given["licence"].c_str());
    return 0;
}

int listReferences(const Paths& paths, bool json) {
    const LoadedLedger ledger = loadLedger(paths.ledger);
    const Value* list = ledger.doc.find(kReferencesKey);
    if (json) {
        std::printf("%s\n", list ? dumpIndent2(*list).c_str() : "[]");
        return 0;
    }
    if (!list || !list->isArray() || list->arr.empty()) {
        std::printf("no references\n");
        return 0;
    }
    for (const auto& e : list->arr) {
        std::string line = textOf(e, "id") + " | " + textOf(e, "kind") + " | " + textOf(e, "title");
        const Value* labels = e.find("labels");
        if (labels && labels->isArray() && !labels->arr.empty()) {
            const Value& now = labels->arr.back();
            const Value* origin = now.find("origin");
            line += " | licence: " + textOf(now, "licence") + " | origin: ";
            if (isUnrecorded(origin)) line += "unrecorded";
            else if (!origin || !origin->isObject()) line += "missing";
            else
                line += "from " + textOf(*origin, "obtained_from") + ", how " + textOf(*origin, "obtained_how") + ", on " + textOf(*origin, "obtained_on") +
                        ", recorded by " + textOf(*origin, "recorded_by") + ", licence read in " + textOf(*origin, "licence_source");
        } else {
            line += " | no labels";
        }
        for (char& c : line)
            if (static_cast<unsigned char>(c) < 0x20) c = ' ';  // one line per reference
        std::printf("%s\n", line.c_str());
    }
    return 0;
}

}  // namespace

std::vector<std::string> referenceViolations(const Value& doc) {
    std::vector<std::string> out;
    const Value* list = doc.find(kReferencesKey);
    if (!list) return out;
    if (!list->isArray()) return {"references is not a list"};
    std::set<std::string> ids;
    for (std::size_t i = 0; i < list->arr.size(); ++i) {
        const Value& e = list->arr[i];
        std::string who = "reference number " + std::to_string(i + 1);
        if (!e.isObject()) {
            out.push_back(who + " is not an object");
            continue;
        }
        const std::string id = textOf(e, "id");
        const auto idProblem = fieldProblem("id", id, "missing");
        if (idProblem) out.push_back(who + ": " + idProblem->why);
        else who = "reference " + id;
        if (!idProblem && !ids.insert(id).second) out.push_back(who + ": the id is used more than once");
        for (const char* f : {"kind", "title"})
            if (auto p = fieldProblem(f, textOf(e, f), "missing")) out.push_back(who + ": " + p->why);
        const Value* labels = e.find("labels");
        if (!labels || !labels->isArray() || labels->arr.empty()) {
            out.push_back(who + " has no labels");
            continue;
        }
        for (std::size_t k = 0; k < labels->arr.size(); ++k) {
            const Value& label = labels->arr[k];
            const std::string where = who + ", label " + std::to_string(k + 1) + ": ";
            if (auto p = fieldProblem("licence", textOf(label, "licence"), "missing")) out.push_back(where + p->why);
            const Value* origin = label.find("origin");
            if (isUnrecorded(origin)) continue;
            for (const char* f : kOriginFields)
                if (auto p = fieldProblem(f, origin ? textOf(*origin, f) : std::string(), "origin_missing")) out.push_back(where + "origin " + p->why);
        }
    }
    return out;
}

int cmdReference(const Paths& paths, const std::vector<std::string>& rest) {
    const std::string what = rest.empty() ? std::string() : rest[0];
    if (what == "add" || what == "relabel") return saveReference(paths, rest, what == "add");
    if (what == "list") {
        if (rest.size() == 1) return listReferences(paths, false);
        if (rest.size() == 2 && rest[1] == "--json") return listReferences(paths, true);
        return usage("list takes only --json");
    }
    return usage("give add, relabel or list");
}

}  // namespace mgledger
