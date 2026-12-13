#pragma once
#include <string>
#include <vector>

namespace bt::cli {

    /**
     * @brief What the process should do. Parsed from the command line before any window is shown.
     */
    enum class action {
        open,           // open a URL using the configured rules
        pick,           // force the picker
        browser,        // open with a specific browser/profile
        config,         // show the configuration UI
        list,           // list browsers and profiles
        get_default,    // print the default browser/profile
        set_default,    // set the default browser/profile
        discover,       // rediscover browsers
        reg,            // register as the system browser (HKCU, no UI)
        help,
        version,
        invalid
    };

    struct options {
        action act{action::open};
        std::string url;        // positional arguments, joined with spaces
        std::string browser;    // id[:.]profile for --browser / --set-default
        bool no_toast{false};
        bool quiet{false};
        bool portable{false};
        std::string error;      // only set when act == invalid
    };

    /**
     * @brief Parses command line arguments (without argv[0]).
     *
     * Supported forms:
     *   bt.exe <url>
     *   bt.exe --pick <url>
     *   bt.exe --browser chrome:Default <url>
     *   bt.exe --set-default chrome:Default
     *   bt.exe --list | --get-default | --config | --discover
     *   bt.exe --portable [action]
     *
     * Legacy forms are kept: pick <url>, browser list, browser get default,
     * browser set default <id>.<profile>, discover.
     */
    options parse(const std::vector<std::string>& args);

    std::string usage();
}
