#include "url_guard.h"
#include <array>
#include <cctype>
#include "common/url.h"
#include "common/str.h"

using namespace std;
using namespace grey::common;

namespace bt {

    // Schemes we are willing to hand to a browser. Everything else (javascript:,
    // file:, vbscript:, data:, custom app protocols, ...) is rejected because it
    // either enables local code/file access or is not a navigable web resource.
    static const array<string, 5> AllowedSchemes = {
        "http",
        "https",
        "ftp",
        "ftps",
        "mailto",
    };

    static string extract_scheme(const string& url) {
        // scheme = leading run of [a-zA-Z][a-zA-Z0-9+.-]* terminated by ':'
        // (per RFC 3986). We do our own parse instead of relying on url{} because
        // schemeless / "://"-less inputs must be handled explicitly.
        if(url.empty() || !isalpha(static_cast<unsigned char>(url[0]))) return "";

        size_t i = 0;
        for(; i < url.size(); ++i) {
            char c = url[i];
            if(c == ':') break;
            bool ok = isalnum(static_cast<unsigned char>(c)) || c == '+' || c == '.' || c == '-';
            if(!ok) return "";  // hit a non-scheme char before ':' => no scheme
        }

        if(i == 0 || i >= url.size()) return "";  // no ':' found
        string scheme = url.substr(0, i);
        str::lower(scheme);
        return scheme;
    }

    bool url_guard::is_safe_to_launch(const std::string& url, std::string& reject_reason) {
        reject_reason.clear();

        if(url.empty()) {
            reject_reason = "URL is empty";
            return false;
        }

        // 1) Reject raw whitespace and control characters. In a well-formed URL a
        //    space is encoded as %20; a literal space, tab, CR or LF here is what
        //    lets an attacker append a second command-line argument to the browser.
        for(unsigned char c : url) {
            if(c == ' ' || c == '\t' || c == '\r' || c == '\n' || c < 0x20 || c == 0x7f) {
                reject_reason = "URL contains raw whitespace or control characters";
                return false;
            }
        }

        // 2) Reject double-quotes. The URL is placed inside a "..." quoted argument
        //    on the command line; an embedded quote would close it and let the rest
        //    be parsed as separate arguments.
        if(url.find('"') != string::npos) {
            reject_reason = "URL contains a double-quote character";
            return false;
        }

        // 3) Scheme allow-list. This blocks javascript:, file:, data:, and any
        //    non-web custom protocol from ever reaching a browser command line.
        string scheme = extract_scheme(url);
        if(scheme.empty()) {
            reject_reason = "URL has no recognisable scheme";
            return false;
        }

        for(const auto& allowed : AllowedSchemes) {
            if(scheme == allowed) return true;
        }

        reject_reason = "URL scheme '" + scheme + "' is not allowed";
        return false;
    }
}
