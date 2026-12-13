#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include "globals.h"
#include "cli.h"
#include "paths.h"
#include "common/str.h"
#include "process.h"
#include "app/url_pipeline.h"
#include "app/rule_hit_log.h"
#include "app/url_opener.h"
#include "cmdline.h"
#include "app/discovery.h"
#include "app/setup.h"

#if PLATFORM_WINDOWS
#include "win32/os.h"
#include "common/win32/window.h"
#endif

//ui
#include "app/ui/config_app.h"
#include "app/ui/picker_app.h"
#include "app/ui/toast_app.h"

// globals.h
grey::common::config g_settings{APP_SHORT_NAME, "config.ini"};
bt::script_site g_script{bt::paths::scripts_file().string(), true};
bt::url_pipeline g_pipeline{g_settings};

using namespace std;
using namespace grey::common;

void open(bt::click_payload up, bool force_picker = false, bool no_toast = false) {
    g_pipeline.process(up);

    // decision whether to show picker or not
    bool show_picker{force_picker};
    string pick_reason;
    if(!show_picker) {
        if(g_settings.picker_always) {
            show_picker = true;
            pick_reason = "always";
        } else if(bt::ui::picker_app::is_hotkey_down()) {
            show_picker = true;
            pick_reason = "hotkey";
        } else if(g_settings.picker_on_conflict || g_settings.picker_on_no_rule) {
            auto matches = bt::browser::match(g_settings.browsers, up, g_settings.default_profile, g_script);
            if(g_settings.picker_on_conflict && matches.size() > 1) {
                show_picker = true;
                pick_reason = "conflict";
            } else if(g_settings.picker_on_no_rule && matches[0].rule.is_fallback) {
                show_picker = true;
                pick_reason = "no rule";
            }
        }
    }

    if(show_picker) {
        bt::ui::picker_app app{up.url};
        auto bi = app.run();
        if(bi) {
            up.url = bi.url;
            bt::url_opener::open(bi.decision, up);
            if(g_settings.log_rule_hits) {
                bt::rule_hit_log::i.write(up, bi.decision, "picker:" + pick_reason);
            }
        }
    } else {
        auto matches = bt::browser::match(g_settings.browsers, up, g_settings.default_profile, g_script);
        bt::browser_match_result& first_match = matches[0];
        first_match.rule.apply_to(up);
        bt::url_opener::open(first_match.bi, up);
        if(g_settings.log_rule_hits) {
            bt::rule_hit_log::i.write(up, first_match.bi, matches[0].rule.to_line());
        }

        if(g_settings.toast_on_open && !no_toast) {
            bt::ui::toast_app app{up, first_match.bi};
            app.run();
        }
    }
}

/**
 * @brief Populates the click source fields (window, process) the same way protocol invocations do.
 */
static void fill_source_info(bt::click_payload& up) {
#if PLATFORM_WINDOWS
    up.source_window_handle = grey::common::win32::window::get_foreground().get_handle();

    grey::common::win32::window win{up.source_window_handle};
    up.window_title = win.get_text();

    process proc{win.get_pid()};
    up.process_path = proc.get_module_filename();
    up.process_name = proc.get_name();
    up.process_description = proc.get_description();
#elif PLATFORM_LINUX
    process proc;
    auto parent = proc.get_parent();
    up.source_window_handle = nullptr;
    up.process_path = parent.get_module_filename();
    up.process_name = parent.get_name();
    up.process_description = parent.get_description();
#endif
}

/**
 * @brief Finds a browser profile by "id:profile" or "id.profile". A bare browser id selects its default profile.
 */
static shared_ptr<bt::browser_instance> find_profile_by_spec(const string& spec) {
    vector<string> candidates{spec};
    if(spec.find(':') == string::npos) {
        const size_t dot = spec.find('.');
        if(dot != string::npos) {
            candidates.push_back(spec.substr(0, dot) + ":" + spec.substr(dot + 1));
        }
    }

    for(const auto& b : g_settings.browsers) {
        for(const auto& p : b->instances) {
            for(const auto& candidate : candidates) {
                if(p->long_id() == candidate) return p;
            }
        }
    }

    // Bare browser id: use the browser's default profile, or the first one.
    for(const auto& b : g_settings.browsers) {
        if(b->id != spec) continue;
        for(const auto& p : b->instances) {
            if(p->is_default) return p;
        }
        if(!b->instances.empty()) return b->instances[0];
    }

    return nullptr;
}

static void open_url(const string& url, bool force_picker, bool no_toast) {
    bt::click_payload up{url};
    fill_source_info(up);
    open(up, force_picker, no_toast);
}

