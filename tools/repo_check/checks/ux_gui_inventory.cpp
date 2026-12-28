// ux-gui-inventory (MG-844): static inventory of the studio's named Qt objects (actions, docks,
// controls) in src/gui (MG-309). Port of scripts/ux_gui_inventory.py with the same rules and output.
//   mg_repo_check ux-gui-inventory [--root DIR] [--json]
// Extraction rules: literal setObjectName("x") / setObjectName(QStringLiteral("x")) and the literal name argument of
// the known naming helpers below. Any setObjectName call with a non-literal argument that is not one of the known
// helper bodies fails (exit 1) so that a new naming helper can never silently hide controls from the capability map.
// Also the library of ux-capability and ia-catalogue (ux_gui_inventory.h). Reads source text only.
#include "ux_gui_inventory.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check::ux {
namespace {

struct Helper {
    const char* file;
    const char* name;
    std::size_t idx;  // zero-based index of the literal objectName argument
    const char* kind;
};

const std::vector<Helper> kHelpers = {
    {"mainwindow.cpp", "dock", 2, "dock"},
    {"mainwindow.cpp", "act", 2, "action"},
    {"composer_session.cpp", "makeTable", 2, "control"},
    {"composer_session.cpp", "button", 1, "control"},
    {"generator_browser.cpp", "makeTable", 1, "control"},
    {"generator_browser.cpp", "button", 1, "control"},
    {"composer_workbench.cpp", "named", 1, "control"},
    {"instrument_preview.cpp", "named", 1, "control"},
    {"instrument_browser.cpp", "named", 1, "control"},  // MG-515
    {"provider_studio.cpp", "named", 1, "control"},
    {"mgl_editor.cpp", "button", 1, "control"},
    {"panels.cpp", "spin", 0, "control"},
    {"export_assistant_dialog.cpp", "box", 1, "control"},       // MG-524 check boxes
    {"studio_shell.cpp", "shellAction", 1, "action"},           // MG-393 Studio 2.0 shell menu commands
    {"studio_shell.cpp", "shellDock", 3, "dock"},               // MG-395 Studio 2.0 shell arrangement docks
    {"global_transport_bar.cpp", "button", 1, "control"},       // MG-396 transport buttons
    {"global_transport_bar.cpp", "readoutLabel", 1, "control"}, // MG-396 transport readouts
    {"project_header_bar.cpp", "makeLabel", 1, "control"},      // MG-397 project header labels
    {"context_inspector.cpp", "inspectorButton", 2, "control"}, // MG-398 inspector buttons
    {"factory_panel.cpp", "makeTable", 1, "control"},           // MG-3661 Song factory tables
    {"factory_panel.cpp", "makeButton", 2, "control"},          // MG-3661 Song factory buttons
    {"factory_panel.cpp", "named", 1, "control"},               // MG-3661 Song factory fields
    {"factory_run_page.cpp", "makeTable", 1, "control"},        // MG-3661 Run tables
    {"factory_run_page.cpp", "makeButton", 2, "control"},       // MG-3661 Run buttons
    {"factory_run_page.cpp", "named", 1, "control"},            // MG-3661 Run fields
    {"factory_ask_view.cpp", "button", 0, "control"},           // MG-3665 ask view buttons
};

// Non-literal setObjectName sites that are helper bodies (or a documented dynamic family).
const std::set<std::pair<std::string, std::string>> kKnownDynamic = {
    {"composer_session.cpp", "t->setObjectName(name);"},
    {"composer_session.cpp", "b->setObjectName(name);"},
    {"composer_workbench.cpp", "w->setObjectName(QString::fromLatin1(objectName));"},
    {"generator_browser.cpp", "t->setObjectName(objectName);"},
    {"generator_browser.cpp", "b->setObjectName(name);"},
    {"generator_browser.cpp", "box->setObjectName(qs(\"generatorParam_\" + p.name));"},
    {"ai_song_flow.cpp", "box->setObjectName(QStringLiteral(\"roleChoice_\") + qs(c.role));"},  // MG-1589 one checkbox per role
    {"instrument_preview.cpp", "w->setObjectName(objectName);"},
    {"instrument_browser.cpp", "w->setObjectName(objectName);"},  // MG-515 named() helper body
    {"mainwindow.cpp", "d->setObjectName(name);"},
    {"mainwindow.cpp", "a->setObjectName(name);"},
    {"mgl_editor.cpp", "b->setObjectName(name);"},
    {"export_assistant_dialog.cpp", "b->setObjectName(name);"},  // MG-524 box() helper body
    {"panels.cpp", "sb->setObjectName(name);"},
    {"provider_studio.cpp", "w->setObjectName(objectName);"},
    {"studio_shell.cpp", "a->setObjectName(QString::fromLatin1(name));"},  // MG-393 shellAction() helper body
    {"studio_shell.cpp", "d->setObjectName(QString::fromLatin1(name));"},  // MG-395 shellDock() helper body
    {"project_header_bar.cpp", "l->setObjectName(QString::fromLatin1(objectName));"},  // MG-397 makeLabel() body
    {"context_inspector.cpp", "b->setObjectName(QString::fromLatin1(name));"},  // MG-398 inspectorButton() body
    {"factory_panel.cpp", "t->setObjectName(objectName);"},      // MG-3661 makeTable() body
    {"factory_panel.cpp", "b->setObjectName(objectName);"},      // MG-3661 makeButton() body
    {"factory_panel.cpp", "w->setObjectName(objectName);"},      // MG-3661 named() body
    {"factory_run_page.cpp", "t->setObjectName(objectName);"},   // MG-3661 makeTable() body
    {"factory_run_page.cpp", "b->setObjectName(objectName);"},   // MG-3661 makeButton() body
    {"factory_run_page.cpp", "w->setObjectName(objectName);"},   // MG-3661 named() body
    {"factory_ask_view.cpp", "b->setObjectName(QString::fromLatin1(name));"},  // MG-3665 button() body
    {"global_transport_bar.cpp", "b->setObjectName(name);"},  // MG-396 button() helper body
    {"global_transport_bar.cpp", "l->setObjectName(name);"},  // MG-396 readoutLabel() helper body
    {"template_panel.cpp", "w->setObjectName(qs(\"promptTemplateParam_\" + p.id));"},  // MG-449 parameter editors
    {"provider_parameters_panel.cpp", "s->setObjectName(QString(\"paramsEdit_%1\").arg(key));"},  // MG-588 editors
    {"provider_parameters_panel.cpp", "value->setObjectName(QString(\"paramsRow_%1\").arg(row.key));"},  // MG-588
    {"provider_parameters_panel.cpp", "source->setObjectName(QString(\"paramsSource_%1\").arg(row.key));"},  // MG-588
    {"review_hub.cpp", "void nameObject(QObject* o, const QString& n) { o->setObjectName(n); }"},  // MG-600 families
    {"settings_window.cpp", "void nameObject(QObject* o, const QString& n) { o->setObjectName(n); }"},  // MG-601
    {"brief_editor.cpp", "box->setObjectName(name);"},  // MG-4260 addBox() body
    {"factory_batch_strip.cpp", "b->setObjectName(objectName);"},  // MG-4850 one pair of buttons per place that makes a batch
    {"context_action_dialog.cpp", "b->setObjectName(QString::fromUtf8(name));"},  // MG-4448 answerButton() helper body
};

// Dynamic families: one map row with a trailing '*' covers every generated name (dict order of the script).
const std::vector<std::pair<std::string, std::string>> kFamilies = {
    {"generatorParam_*", "generator_browser.cpp"},
    {"promptTemplateParam_*", "template_panel.cpp"},
    {"proofEBriefAnswerBox", "brief_editor.cpp"},  // MG-4260: the answer that filled in the brief
    {"showBatchButton", "factory_batch_strip.cpp"},  // MG-4850: the batch window's pair in the status bar
    {"stopBatchButton", "factory_batch_strip.cpp"},
    {"showRunPageBatchButton", "factory_batch_strip.cpp"},  // and the Run page's
    {"stopRunPageBatchButton", "factory_batch_strip.cpp"},
    {"contextActionStoreAnswer", "context_action_dialog.cpp"},  // MG-4448: the buttons of an answer that is not stored
    {"contextActionCopyAnswer", "context_action_dialog.cpp"},
    {"contextActionSaveAnswer", "context_action_dialog.cpp"},
    {"proofEAnswerBox*", "brief_editor.cpp"},  // MG-4260: one box per answer of a Write
    {"paramsEdit_*", "provider_parameters_panel.cpp"},  // MG-588: one editor per derived parameter key
    {"paramsRow_*", "provider_parameters_panel.cpp"},
    {"paramsSource_*", "provider_parameters_panel.cpp"},
    // MG-600 Review hub: one name per section, view and action of the Qt-free review table
    {"reviewPage_*", "review_hub.cpp"},
    {"reviewActions_*", "review_hub.cpp"},
    {"reviewAction_*", "review_hub.cpp"},
    {"reviewViews_*", "review_hub.cpp"},
    {"reviewView_*", "review_hub.cpp"},
    {"reviewPlaceholder_*", "review_hub.cpp"},
    {"reviewShowHere_*", "review_hub.cpp"},
    // MG-601 Settings window: one name per section, entry and bound command of the Qt-free settings table
    {"settingsSection_*", "settings_window.cpp"},
    {"settingsEntry_*", "settings_window.cpp"},
    {"settingsControl_*", "settings_window.cpp"},
};

bool identStart(char c) { return isAlpha(c) || c == '_'; }
bool identChar(char c) { return isAlnum(c) || c == '_'; }

// "ident" at pos (pos is the opening quote): end after the closing quote, or npos.
std::size_t quotedIdent(const std::string& t, std::size_t pos, std::string* name) {
    if (pos >= t.size() || t[pos] != '"' || pos + 1 >= t.size() || !identStart(t[pos + 1])) return std::string::npos;
    std::size_t q = pos + 2;
    while (q < t.size() && identChar(t[q])) ++q;
    if (q >= t.size() || t[q] != '"') return std::string::npos;
    if (name) *name = t.substr(pos + 1, q - pos - 1);
    return q + 1;
}

// LIT = ^\s*(?:QStringLiteral\()?"(ident)"\)?\s*$ (match on one argument).
bool litMatch(const std::string& arg, std::string* name) {
    std::size_t p = skipSpace(arg, 0);
    for (const bool withQ : {true, false}) {
        std::size_t q = p;
        if (withQ) {
            if (arg.compare(q, 15, "QStringLiteral(") != 0) continue;
            q += 15;
        }
        std::string n;
        const std::size_t e = quotedIdent(arg, q, &n);
        if (e == std::string::npos) continue;
        for (const bool withParen : {true, false}) {
            std::size_t r = e;
            if (withParen) {
                if (r >= arg.size() || arg[r] != ')') continue;
                ++r;
            }
            if (skipSpace(arg, r) == arg.size()) {
                if (name) *name = n;
                return true;
            }
        }
    }
    return false;
}

std::string fileName(const fs::path& p) {
    const auto u8 = p.filename().u8string();
    return std::string(u8.begin(), u8.end());
}

bool cppName(const std::string& name) { return endsWith(pyLower(name), ".cpp"); }

}  // namespace

