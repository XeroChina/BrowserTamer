#pragma once
#include <filesystem>

namespace bt::paths {

    /**
     * @brief Directory where bt.exe lives. Portable data is stored here.
     */
    std::filesystem::path app_dir();

    /**
     * @brief Path to the .portable marker file.
     */
    std::filesystem::path portable_marker();

    /**
     * @brief True when the .portable marker exists next to bt.exe.
     *
     * This must stay in sync with grey's config_handler, which uses the same rule.
     * Do not read argv here: global config objects are constructed before main().
     */
    bool is_portable();

    /**
     * @brief Creates an empty .portable marker. Returns true if it already exists or was created.
     */
    bool create_portable_marker();

    /**
     * @brief Directory for configuration and log files.
     *
     * Portable mode: directory of bt.exe.
     * Otherwise: %LOCALAPPDATA%\bt on Windows.
     */
    std::filesystem::path data_dir();

    std::filesystem::path scripts_file();
    std::filesystem::path hit_log_file();

    /**
     * @brief Starts another copy of this process with the same command line.
     * @param wait_for_exit wait for the child to finish (used by console commands so output
     *        is complete before the shell prompt returns)
     * @return 0 on success, the child's exit code when it was waited for, -1 on failure
     */
    int restart_process(bool wait_for_exit = false);
}
