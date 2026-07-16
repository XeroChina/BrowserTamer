#pragma once
#include <string>

namespace bt {
    /**
     * @brief Central safety gate for URLs that are about to be handed to a browser process.
     *
     * Browser Tamer launches browsers via CreateProcess with the URL embedded in the
     * command line. A hostile URL can therefore inject extra command-line switches
     * (e.g. Chromium's --gpu-launcher / --renderer-cmd-prefix, which lead to arbitrary
     * code execution) simply by containing a space, or break out of surrounding quotes
     * by containing a double-quote character.
     *
     * This gate is the last line of defence before launch and rejects anything that
     * could be used for argument injection. It is pure string logic and cross-platform.
     */
    class url_guard {
    public:
        /**
         * @brief Decide whether a URL is safe to pass to a browser command line.
         * @param url the (already pipeline-processed) URL.
         * @param reject_reason set to a human-readable reason when the result is false.
         * @return true if the URL can be launched safely, false otherwise.
         */
        static bool is_safe_to_launch(const std::string& url, std::string& reject_reason);
    };
}
