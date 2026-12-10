// loc-census (CTest governance.r8_loc_census, MG-1006, Round 8 R8F05-AC01): physical, non-blank and non-comment line
// counts per tracked file, with one class per file from the reviewed class table.
//   mg_repo_check loc-census [--files LIST] --classes TSV --out DIR
// Writes DIR/loc.tsv (path, class, language, physical, nonblank, noncomment; sorted by path) and DIR/summary.txt
// (per class, per language, totals). A file no table row covers is `unknown` and a defect (exit 1); a bad table is an
// input error (exit 2). Lines are split on LF (a CR before LF is dropped, a lone CR is content); bytes are counted, not
// decoded. Comment rules by file name: C/C++, CMake, the hash-comment group, `text` (no rule). Starts no process.
#include <cctype>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

struct Counts {
    long long physical = 0, nonblank = 0, noncomment = 0;
    bool unterminated = false;
};

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f'; }
bool isIdent(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

std::vector<std::string_view> physicalLines(std::string_view text) {
    std::vector<std::string_view> out;
    std::size_t start = 0;
    while (start < text.size()) {
        const auto nl = text.find('\n', start);
        if (nl == std::string_view::npos) {
            out.push_back(text.substr(start));
            break;
        }
        std::string_view line = text.substr(start, nl - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        out.push_back(line);
        start = nl + 1;
    }
    return out;
}

bool blank(std::string_view l) {
    for (char c : l)
        if (!isSpace(c)) return false;
    return true;
}

std::string languageOf(const std::string& rel) {
    const auto slash = rel.rfind('/');
    const std::string name = slash == std::string::npos ? rel : rel.substr(slash + 1);
    if (name == "CMakeLists.txt") return "cmake";
    if (name == ".gitignore" || name == ".gitattributes") return "hash";
    const std::string ext = asciiLower(pySuffix(rel));
    static const std::set<std::string> cpp = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"};
    if (cpp.count(ext)) return "cpp";
    if (ext == ".cmake") return "cmake";
    if (ext == ".py") return "python";
    static const std::set<std::string> hash = {".sh", ".ps1", ".yml", ".yaml", ".toml"};
    if (hash.count(ext)) return "hash";
    return "text";
}

// C/C++: line and block comments; string, character and raw string literals are code.
Counts countCpp(std::string_view text) {
    enum class S { Code, Block, Str, Chr, Raw } s = S::Code;
    std::string rawEnd;
    Counts n;
    for (const auto line : physicalLines(text)) {
        ++n.physical;
        if (blank(line)) continue;
        ++n.nonblank;
        bool code = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            const char c = line[i];
            switch (s) {
            case S::Block:
                if (c == '*' && i + 1 < line.size() && line[i + 1] == '/') {
                    s = S::Code;
                    ++i;
                }
                break;
            case S::Str:
            case S::Chr:
                code = code || !isSpace(c);
                if (c == '\\') ++i;
                else if ((s == S::Str && c == '"') || (s == S::Chr && c == '\'')) s = S::Code;
                break;
            case S::Raw:
                code = code || !isSpace(c);
                if (line.substr(i, rawEnd.size()) == rawEnd) {
                    i += rawEnd.size() - 1;
                    s = S::Code;
                }
                break;
            case S::Code:
                if (c == '/' && i + 1 < line.size() && line[i + 1] == '/') {
                    i = line.size();
                    break;
                }
                if (c == '/' && i + 1 < line.size() && line[i + 1] == '*') {
                    s = S::Block;
                    ++i;
                    break;
                }
                if (!isSpace(c)) code = true;
                if (c == '"') {
                    // Raw string: R" preceded by an optional u8/u/U/L prefix and no other identifier character.
                    std::size_t p = i;
                    if (p >= 1 && line[p - 1] == 'R') {
                        std::size_t q = p - 1;
                        if (q >= 2 && line.substr(q - 2, 2) == "u8") q -= 2;
                        else if (q >= 1 && (line[q - 1] == 'u' || line[q - 1] == 'U' || line[q - 1] == 'L')) q -= 1;
                        if (q == 0 || !isIdent(line[q - 1])) {
                            const auto open = line.find('(', i + 1);
                            if (open != std::string_view::npos) {
                                rawEnd = ")" + std::string(line.substr(i + 1, open - i - 1)) + "\"";
                                s = S::Raw;
                                i = open;
                                break;
                            }
                        }
                    }
                    s = S::Str;
                } else if (c == '\'') {
                    if (!(i > 0 && isIdent(line[i - 1]) && std::isdigit(static_cast<unsigned char>(line[i - 1])))) s = S::Chr;
                }
                break;
            }
        }
        if (s == S::Str || s == S::Chr) s = S::Code;  // an unterminated literal ends with its line
        if (code) ++n.noncomment;
    }
    n.unterminated = s == S::Block;
    return n;
}

// Length of a CMake bracket opener `[=*[` at i (0 when none); level = number of '='.
std::size_t bracketOpen(std::string_view l, std::size_t i, std::size_t* level) {
    if (i >= l.size() || l[i] != '[') return 0;
    std::size_t j = i + 1;
    while (j < l.size() && l[j] == '=') ++j;
    if (j < l.size() && l[j] == '[') {
        *level = j - i - 1;
        return j - i + 1;
    }
    return 0;
}

// CMake: `#` line comments, `#[=[ ... ]=]` bracket comments, quoted and bracket arguments are code.
Counts countCmake(std::string_view text) {
    enum class S { Code, Comment, Str, Arg } s = S::Code;
    std::string close;
    Counts n;
    for (const auto line : physicalLines(text)) {
        ++n.physical;
        if (blank(line)) continue;
        ++n.nonblank;
        bool code = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            const char c = line[i];
            if (s == S::Comment || s == S::Arg) {
                if (s == S::Arg) code = code || !isSpace(c);
                if (line.substr(i, close.size()) == close) {
                    i += close.size() - 1;
                    s = S::Code;
                }
                continue;
            }
            if (s == S::Str) {
                code = code || !isSpace(c);
                if (c == '\\') ++i;
                else if (c == '"') s = S::Code;
                continue;
            }
            std::size_t level = 0;
            if (c == '#') {
                const auto len = bracketOpen(line, i + 1, &level);
                if (len == 0) break;
                close = "]" + std::string(level, '=') + "]";
                s = S::Comment;
                i += len;
                continue;
            }
            if (!isSpace(c)) code = true;
            if (c == '"') {
                s = S::Str;
            } else if (const auto len = bracketOpen(line, i, &level); len != 0) {
                close = "]" + std::string(level, '=') + "]";
                s = S::Arg;
                i += len - 1;
            }
        }
        if (code) ++n.noncomment;
    }
    n.unterminated = s == S::Comment;
    return n;
}