std::string stripComments(const std::string& text) {
    std::string out;
    std::size_t i = 0;
    const std::size_t n = text.size();
    while (i < n) {
        const char c = text[i];
        if (c == '"' || c == '\'') {
            std::size_t j = i + 1;
            while (j < n && text[j] != c) j += text[j] == '\\' ? 2 : 1;
            out.append(text, i, std::min(j + 1, n) - i);
            i = j + 1;
        } else if (text.compare(i, 2, "//") == 0) {
            const auto j = text.find('\n', i);
            i = j == std::string::npos ? n : j;
        } else if (text.compare(i, 2, "/*") == 0) {
            const auto j = text.find("*/", i + 2);
            i = j == std::string::npos ? n : j + 2;
        } else {
            out += c;
            ++i;
        }
    }
    return out;
}

bool callArgs(const std::string& text, std::size_t openIdx, std::vector<std::string>* args) {
    int depth = 0;
    std::size_t i = openIdx, start = openIdx + 1;
    args->clear();
    while (i < text.size()) {
        const char c = text[i];
        if (c == '"' || c == '\'') {
            std::size_t j = i + 1;
            while (j < text.size() && text[j] != c) j += text[j] == '\\' ? 2 : 1;
            i = j;
        } else if (c == '(' || c == '[' || c == '{') {
            ++depth;
        } else if (c == ')' || c == ']' || c == '}') {
            --depth;
            if (depth == 0) {
                args->push_back(text.substr(start, i - start));
                return true;
            }
        } else if (c == ',' && depth == 1) {
            args->push_back(text.substr(start, i - start));
            start = i + 1;
        }
        ++i;
    }
    return false;
}

