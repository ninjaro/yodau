#ifndef YODAU_CORE_CLI_CLI_LOG_HPP
#define YODAU_CORE_CLI_CLI_LOG_HPP

#include <chrono>
#include <ctime>
#include <optional>
#include <string>
#include <string_view>

namespace yodau::core {

enum class cli_log_scope { command, event };
enum class cli_log_severity { debug, info, warning, error };
enum class cli_log_mode { release, debug };

/// One command or event together with the fields used for display and filtering.
struct cli_log_entry {
    std::chrono::system_clock::time_point timestamp {};
    cli_log_scope scope { cli_log_scope::command };
    cli_log_severity severity { cli_log_severity::info };
    std::string subsystem;
    std::string stream_name;
    std::string line_name;
    std::string algorithm_id;
    std::string event_type;
    std::string message;
    std::string detail;
};

/// All supplied fields must match. An empty string leaves that field unrestricted.
struct cli_log_filter {
    std::optional<cli_log_severity> severity;
    std::string stream_name;
    std::string line_name;
    std::string algorithm_id;
    std::string event_type;
    std::string subsystem;
};

std::string cli_log_scope_name(const cli_log_scope scope);

std::string cli_log_severity_name(const cli_log_severity severity);

std::string cli_log_mode_name(const cli_log_mode mode);

std::optional<cli_log_severity>
cli_log_severity_from_string(std::string_view text);

std::optional<cli_log_mode> cli_log_mode_from_string(std::string_view text);

std::tm
cli_log_local_time(const std::chrono::system_clock::time_point timestamp);

std::string
format_cli_timestamp(const std::chrono::system_clock::time_point timestamp);

std::string format_cli_timestamp_debug(
    const std::chrono::system_clock::time_point timestamp
);

bool cli_log_entry_visible(const cli_log_mode mode, const cli_log_entry& entry);

/// Applies mode visibility before testing the requested fields.
bool cli_log_entry_matches(
    const cli_log_mode mode, const cli_log_entry& entry,
    const cli_log_filter& filter
);

std::string
format_cli_log_entry(const cli_log_mode mode, const cli_log_entry& entry);

} // namespace yodau::core

#endif // YODAU_CORE_CLI_CLI_LOG_HPP