static int open_with_profile(const string& spec, const string& url) {
    if(g_settings.browsers.empty()) {
        cmdline console;
        cerr << "没有可用的浏览器配置。" << endl;
        return 3;
    }

    auto bi = find_profile_by_spec(spec);
    if(!bi) {
        cmdline console;
        cerr << "找不到浏览器/配置: " << spec << endl;
        return 3;
    }

    bt::click_payload up{url};
    fill_source_info(up);
    g_pipeline.process(up);
    bt::url_opener::open(bi, up);
    return 0;
}

static int run_action(const bt::cli::options& o) {

    // "bt.exe --portable" switches to portable mode and restarts so that the
    // global config objects are created against the new location.
    if(o.portable && !bt::paths::is_portable() &&
       o.act != bt::cli::action::help &&
       o.act != bt::cli::action::version &&
       o.act != bt::cli::action::invalid) {

        if(!bt::paths::create_portable_marker()) {
            cmdline console;
            cerr << "无法创建便携标记文件: "
                 << bt::paths::portable_marker().string() << endl;
            return 1;
        }

        const bool wait_for_exit =
            o.act == bt::cli::action::list ||
            o.act == bt::cli::action::get_default ||
            o.act == bt::cli::action::set_default;

        const int restart_result = bt::paths::restart_process(wait_for_exit);
        if(restart_result < 0) {
            cmdline console;
            cerr << "便携模式已启用，但自动重启失败，请手动重新运行。" << endl;
            return 1;
        }

        // The child has already done the work, so mirror its exit code.
        std::_Exit(restart_result);
    }

    switch(o.act) {
        case bt::cli::action::help: {
            cmdline console;
            cout << bt::cli::usage();
            return 0;
        }

        case bt::cli::action::version: {
            cmdline console;
            cout << APP_LONG_NAME << " " << APP_VERSION << endl;
            return 0;
        }

        case bt::cli::action::invalid: {
            cmdline console;
            cerr << o.error << endl << endl;
            cout << bt::cli::usage();
            return 2;
        }

        case bt::cli::action::config: {
            bt::ui::config_app app;
            app.run();
            return 0;
        }

        case bt::cli::action::list: {
            cmdline console{o.quiet};
            return console.exec("list");
        }

        case bt::cli::action::get_default: {
            cmdline console{o.quiet};
            return console.exec("get default");
        }

        case bt::cli::action::set_default: {
            cmdline console{o.quiet};
            return console.exec("set default " + o.browser);
        }

        case bt::cli::action::discover: {
            vector<shared_ptr<bt::browser>> fresh_browsers = bt::discovery::discover_all_browsers();
            fresh_browsers = bt::browser::merge(fresh_browsers, g_settings.browsers);
            g_settings.browsers = fresh_browsers;
            g_settings.commit();
            return 0;
        }

        case bt::cli::action::reg: {
#if PLATFORM_WINDOWS
            // Silent: only writes HKCU registry values, never shows a window.
            bt::setup::register_as_browser_and_custom_protocol();

            string error_message;
            const bool installed = bt::setup::is_installed_as_browser(APP_LONG_NAME, error_message);

            // Do not create a console here: background registration should stay silent.
            cmdline console{o.quiet, false};
            if(installed) {
                cout << "已注册为系统浏览器: " << APP_LONG_NAME << endl;
                cout << "请在 Windows 设置的“默认应用”中将其选为默认浏览器。" << endl;
                return 0;
            }

            cerr << "注册失败: " << error_message << endl;
            return 1;
#else
            cmdline console{o.quiet, false};
            cerr << "注册为系统浏览器仅在 Windows 上可用。" << endl;
            return 1;
#endif
        }

        case bt::cli::action::browser:
            return open_with_profile(o.browser, o.url);

        case bt::cli::action::pick:
            open_url(o.url, true, o.no_toast);
            return 0;

        case bt::cli::action::open:
            open_url(o.url, false, o.no_toast);
            return 0;
    }

    return 2;
}

#if PLATFORM_WINDOWS

int wmain(int argc, wchar_t* argv[], wchar_t* envp[]) {
    vector<string> args;
    for(int i = 1; i < argc; i++) {
        args.push_back(str::to_str(wstring(argv[i])));
    }

    return run_action(bt::cli::parse(args));
}

#else

int main(int argc, char* argv[]) {
    vector<string> args;
    for(int i = 1; i < argc; i++) {
        args.push_back(string(argv[i]));
    }

    return run_action(bt::cli::parse(args));
}

#endif