std::pair<std::vector<GuiItem>, std::vector<std::string>> guiInventory(const fs::path& root) {
    const fs::path gui = root / "src" / "gui";
    std::map<std::string, GuiItem> items;
    std::vector<std::string> errors;
    std::error_code ec;
    if (!fs::is_directory(gui, ec)) return {{}, {"ERROR " + nativePath(gui) + ": not a directory"}};
    for (const auto& path : listDir(gui, &cppName)) {
        const std::string text = stripComments(readUniversal(path).value_or(std::string()));
        const std::string fname = fileName(path);
        const auto add = [&](const std::string& name, const std::string& kind) {
            auto it = items.find(name);
            if (it == items.end()) it = items.emplace(name, GuiItem{name, kind, {}}).first;
            auto& files = it->second.files;
            if (std::find(files.begin(), files.end(), fname) == files.end()) files.push_back(fname);
        };
        const std::string kSet = "setObjectName";
        // SET_LIT: setObjectName\(\s*(?:QStringLiteral\(\s*)?"(ident)"
        for (std::size_t pos = text.find(kSet); pos != std::string::npos; pos = text.find(kSet, pos + 1)) {
            std::size_t q = pos + kSet.size();
            if (q >= text.size() || text[q] != '(') continue;
            q = skipSpace(text, q + 1);
            std::string name;
            std::size_t e = std::string::npos;
            if (text.compare(q, 15, "QStringLiteral(") == 0) e = quotedIdent(text, skipSpace(text, q + 15), &name);
            if (e == std::string::npos) e = quotedIdent(text, q, &name);
            if (e != std::string::npos) add(name, name == "MidiGenesisMainWindow" ? "window" : "control");
        }
        // Every setObjectName\s*\( call: a non-literal argument must be a known helper body.
        for (std::size_t pos = text.find(kSet); pos != std::string::npos; pos = text.find(kSet, pos + 1)) {
            const std::size_t open = skipSpace(text, pos + kSet.size());
            if (open >= text.size() || text[open] != '(') continue;
            std::vector<std::string> args;
            if (callArgs(text, open, &args) && args.size() == 1 && litMatch(args[0], nullptr)) continue;
            const auto lsFound = pos == 0 ? std::string::npos : text.rfind('\n', pos - 1);
            const std::size_t ls = lsFound == std::string::npos ? 0 : lsFound + 1;
            const auto le = text.find('\n', pos);
            const std::string s = pyStrip(text.substr(ls, (le == std::string::npos ? text.size() : le) - ls));
            if (!kKnownDynamic.count({fname, s}))
                errors.push_back("ERROR " + fname + ": unrecognized non-literal naming site '" + s +
                                 "' (extend ux_gui_inventory.py)");
        }
        for (const auto& h : kHelpers) {
            if (fname != h.file) continue;
            int found = 0;
            const std::string helper = h.name;
            for (std::size_t pos = text.find(helper); pos != std::string::npos; pos = text.find(helper, pos + 1)) {
                if (pos > 0) {
                    const char prev = text[pos - 1];
                    if (identChar(prev) || prev == '>' || prev == '.' || prev == ':') continue;
                }
                const std::size_t open = skipSpace(text, pos + helper.size());
                if (open >= text.size() || text[open] != '(') continue;
                std::vector<std::string> args;
                if (!callArgs(text, open, &args) || args.size() <= h.idx) continue;
                std::string name;
                if (litMatch(args[h.idx], &name)) {
                    add(name, h.kind);
                    ++found;
                }
            }
            if (found == 0)
                errors.push_back("ERROR " + fname + ": helper '" + helper +
                                 "' produced no names (renamed? extend ux_gui_inventory.py)");
        }
    }
    for (const auto& [fam, fname] : kFamilies)
        if (fs::exists(gui / fname, ec)) items[fam] = GuiItem{fam, "control-family", {fname}};
    std::vector<GuiItem> out;
    for (auto& kv : items) out.push_back(std::move(kv.second));
    return {out, errors};
}