// Hash-comment group (Python, shell, PowerShell, YAML, TOML, git files): `#` outside quotes; triple quotes span lines.
Counts countHash(std::string_view text) {
    std::string triple;  // open triple quote, if any
    Counts n;
    for (const auto line : physicalLines(text)) {
        ++n.physical;
        if (blank(line)) continue;
        ++n.nonblank;
        bool code = false;
        char quote = 0;
        for (std::size_t i = 0; i < line.size(); ++i) {
            const char c = line[i];
            if (!triple.empty()) {
                code = code || !isSpace(c);
                if (line.substr(i, 3) == triple) {
                    triple.clear();
                    i += 2;
                }
                continue;
            }
            if (quote) {
                code = true;
                if (c == '\\') ++i;
                else if (c == quote) quote = 0;
                continue;
            }
            if (c == '#') break;
            if (!isSpace(c)) code = true;
            if ((c == '"' || c == '\'') && line.substr(i, 3) == std::string(3, c)) {
                triple = std::string(3, c);
                i += 2;
            } else if (c == '"' || c == '\'') {
                quote = c;
            }
        }
        if (code) ++n.noncomment;
    }
    return n;
}

Counts countText(std::string_view text) {
    Counts n;
    for (const auto line : physicalLines(text)) {
        ++n.physical;
        if (!blank(line)) ++n.nonblank, ++n.noncomment;
    }
    return n;
}

