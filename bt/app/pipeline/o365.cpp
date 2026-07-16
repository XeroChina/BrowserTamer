#include "o365.h"
#include "common/url.h"
#include "common/str.h"
#include "../url_guard.h"

using namespace std;
using namespace grey::common;

namespace bt::pipeline {
    void o365::process(click_payload& up) {
        url u{up.url};

        if(u.host.ends_with(".safelinks.protection.outlook.com") ||
            u.host == "statics.teams.cdn.office.net") {
            for(const auto& p : u.parameters) {
                if(p.first == "url") {
                    string decoded = str::url_decode(p.second);

                    // The wrapped url= parameter is attacker-influenceable (anyone
                    // can craft a safelinks-looking URL). Only unwrap to it if the
                    // decoded target is itself a safe web URL; otherwise leave the
                    // original URL for the downstream launch gate to handle.
                    string reject_reason;
                    if(url_guard::is_safe_to_launch(decoded, reject_reason)) {
                        up.url = decoded;
                    }
                }
            }
        }
    }
}