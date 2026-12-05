// mg_musicxml_xsd: validate MusicXML files against the vendored MusicXML 4.0 XSD with libxml2 (MG-860, R6-285).
// Development tool, never installed. Replaces scripts/validate_musicxml.ps1 (MSXML 6 / .NET).
//
// Usage: mg_musicxml_xsd --xsd <dir with musicxml.xsd, xml.xsd, xlink.xsd> <file> [<file>...]
// Prints "VALID <file>" or "INVALID <file> line <N>: <reason>[ (+K more)]" per file.
// Exit: 0 every file valid; 1 any file invalid or unreadable, or the schema unusable; 2 usage error.
//
// Offline: the two schema imports (http://www.musicxml.org/xsd/xml.xsd and .../xlink.xsd) resolve to the vendored
// files; any other URL with a network scheme is refused (reported, never fetched) and makes the file invalid; documents
// are parsed with XML_PARSE_NONET and without DTD loading, so the MusicXML DOCTYPE's remote DTD is never read.
// Standard C++20 and libxml2 only (portable rule, owner 2026-12-04).
#include <libxml/parser.h>
#include <libxml/parserInternals.h>
#include <libxml/xmlerror.h>
#include <libxml/xmlschemas.h>
#include <libxml/xmlversion.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Problem {
    int line = 0;
    std::string message;
};

struct Sink {
    std::vector<Problem> errors;
};

Sink* g_sink = nullptr;  // collects the problems of the document (or schema) being processed
std::string g_xsd_dir;
xmlExternalEntityLoader g_default_loader = nullptr;

constexpr std::string_view kXmlImport = "http://www.musicxml.org/xsd/xml.xsd";
constexpr std::string_view kXlinkImport = "http://www.musicxml.org/xsd/xlink.xsd";

std::string trimmed(const char* text) {
    std::string s = text ? text : "";
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
        s.pop_back();
    }
    std::replace(s.begin(), s.end(), '\n', ' ');
    return s;
}

#if LIBXML_VERSION >= 21200
void collect(void* ctx, const xmlError* error)
#else
void collect(void* ctx, xmlErrorPtr error)
#endif
{
    auto* sink = static_cast<Sink*>(ctx);
    if (sink == nullptr || error == nullptr || error->level == XML_ERR_WARNING) {
        return;
    }
    sink->errors.push_back({error->line, trimmed(error->message)});
}

bool has_network_scheme(std::string_view url) {
    std::string lower(url.substr(0, 8));
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return lower.rfind("http://", 0) == 0 || lower.rfind("https://", 0) == 0 || lower.rfind("ftp://", 0) == 0;
}

xmlParserInputPtr offline_loader(const char* url, const char* id, xmlParserCtxtPtr ctxt) {
    if (url != nullptr) {
        const std::string_view u(url);
        if (u == kXmlImport) {
            return xmlNewInputFromFile(ctxt, (g_xsd_dir + "/xml.xsd").c_str());
        }
        if (u == kXlinkImport) {
            return xmlNewInputFromFile(ctxt, (g_xsd_dir + "/xlink.xsd").c_str());
        }
        if (has_network_scheme(u)) {
            std::fprintf(stderr, "refused external resource %s (not fetched)\n", url);
            if (g_sink != nullptr) {
                g_sink->errors.push_back({0, "refused external resource " + std::string(u) + " (not fetched)"});
            }
            return nullptr;
        }
    }
    return g_default_loader != nullptr ? g_default_loader(url, id, ctxt) : nullptr;
}

std::string verdict_reason(const Sink& sink) {
    if (sink.errors.empty()) {
        return "line 0: not valid against the MusicXML 4.0 schema";
    }
    std::string reason = "line " + std::to_string(sink.errors.front().line) + ": " + sink.errors.front().message;
    if (sink.errors.size() > 1) {
        reason += " (+" + std::to_string(sink.errors.size() - 1) + " more)";
    }
    return reason;
}

int usage(const char* message) {
    std::fprintf(stderr, "mg_musicxml_xsd: %s\nusage: mg_musicxml_xsd --xsd <dir> <file> [<file>...]\n", message);
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> files;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--xsd") {
            if (i + 1 >= argc) {
                return usage("--xsd needs a directory");
            }
            g_xsd_dir = argv[++i];
        } else if (arg.size() > 1 && arg.front() == '-') {
            return usage(("unknown option " + std::string(arg)).c_str());
        } else {
            files.emplace_back(arg);
        }
    }
    if (g_xsd_dir.empty()) {
        return usage("missing --xsd <dir>");
    }
    if (files.empty()) {
        return usage("no MusicXML files given");
    }
    while (!g_xsd_dir.empty() && (g_xsd_dir.back() == '/' || g_xsd_dir.back() == '\\')) {
        g_xsd_dir.pop_back();
    }

    xmlInitParser();
    g_default_loader = xmlGetExternalEntityLoader();
    xmlSetExternalEntityLoader(offline_loader);

    Sink schema_sink;
    g_sink = &schema_sink;
    xmlSetStructuredErrorFunc(&schema_sink, collect);
    const std::string main_xsd = g_xsd_dir + "/musicxml.xsd";
    xmlSchemaParserCtxtPtr pctx = xmlSchemaNewParserCtxt(main_xsd.c_str());
    xmlSchemaPtr schema = nullptr;
    if (pctx != nullptr) {
        xmlSchemaSetParserStructuredErrors(pctx, collect, &schema_sink);
        schema = xmlSchemaParse(pctx);
        xmlSchemaFreeParserCtxt(pctx);
    }
    if (schema == nullptr) {
        std::fprintf(stderr, "mg_musicxml_xsd: schema %s unusable: %s\n", main_xsd.c_str(),
                     verdict_reason(schema_sink).c_str());
        xmlCleanupParser();
        return 1;
    }

    int bad = 0;
    for (const std::string& file : files) {
        Sink sink;
        g_sink = &sink;
        xmlSetStructuredErrorFunc(&sink, collect);
        bool valid = false;
        xmlDocPtr doc = xmlReadFile(file.c_str(), nullptr, XML_PARSE_NONET);
        if (doc != nullptr) {
            xmlSchemaValidCtxtPtr vctx = xmlSchemaNewValidCtxt(schema);
            if (vctx != nullptr) {
                xmlSchemaSetValidStructuredErrors(vctx, collect, &sink);
                const int rc = xmlSchemaValidateDoc(vctx, doc);
                valid = rc == 0 && sink.errors.empty();
                xmlSchemaFreeValidCtxt(vctx);
            } else {
                sink.errors.push_back({0, "could not create a schema validation context"});
            }
            xmlFreeDoc(doc);
        } else if (sink.errors.empty()) {
            sink.errors.push_back({0, "cannot read or parse the file"});
        }
        if (valid) {
            std::printf("VALID %s\n", file.c_str());
        } else {
            ++bad;
            std::printf("INVALID %s %s\n", file.c_str(), verdict_reason(sink).c_str());
        }
    }
    g_sink = nullptr;
    xmlSetStructuredErrorFunc(nullptr, nullptr);
    xmlSchemaFree(schema);
    xmlCleanupParser();
    std::fflush(stdout);
    return bad > 0 ? 1 : 0;
}