namespace {

PJ itemsJson(const std::vector<GuiItem>& items) {
    PJ arr = PJ::arr();
    for (const auto& it : items) {
        PJ o = PJ::obj();
        o.set("objectName", PJ::string(it.objectName));
        o.set("kind", PJ::string(it.kind));
        o.set("files", PJ::strList(it.files));
        arr.push(std::move(o));
    }
    return arr;
}

std::string pad(const std::string& s, std::size_t width) {
    const std::size_t n = codePoints(s);
    return n >= width ? s : s + std::string(width - n, ' ');
}

int run(const Context& ctx) {
    const bool json = std::find(ctx.args.begin(), ctx.args.end(), "--json") != ctx.args.end();
    const auto [items, errors] = guiInventory(ctx.root);
    if (json) {
        PJ doc = PJ::obj();
        doc.set("items", itemsJson(items));
        doc.set("errors", PJ::strList(errors));
        std::cout << dumps(doc, 1) << "\n";
    } else {
        for (const auto& it : items)
            std::cout << pad(it.kind, 15) << " " << pad(it.objectName, 40) << " " << join(it.files, ",") << "\n";
        for (const auto& e : errors) std::cout << e << "\n";
        std::cout << "inventory: " << items.size() << " named objects, " << errors.size() << " errors\n";
    }
    return errors.empty() ? kExitOk : kExitDefects;
}

// ---- planted cases (also covers the shared Python-compatible JSON helpers of ux_json.h) ----

void selfTest(Cases& c, const Context&) {
    {
        PJ o = PJ::obj();
        o.set("b", PJ::integer(1));
        o.set("a", PJ::arr({PJ::string("x\"\n"), PJ::boolean(true), PJ()}));
        o.set("e", PJ::obj());
        o.set("l", PJ::arr());
        c.expect("dumps-indent-2", dumps(o, 2) ==
                                       "{\n  \"b\": 1,\n  \"a\": [\n    \"x\\\"\\n\",\n    true,\n    null\n  ],\n"
                                       "  \"e\": {},\n  \"l\": []\n}",
                 dumps(o, 2));
        c.expect("dumps-compact-and-canonical", dumps(o, -1) == R"({"b": 1, "a": ["x\"\n", true, null], "e": {}, "l": []})" &&
                                                    canonical(o) == R"({"a": ["x\"\n", true, null], "b": 1, "e": {}, "l": []})",
                 canonical(o));
        o.set("b", PJ::integer(2));
        c.expect("set-keeps-position", o.o.front().first == "b" && o.o.front().second.i == 2);
    }
    {
        const auto p = parse("{not json");
        c.expect("parse-error-python-text",
                 !p.value && p.error == "Expecting property name enclosed in double quotes: line 1 column 2 (char 1)", p.error);
        const auto q = parse("[1,\n 2,]");
        c.expect("parse-error-line-column", !q.value && q.error == "Expecting value: line 2 column 4 (char 7)", q.error);
        const auto e = parse("");
        c.expect("parse-empty", !e.value && e.error == "Expecting value: line 1 column 1 (char 0)", e.error);
        const auto x = parse("{\"a\": 1} x");
        c.expect("parse-extra-data", !x.value && x.error == "Extra data: line 1 column 10 (char 9)", x.error);
        const auto r = parse(R"({"z": 1, "a": {"k": [1.5, "\u00e9"]}})");
        c.expect("parse-keeps-order", r.value && r.value->o.size() == 2 && r.value->o[0].first == "z" &&
                                          dumps(*r.value, -1) == "{\"z\": 1, \"a\": {\"k\": [1.5, \"\xC3\xA9\"]}}");
        const auto a = parse(R"({"x": 1, "y": true})");
        const auto b = parse(R"({"y": 1, "x": 1.0})");
        c.expect("python-equality", a.value && b.value && pyEqual(*a.value, *b.value));
    }
    c.expect("repr", pyReprList({"a", "it's", "b\\c"}) == "['a', \"it's\", 'b\\\\c']" && pyStr(PJ()) == "None");
    {
        const std::string t = "a(\"x//y\", 'c') // gone\nb /* gone */ c";
        c.expect("strip-comments-keeps-literals", stripComments(t) == "a(\"x//y\", 'c') \nb  c", stripComments(t));
        std::vector<std::string> args;
        const std::string call = "f(a, g(b, c), \"d,e\") tail";
        c.expect("call-args", callArgs(call, 1, &args) && args.size() == 3 && args[1] == " g(b, c)" && args[2] == " \"d,e\"");
        c.expect("call-args-unbalanced", !callArgs("f(a, (b", 1, &args));
        c.expect("literal-name", litMatch(" QStringLiteral(\"okName\") ", nullptr) && !litMatch("name", nullptr));
    }
    {
        TempTree t("guiinv");
        t.write("src/gui/panels.cpp",
                "void P::f() { x->setObjectName(\"libraryOpen\"); y->setObjectName(QStringLiteral(\"other\")); "
                "spin(\"spinA\", 1); }\n");
        auto [items, errors] = guiInventory(t.root());
        c.expect("clean-scan", errors.empty() && items.size() == 3 && items[0].objectName == "libraryOpen" &&
                                   items[2].objectName == "spinA");
        t.write("src/gui/panels.cpp", "void P::f() { x->setObjectName(someVariable); }\n");
        auto [items2, errors2] = guiInventory(t.root());
        c.expect("unknown-naming-site",
                 errors2.size() == 2 &&
                     errors2[0] == "ERROR panels.cpp: unrecognized non-literal naming site 'void P::f() { "
                                   "x->setObjectName(someVariable); }' (extend ux_gui_inventory.py)" &&
                     errors2[1] == "ERROR panels.cpp: helper 'spin' produced no names (renamed? extend ux_gui_inventory.py)",
                 errors2.empty() ? "" : errors2[0]);
        TempTree empty("guiinv_empty");
        auto [items3, errors3] = guiInventory(empty.root());
        c.expect("missing-gui-dir", items3.empty() && errors3.size() == 1 && endsWith(errors3[0], ": not a directory"));
    }
}

}  // namespace

MG_REPO_CHECK(ux_gui_inventory, "ux-gui-inventory", "static inventory of the studio's named Qt objects in src/gui",
              run, selfTest);

}  // namespace mg::repo_check::ux
