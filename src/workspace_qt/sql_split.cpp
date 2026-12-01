// MG-323: splits migration DDL into single statements (QSqlQuery::exec runs one SQLite statement at a time).
// Comments are removed; quoted text ('...', "...") is kept verbatim, including semicolons and doubled quotes.
#include <cctype>

#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::ws {

std::vector<std::string> splitSqlStatements(const std::string& sql) {
    std::vector<std::string> out;
    std::string cur;
    auto flush = [&] {
        std::size_t b = 0, e = cur.size();
        while (b < e && std::isspace(static_cast<unsigned char>(cur[b]))) ++b;
        while (e > b && std::isspace(static_cast<unsigned char>(cur[e - 1]))) --e;
        if (e > b) out.push_back(cur.substr(b, e - b));
        cur.clear();
    };
    const std::size_t n = sql.size();
    for (std::size_t i = 0; i < n; ++i) {
        const char c = sql[i];
        if (c == '-' && i + 1 < n && sql[i + 1] == '-') {  // line comment
            while (i < n && sql[i] != '\n') ++i;
            cur += '\n';
            continue;
        }
        if (c == '/' && i + 1 < n && sql[i + 1] == '*') {  // block comment
            i += 2;
            while (i + 1 < n && !(sql[i] == '*' && sql[i + 1] == '/')) ++i;
            ++i;
            cur += ' ';
            continue;
        }
        if (c == '\'' || c == '"') {  // quoted text; a doubled quote is an escaped quote
            cur += c;
            ++i;
            while (i < n) {
                cur += sql[i];
                if (sql[i] == c) {
                    if (i + 1 < n && sql[i + 1] == c) {
                        cur += sql[++i];
                    } else {
                        break;
                    }
                }
                ++i;
            }
            continue;
        }
        if (c == ';') {
            flush();
            continue;
        }
        cur += c;
    }
    flush();
    return out;
}

}  // namespace mg::ws
