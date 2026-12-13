#include "cli.h"
#include "globals.h"

namespace bt::cli {

    namespace {

        bool is_switch(const std::string& s) {
            return s.size() > 1 && s[0] == '-';
        }

        void fail(options& o, const std::string& message) {
            o.act = action::invalid;
            o.error = message;
        }

        void set_action(options& o, action a) {
            if(o.act != action::open && o.act != a) {
                fail(o, "只能指定一个操作（例如 --pick 和 --browser 不能同时使用）");
                return;
            }
            o.act = a;
        }

        std::string join(const std::vector<std::string>& items) {
            std::string r;
            for(const auto& item : items) {
                if(!r.empty()) r += ' ';
                r += item;
            }
            return r;
        }
    }

    options parse(const std::vector<std::string>& args) {
        options o;
        std::vector<std::string> positional;
        bool switches_done = false;

        for(size_t i = 0; i < args.size(); ++i) {
            const std::string& arg = args[i];

            if(!switches_done && arg == "--") {
                switches_done = true;
                continue;
            }

            // Support --option=value as well as --option value.
            std::string name = arg;
            std::string inline_value;
            bool has_inline_value = false;
            if(!switches_done && arg.size() > 2 && arg[0] == '-') {
                const size_t eq = arg.find('=');
                if(eq != std::string::npos) {
                    name = arg.substr(0, eq);
                    inline_value = arg.substr(eq + 1);
                    has_inline_value = true;
                }
            }

            if(!switches_done) {
                if(name == "-h" || name == "--help" || name == "/?") { set_action(o, action::help); continue; }
                if(name == "-v" || name == "--version") { set_action(o, action::version); continue; }
                if(name == "-c" || name == "--config") { set_action(o, action::config); continue; }
                if(name == "-p" || name == "--pick") { set_action(o, action::pick); continue; }
                if(name == "-d" || name == "--discover") { set_action(o, action::discover); continue; }
                if(name == "--register") { set_action(o, action::reg); continue; }
                if(name == "--list") { set_action(o, action::list); continue; }
                if(name == "--get-default") { set_action(o, action::get_default); continue; }
                if(name == "--no-toast") { o.no_toast = true; continue; }
                if(name == "-q" || name == "--quiet") { o.quiet = true; continue; }
                if(name == "--portable") { o.portable = true; continue; }

                if(name == "-b" || name == "--browser") {
                    std::string value = inline_value;
                    if(!has_inline_value) {
                        if(i + 1 >= args.size()) {
                            fail(o, "--browser 需要 <id[:.]profile> 参数");
                            return o;
                        }
                        value = args[++i];
                    }
                    set_action(o, action::browser);
                    o.browser = value;
                    continue;
                }

                if(name == "--set-default") {
                    std::string value = inline_value;
                    if(!has_inline_value) {
                        if(i + 1 >= args.size()) {
                            fail(o, "--set-default 需要 <id[:.]profile> 参数");
                            return o;
                        }
                        value = args[++i];
                    }
                    set_action(o, action::set_default);
                    o.browser = value;
                    continue;
                }

                if(is_switch(arg)) {
                    fail(o, "未知参数: " + arg);
                    return o;
                }
            }

            positional.push_back(arg);
        }

        // Legacy word commands are only recognised when no action switch was given.
        if(o.act == action::open && !positional.empty() && positional[0][0] != '-') {
            const std::string command = positional[0];

            if(command == "pick") {
                set_action(o, action::pick);
                positional.erase(positional.begin());
            } else if(command == "discover") {
                set_action(o, action::discover);
                positional.erase(positional.begin());
            } else if(command == "browser") {
                if(positional.size() < 2) {
                    fail(o, "用法: browser list | browser get default | browser set default <id>.<profile>");
                    return o;
                }

                const std::string sub = positional[1];
                if(sub == "list") {
                    set_action(o, action::list);
                    positional.clear();
                } else if(sub == "get" && positional.size() >= 3 && positional[2] == "default") {
                    set_action(o, action::get_default);
                    positional.clear();
                } else if(sub == "set" && positional.size() >= 4 && positional[2] == "default") {
                    set_action(o, action::set_default);
                    o.browser = positional[3];
                    positional.clear();
                } else {
                    fail(o, "未知的 browser 子命令");
                    return o;
                }
            }
        }

        if(o.act == action::invalid) return o;

        o.url = join(positional);

        if(o.act == action::open && o.url.empty()) {
            // No arguments at all means "show the configuration UI", as before.
            o.act = action::config;
        }

        if(o.act == action::pick || o.act == action::browser) {
            if(o.url.empty()) {
                fail(o, o.act == action::pick ? "--pick 需要 URL" : "--browser 需要 URL");
            }
        } else if(o.act == action::set_default) {
            if(o.browser.empty()) fail(o, "--set-default 需要 <id[:.]profile> 参数");
        } else if(o.act == action::config || o.act == action::list ||
                  o.act == action::get_default || o.act == action::discover ||
                  o.act == action::reg) {
            if(!o.url.empty()) fail(o, "该操作不接受额外的位置参数: " + o.url);
        }

        return o;
    }

    std::string usage() {
        return std::string{APP_LONG_NAME} + " " + APP_VERSION + R"(
用法:
  bt.exe [选项] [url]
  bt.exe pick <url>
  bt.exe browser list | get default | set default <id>.<profile>
  bt.exe discover

选项:
  -h, --help                     显示帮助
  -v, --version                  显示版本
  -p, --pick                     强制弹出浏览器选择器
  -b, --browser <id[:.]profile>  使用指定浏览器/配置打开
  -c, --config                   打开配置界面
      --register                 注册为系统浏览器（静默，仅写注册表）
      --list                     列出浏览器和配置
      --get-default              显示默认浏览器
      --set-default <id[:.]profile>  设置默认浏览器
  -d, --discover                 重新发现浏览器
      --portable                 启用便携模式（在 bt.exe 旁创建 .portable）
      --no-toast                 本次不显示打开提示
  -q, --quiet                    不输出过程信息
      --                         其后的参数一律视为 URL

id 和 profile 之间可以用 : 或 . 分隔；只给 id 时使用该浏览器的默认配置。

退出码: 0 成功, 1 运行失败, 2 参数错误, 3 找不到浏览器/配置
)";
    }
}