Counts countLines(const std::string& language, std::string_view text) {
    if (language == "cpp") return countCpp(text);
    if (language == "cmake") return countCmake(text);
    if (language == "python" || language == "hash") return countHash(text);
    return countText(text);
}

const std::set<std::string>& classNames() {
    static const std::set<std::string> c = {"source", "test", "generated", "vendor", "docs", "spec", "config", "script"};
    return c;
}

struct ClassTable {
    std::map<std::string, std::string> rows;  // pattern -> class
};

std::optional<ClassTable> readClasses(const fs::path& p, std::string* err) {
    const auto text = readText(p);
    if (!text) {
        *err = "cannot read the class table";
        return std::nullopt;
    }
    ClassTable t;
    int ln = 0;
    for (const auto& raw : splitLines(*text)) {
        ++ln;
        const std::string l = trim(raw);
        if (l.empty() || l[0] == '#') continue;
        std::vector<std::string> cells;
        std::stringstream ss(raw);
        std::string cell;
        while (std::getline(ss, cell, '\t')) cells.push_back(trim(cell));
        if (cells.size() < 2) {
            *err = "class table line " + std::to_string(ln) + " needs pattern<TAB>class";
            return std::nullopt;
        }
        if (cells[0] == "pattern" && cells[1] == "class") continue;
        if (!classNames().count(cells[1])) {
            *err = "class table line " + std::to_string(ln) + " has unknown class '" + cells[1] + "'";
            return std::nullopt;
        }
        if (!t.rows.emplace(cells[0], cells[1]).second) {
            *err = "class table line " + std::to_string(ln) + " repeats pattern '" + cells[0] + "'";
            return std::nullopt;
        }
    }
    return t;
}

std::string classOf(const ClassTable& t, const std::string& rel) {
    std::size_t best = 0;
    std::string cls = "unknown";
    for (const auto& [pattern, c] : t.rows) {
        const bool prefix = !pattern.empty() && pattern.back() == '/';
        const bool hit = prefix ? rel.compare(0, pattern.size(), pattern) == 0 : rel == pattern;
        if (hit && pattern.size() > best) {
            best = pattern.size();
            cls = c;
        }
    }
    return cls;
}

bool excludedPath(const std::string& rel) {
    std::size_t start = 0;
    while (start <= rel.size()) {
        const auto slash = rel.find('/', start);
        const std::string seg = rel.substr(start, slash == std::string::npos ? std::string::npos : slash - start);
        if (seg.rfind("r6-holdout", 0) == 0) return true;
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return false;
}

int run(const Context& ctx) {
    const std::string classesArg = optionValue(ctx, "--classes");
    const std::string outArg = optionValue(ctx, "--out");
    if (classesArg.empty() || outArg.empty()) {
        std::cout << "loc-census: --classes TSV and --out DIR are required\n";
        return kExitError;
    }
    fs::path classesPath = pathFromUtf8(classesArg);
    if (classesPath.is_relative()) classesPath = ctx.root / classesPath;
    std::string err;
    const auto table = readClasses(classesPath, &err);
    if (!table) {
        std::cout << "loc-census: " << err << "\n";
        return kExitError;
    }
    Reporter rep;
    struct Sum {
        long long files = 0, physical = 0, nonblank = 0, noncomment = 0;
        void add(const Counts& c) {
            ++files;
            physical += c.physical;
            nonblank += c.nonblank;
            noncomment += c.noncomment;
        }
    };
    std::map<std::string, Sum> byClass, byLanguage;
    Sum total;
    std::vector<std::string> unterminated;
    std::string rows = "path\tclass\tlanguage\tphysical\tnonblank\tnoncomment\n";
    long long unknown = 0;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        if (excludedPath(rel)) continue;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            rep.defect(rel, 1, "cannot read the file");
            continue;
        }
        const std::string lang = languageOf(rel);
        const std::string cls = classOf(*table, rel);
        const Counts c = countLines(lang, *text);
        if (c.unterminated) unterminated.push_back(rel);
        if (cls == "unknown") {
            ++unknown;
            rep.defect(rel, 1, "unclassified path (no class table row)");
        }
        byClass[cls].add(c);
        byLanguage[lang].add(c);
        total.add(c);
        rows += rel + "\t" + cls + "\t" + lang + "\t" + std::to_string(c.physical) + "\t" + std::to_string(c.nonblank) +
                "\t" + std::to_string(c.noncomment) + "\n";
    }
    auto line = [](const std::string& kind, const std::string& key, const Sum& s) {
        return kind + "\t" + key + "\t" + std::to_string(s.files) + "\t" + std::to_string(s.physical) + "\t" +
               std::to_string(s.nonblank) + "\t" + std::to_string(s.noncomment) + "\n";
    };
    std::string summary = "# mg_repo_check loc-census (MG-1006, R8F05-AC01); counts, not quality judgements\n";
    summary += "group\tkey\tfiles\tphysical\tnonblank\tnoncomment\n";
    for (const auto& [k, s] : byClass) summary += line("class", k, s);
    for (const auto& [k, s] : byLanguage) summary += line("language", k, s);
    summary += line("total", "all", total);
    summary += "unknown=" + std::to_string(unknown) + "\n";
    summary += "unterminated-comments=" + std::to_string(unterminated.size());
    for (const auto& u : unterminated) summary += " " + u;
    summary += "\n";
    fs::path out = pathFromUtf8(outArg);
    std::error_code ec;
    fs::create_directories(out, ec);
    if (!writeText(out / "loc.tsv", rows) || !writeText(out / "summary.txt", summary)) {
        std::cout << "loc-census: cannot write into the output folder\n";
        return kExitError;
    }
    if (rep.count() == 0)
        std::cout << "loc census: OK files=" << total.files << "\n";
    else
        std::cout << "loc census: DEFECTS " << rep.count() << "\n";
    return rep.finish();
}

