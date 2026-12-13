#pragma once
#include <string>

class cmdline {
public:
    /**
     * @param quiet suppress progress messages
     * @param attach when false, never create/attach a console (used by background commands)
     */
    explicit cmdline(bool quiet = false, bool attach = true);

    /**
     * @brief Executes a console command: "list", "get default" or "set default <id[:.]profile>".
     * @return process exit code
     */
    int exec(const std::string& command);

private:
    int exec_list();
    int exec_get_default();
    int exec_set_default(const std::string& spec);

    void info(const std::string& message);

    bool quiet{false};
};
