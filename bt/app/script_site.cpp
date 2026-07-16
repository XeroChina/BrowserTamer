#include "script_site.h"
#include <fstream>
#include <regex>

using namespace std;

namespace bt {

    script_site::script_site(const string& path_or_code, bool is_path) :
        path_or_code{path_or_code}, is_path{is_path} {
        reload();
    }

    script_site::~script_site() {
        if(L) {
            lua_close(L);
        }
    }

    static int lua_print(lua_State* L) {
        // Get the script_site instance from the Lua registry
        script_site* instance = static_cast<script_site*>(lua_touserdata(L, lua_upvalueindex(1)));

        // Get the number of arguments
        int nargs = lua_gettop(L);

        // Collect all arguments into a single string
        std::string output;
        for(int i = 1; i <= nargs; ++i) {
            if(lua_isstring(L, i)) {
                output += lua_tostring(L, i);
            } else if(lua_isboolean(L, i)) {
                output += lua_toboolean(L, i) ? "true" : "false";
            } else if(lua_isnumber(L, i)) {
                output += to_string(lua_tonumber(L, i));
            } else if(lua_isnil(L, i)) {
                output += "nil";
            } else if(lua_isnone(L, i)) {
                output += "<none>";
            } else {
                output += "<?>";
            }

            if(i < nargs) {
                output += "\t";
            }
        }

        // Call the member function
        instance->handle_lua_print(output);

        return 0; // Number of return values
    }


    // Browser Tamer scripts exist to do one thing: given a URL / window title /
    // process name, decide a match (rule_*) or rewrite the URL (ppl_*). That is
    // pure string computation - it never needs to touch files, processes or
    // modules. The blanket luaL_openlibs() however exposes os.execute, io.* and
    // require, which would turn any rule or pipeline script (run on every URL
    // match) into arbitrary code execution. So we open only the computational
    // libraries and neuter the few remaining escape hatches.
    static void open_safe_libs(lua_State* L) {
        // Fully safe standard libraries: no host access of any kind.
        // Library names are given as string literals (stable across Lua 5.x)
        // rather than the LUA_*LIBNAME macros, which vary by version.
        static const luaL_Reg safe_libs[] = {
            {"_G",     luaopen_base},
            {"table",  luaopen_table},
            {"string", luaopen_string},
            {"math",   luaopen_math},
            {nullptr, nullptr}
        };

        for(const luaL_Reg* lib = safe_libs; lib->func; lib++) {
            luaL_requiref(L, lib->name, lib->func, 1);
            lua_pop(L, 1);  // remove the library table left on the stack
        }

        // The os library is opened but stripped down: time/date helpers are kept
        // so time-based routing (e.g. "work browser during office hours") still
        // works, while everything that can run a command, touch the filesystem,
        // read the environment or kill the process is removed.
        luaL_requiref(L, "os", luaopen_os, 1);
        static const char* os_blocklist[] = {
            "execute", "remove", "rename", "exit", "getenv", "tmpname", "setlocale", nullptr
        };
        for(const char** name = os_blocklist; *name; name++) {
            lua_pushnil(L);
            lua_setfield(L, -2, *name);  // os.<name> = nil
        }
        lua_pop(L, 1);  // remove the os table left on the stack
        // Note: io, package/require and debug are deliberately NOT opened.

        // The base library still exposes primitives that can compile and run a
        // string or file as code. Remove them so a script cannot re-enter a more
        // privileged state (e.g. load("os.execute('...')") reaching a fresh os).
        static const char* base_blocklist[] = {
            "dofile", "loadfile", "load", "loadstring", "require", nullptr
        };
        for(const char** name = base_blocklist; *name; name++) {
            lua_pushnil(L);
            lua_setglobal(L, *name);
        }
    }

    void script_site::reload() {
        error.clear();
        print_buffer.clear();

        // reinintialise interpreter
        if(L) {
            lua_close(L);
            L = nullptr;
        }

        L = luaL_newstate();
        open_safe_libs(L);

        // Register the custom print function
        lua_pushlightuserdata(L, this);
        lua_pushcclosure(L, lua_print, 1);
        lua_setglobal(L, "print");

        // load code into string
        {
            if(is_path) {
                ifstream fs(path_or_code);
                if(fs.is_open()) {
                    code = string(istreambuf_iterator<char>(fs), istreambuf_iterator<char>());
                }
            } else {
                code = path_or_code;
            }
        }

        discover_function_names();

        // load code into interpreter
        if(luaL_loadstring(L, code.c_str()) || lua_pcall(L, 0, 0, 0)) {
            error = lua_tostring(L, -1);
            // pop error message from the stack
            lua_pop(L, 1);
            return;
        }
    }

    void script_site::set_code(const std::string& code) {
        // save code to file
        {
            if(is_path) {
                ofstream fs(path_or_code);
                if(fs.is_open()) {
                    fs << code;
                }
            }
        }

        reload();
    }

    bool script_site::call_rule(const click_payload& up, const string& function_name) {

        // set global table "p" with 3 members: url, window_title, process_name
        lua_push(up);

        // call function
        lua_getglobal(L, function_name.c_str());
        if(lua_pcall(L, 0, 1, 0)) {
            // get error message from the stack
            error = lua_tostring(L, -1);
            lua_pop(L, 1);
            return false;
        }

        // read return value
        bool r = lua_toboolean(L, -1);
        lua_pop(L, 1);

        // read back "url" from global table "p" (in case it's changed)
        //lua_getglobal(L, "p");
        //lua_getfield(L, -1, "url");
        //up.match_url = lua_tostring(L, -1);
        //lua_pop(L, 1);

        return r;
    }

    std::string script_site::call_ppl(const click_payload& up, const std::string& function_name) {
        lua_push(up);

        // call function
        lua_getglobal(L, function_name.c_str());
        if(lua_pcall(L, 0, 1, 0)) {
            // get error message from the stack
            error = lua_tostring(L, -1);
            lua_pop(L, 1);
            return up.url;
        }

        // check if function call returned any values
        if(lua_isnil(L, -1)) {
            lua_pop(L, 1);
            return up.url;
        }

        // read return value
        string r = lua_tostring(L, -1);
        lua_pop(L, 1);
        return r;
    }

    void script_site::handle_lua_print(const std::string& msg) {
        print_buffer += msg + "\n";
        if(on_print) {
            on_print(msg);
        }
    }

    void script_site::lua_push(const click_payload& up) {
        // set global table "p" with 3 members: url, window_title, process_name
        lua_newtable(L);
        lua_pushstring(L, up.url.c_str());
        lua_setfield(L, -2, "url");
        lua_pushstring(L, up.window_title.c_str());
        lua_setfield(L, -2, "wt");
        lua_pushstring(L, up.process_name.c_str());
        lua_setfield(L, -2, "pn");
        lua_setglobal(L, "p");
    }

    void script_site::discover_function_names() {
        all_function_names.clear();
        bt_function_names.clear();
        ppl_function_names.clear();
        rule_function_names.clear();

        // use regex to list function names
        regex re{ R"(function\s+(\w+))" };
        sregex_iterator it{ code.begin(), code.end(), re };
        sregex_iterator end;
        for (; it != end; ++it) {
            string n = it->str(1);
            bool is_rule = n.starts_with(LuaRulePrefix);
            bool is_pipeline = n.starts_with(LuaPipelinePrefix);

            all_function_names.push_back(n);
            if (is_rule || is_pipeline) bt_function_names.push_back(n);
            if (is_pipeline) ppl_function_names.push_back(n);
            if (is_rule) rule_function_names.push_back(n);
        }
    }
}