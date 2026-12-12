#include "paths.h"
#include "globals.h"
#include "fss.h"
#include "str.h"
#include "platform.h"
#include <fstream>
#include <vector>

#if PLATFORM_WINDOWS
#include <Windows.h>
#endif

namespace fs = std::filesystem;
using namespace grey::common;

namespace bt::paths {

    fs::path app_dir() {
        return fs::path{fss::get_current_dir()};
    }

    fs::path portable_marker() {
        return app_dir() / PortableMarkerName;
    }

    bool is_portable() {
        std::error_code ec;
        return fs::exists(portable_marker(), ec);
    }

    bool create_portable_marker() {
        std::error_code ec;
        if(fs::exists(portable_marker(), ec)) return true;

        std::ofstream marker{portable_marker()};
        return marker.is_open();
    }

    fs::path data_dir() {
        const fs::path dir = is_portable()
            ? app_dir()
            : fs::path{fss::get_config_dir(APP_SHORT_NAME)};

        // The rule hit log is a global object and may be constructed before the
        // config handler creates its directory, so make sure it exists here.
        std::error_code ec;
        fs::create_directories(dir, ec);

        return dir;
    }

    fs::path scripts_file() {
        return data_dir() / "scripts.lua";
    }

    fs::path hit_log_file() {
        return data_dir() / "hit_log.csv";
    }

    int restart_process(bool wait_for_exit) {
#if PLATFORM_WINDOWS
        const std::wstring exe = str::to_wstr(fss::get_current_exec_path());
        std::wstring command_line = ::GetCommandLineW();

        // CreateProcessW may modify the command line buffer, so use a writable copy.
        std::vector<wchar_t> buffer(command_line.begin(), command_line.end());
        buffer.push_back(L'\0');

        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};

        // Inherit standard handles so that "bt --portable --list > out.txt" keeps
        // writing to the redirected file in the child process.
        const BOOL ok = ::CreateProcessW(
            exe.c_str(),
            buffer.data(),
            nullptr,
            nullptr,
            TRUE,
            0,
            nullptr,
            nullptr,
            &si,
            &pi);

        if(!ok) return -1;

        DWORD exit_code = 0;
        if(wait_for_exit) {
            ::WaitForSingleObject(pi.hProcess, INFINITE);
            ::GetExitCodeProcess(pi.hProcess, &exit_code);
        }

        ::CloseHandle(pi.hThread);
        ::CloseHandle(pi.hProcess);

        return static_cast<int>(exit_code);
#else
        return -1;
#endif
    }
}