std::string cellOf(const std::string& tsv, const std::string& path, int column) {
    for (const auto& l : splitLines(tsv)) {
        std::vector<std::string> cells;
        std::stringstream ss(l);
        std::string cell;
        while (std::getline(ss, cell, '\t')) cells.push_back(cell);
        if (!cells.empty() && cells[0] == path && static_cast<int>(cells.size()) > column) return cells[column];
    }
    return "<absent>";
}

void selfTest(Cases& c, const Context&) {
    TempTree t("loc_census");
    // Hand count: 10 physical, 2 blank, 3 comment-only (one inside a block comment), a `//` inside a string.
    t.write("src/a.cpp",
            "// header comment\n"
            "#include <string>\n"
            "\n"
            "/* block start\n"
            "   block end */\n"
            "int f() {\n"
            "    const char* s = \"not // a comment\";\n"
            "\n"
            "    return s[0]; // trailing\n"
            "}");
    t.write("src/raw.cpp", "auto r = R\"x(/* not a comment\n// still raw\n)x\";\nint n = 1'000; // c\n");
    t.write("src/open.cpp", "int a;\n/* never closed\nint b;\n");
    t.write("CMakeLists.txt", "# c\n#[[ bracket\ncomment ]]\nset(A \"# not comment\") # tail\n\n#[=[x]=] add_x()\n");
    t.write("scripts/x.py", "#!/usr/bin/env python\nx = '#'  # c\n\"\"\"doc\n# inside\n\"\"\"\n");
    t.write("docs/r.md", "# Title\n\ntext\r\nlast");
    t.write("docs/gen.md", "generated\n");
    t.write("odd/file.txt", "a\rb\n");
    t.write("out/r6-holdout/secret.txt", "never\n");
    t.write("classes.tsv",
            "pattern\tclass\tnote\nsrc/\tsource\t\nCMakeLists.txt\tconfig\t\nscripts/\tscript\t\ndocs/\tdocs\t\n"
            "docs/gen.md\tgenerated\tnamed output\nclasses.tsv\tconfig\t\nout/\tconfig\t\n");
    const fs::path out = t.root() / "out" / "loc";  // top-level out is never walked
    auto runWith = [&](const std::string& classes) {
        Context k;
        k.root = t.root();
        k.args = {"--classes", classes, "--out", utf8(out)};
        return runCaptured(&run, k);
    };
    const Outcome r1 = runWith("classes.tsv");
    const std::string tsv1 = readText(out / "loc.tsv").value_or("");
    const std::string sum1 = readText(out / "summary.txt").value_or("");
    auto counts = [&](const std::string& p) {
        return cellOf(tsv1, p, 3) + "/" + cellOf(tsv1, p, 4) + "/" + cellOf(tsv1, p, 5);
    };
    c.expect("cpp-hand-count", counts("src/a.cpp") == "10/8/5", counts("src/a.cpp"));
    c.expect("cpp-raw-string-and-digit-separator", counts("src/raw.cpp") == "4/4/4", counts("src/raw.cpp"));
    c.expect("cmake-bracket-and-quotes", counts("CMakeLists.txt") == "6/5/2", counts("CMakeLists.txt"));
    c.expect("python-hash-and-triple-quote", counts("scripts/x.py") == "5/5/4", counts("scripts/x.py"));
    c.expect("text-crlf-and-final-line", counts("docs/r.md") == "4/3/3", counts("docs/r.md"));
    c.expect("lone-cr-is-content", counts("odd/file.txt") == "1/1/1", counts("odd/file.txt"));
    c.expect("unterminated-block-to-eof",
             counts("src/open.cpp") == "3/3/1" && sum1.find("unterminated-comments=1 src/open.cpp") != std::string::npos,
             counts("src/open.cpp"));
    c.expect("generated-exact-beats-folder", cellOf(tsv1, "docs/gen.md", 1) == "generated" &&
                                                 cellOf(tsv1, "docs/r.md", 1) == "docs");
    c.expect("unknown-is-defect", r1.exit == kExitDefects && cellOf(tsv1, "odd/file.txt", 1) == "unknown" &&
                                      r1.contains("odd/file.txt:1 unclassified path") && sum1.find("unknown=1") != std::string::npos);
    c.expect("holdout-never-listed", tsv1.find("r6-holdout") == std::string::npos);
    auto column = [](const std::string& l, int n) {
        std::stringstream ss(l);
        std::string cell;
        for (int i = 0; i <= n; ++i)
            if (!std::getline(ss, cell, '\t')) return std::string("0");
        return cell;
    };
    long long phys = 0, classTotal = 0;
    for (const auto& l : splitLines(tsv1))
        if (!l.empty() && l.rfind("path\t", 0) != 0) phys += std::stoll(column(l, 3));
    for (const auto& l : splitLines(sum1))
        if (l.rfind("class\t", 0) == 0) classTotal += std::stoll(column(l, 3));
    c.expect("classes-sum-to-total", phys > 0 && phys == classTotal &&
                                         sum1.find("total\tall\t9\t" + std::to_string(phys) + "\t") != std::string::npos);
    const Outcome r2 = runWith("classes.tsv");
    c.expect("deterministic", r2.exit == r1.exit && readText(out / "loc.tsv").value_or("") == tsv1 &&
                                  readText(out / "summary.txt").value_or("") == sum1);
    t.write("odd/cls.tsv", "src/\tsource\nodd/\tconfig\nCMakeLists.txt\tconfig\nscripts/\tscript\ndocs/\tdocs\n"
                           "docs/gen.md\tgenerated\nclasses.tsv\tconfig\nout/\tconfig\n");
    const Outcome r3 = runWith("odd/cls.tsv");
    c.expect("all-classified-ok", r3.exit == kExitOk && r3.contains("loc census: OK files=10"));
    t.write("bad1.tsv", "src/\tlibrary\n");
    t.write("bad2.tsv", "src/\tsource\nsrc/\ttest\n");
    const Outcome b1 = runWith("bad1.tsv"), b2 = runWith("bad2.tsv"), b3 = runWith("missing.tsv");
    c.expect("table-errors-exit-2", b1.exit == kExitError && b1.contains("unknown class 'library'") &&
                                        b2.exit == kExitError && b2.contains("repeats pattern 'src/'") &&
                                        b3.exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(loc_census, "loc-census",
              "MG-1006: physical, non-blank and non-comment lines per tracked file with a reviewed class (unknown fails)",
              run, selfTest);

}  // namespace mg::repo_check
