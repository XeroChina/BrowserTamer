#include "cmdline.h"
#include <cstdio>
#include <iostream>
#include "globals.h"

#if PLATFORM_WINDOWS
#include <Windows.h>
#endif

using namespace std;

cmdline::cmdline(bool quiet, bool attach) : quiet{quiet} {
#if PLATFORM_WINDOWS
    // When stdout is redirected to a file or pipe, keep it as is. Only attach to a
    // console if the process does not have a usable standard output handle.
    HANDLE out = ::GetStdHandle(STD_OUTPUT_HANDLE);
    if(attach && (out == nullptr || out == INVALID_HANDLE_VALUE)) {
        if(::AttachConsole(ATTACH_PARENT_PROCESS) || ::AllocConsole()) {
            freopen("CONIN$", "r", stdin);
            freopen("CONOUT$", "w", stdout);
            freopen("CONOUT$", "w", stderr);
            cout.clear();
            cerr.clear();
        }
    }

    // Messages are UTF-8, both on a console and in redirected files.
    out = ::GetStdHandle(STD_OUTPUT_HANDLE);
    if(out != nullptr && out != INVALID_HANDLE_VALUE) {
        ::SetConsoleOutputCP(CP_UTF8);
    }
#endif
}

void cmdline::info(const std::string& message) {
    if(!quiet) cout << message << endl;
}

int cmdline::exec(const std::string& command) {
    // browser-related queries
    if(command == "list") return exec_list();
    if(command == "get default") return exec_get_default();
    if(command.starts_with("set default ")) return exec_set_default(command.substr(12));

    cerr << "Unknown command: " << command << endl;
    return 2;
}

int cmdline::exec_list() {
    // list all browsers and profiles
    if(g_settings.browsers.empty()) {
        cout << "no browsers configured" << endl;
        return 1;
    }

    cout << "browsers: " << g_settings.browsers.size() << endl << endl;

    for(const auto& b : g_settings.browsers) {
        cout << b->id << endl;
        cout << "  name:             " << b->name << endl;
        cout << "  cmd:              " << b->open_cmd << endl;
        cout << "  autodiscovered:   " << (b->is_autodiscovered ? "yes" : "no") << endl;
        cout << "  hidden:           " << (b->is_hidden ? "yes" : "no") << endl;
        if(b->is_autodiscovered || b->engine == bt::browser_engine::chromium || b->engine == bt::browser_engine::gecko) {
            cout << "  features: ";
            if(b->is_autodiscovered) {
                cout << "autodiscovered ";
            }
            if(b->engine == bt::browser_engine::chromium) {
                cout << "chromium ";
            }
            if(b->engine == bt::browser_engine::gecko) {
                cout << "gecko ";
            }
            cout << endl;
        }
        if(!b->icon_path.empty()) {
            cout << "  icon:     " << b->icon_path << endl;
        }

        cout << "  profiles: " << b->instances.size() << endl;
        for(const auto& p : b->instances) {
            cout << "    > id:        " << p->id << endl;
            cout << "      name:      " << p->name << endl;
            if(!p->launch_arg.empty()) {
                cout << "      args:      " << p->launch_arg << endl;
            }
            if(!p->user_arg.empty()) {
                cout << "      uargs:     " << p->user_arg << endl;
            }
            cout << "      hidden:    " << (p->is_hidden ? "yes" : "no") << endl;
            if(!p->icon_path.empty()) {
                cout << "      icon:      " << p->icon_path << endl;
            }
            if(!p->user_icon_path.empty()) {
                cout << "      uicon:     " << p->user_icon_path << endl;
            }
            cout << "      incognito: " << (p->is_incognito ? "yes" : "no") << endl;
        }

        cout << endl;
    }

    return 0;
}

int cmdline::exec_get_default() {
    if(g_settings.browsers.empty()) {
        cout << "no browsers configured" << endl;
        return 1;
    }

    auto def = bt::browser::get_default(g_settings.browsers, g_settings.default_profile);

    cout << def->b->id << "." << def->id << endl;

    return 0;
}

int cmdline::exec_set_default(const std::string& spec) {
    // Accept both "browser_id:profile_id" (long id) and "browser_id.profile_id".
    string browser_id;
    string profile_id;

    string t = spec;
    size_t sep = t.find(':');
    if(sep == string::npos) sep = t.find('.');
    if(sep != string::npos) {
        browser_id = t.substr(0, sep);
        profile_id = t.substr(sep + 1);
    } else {
        browser_id = t;
    }

    info("setting default browser to " + browser_id + "." + profile_id);

    for(const auto& b : g_settings.browsers) {
        if(b->id != browser_id) continue;

        info("found browser: " + b->name);

        if(profile_id.empty()) {
            if(b->instances.empty()) break;

            shared_ptr<bt::browser_instance> target;
            for(const auto& p : b->instances) {
                if(p->is_default) {
                    target = p;
                    break;
                }
            }
            if(!target) target = b->instances[0];

            g_settings.default_profile = target->long_id();
            g_settings.commit();
            info("default profile set and saved.");
            return 0;
        }

        for(const auto& p : b->instances) {
            if(p->id == profile_id) {
                info("found profile: " + p->name);
                g_settings.default_profile = p->long_id();
                g_settings.commit();
                info("default profile set and saved.");
                return 0;
            }
        }
    }

    info("browser or profile not found");
    return 1;
}
