#include "analysis/processing_algorithm.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace yodau::core {

bool processing_algorithm_registry::register_algorithm(entry entry_value) {
    entry_value.algorithm_id
        = normalized_algorithm_id(entry_value.algorithm_id);
    if (entry_value.algorithm_id.empty() || !entry_value.create) {
        return false;
    }
    if (entries_.contains(entry_value.algorithm_id)) {
        return false;
    }

    entries_.emplace(entry_value.algorithm_id, std::move(entry_value));
    return true;
}

bool processing_algorithm_registry::contains(
    const std::string& algorithm_id
) const {
    return entries_.contains(normalized_algorithm_id(algorithm_id));
}

std::optional<processing_algorithm_registry::entry>
processing_algorithm_registry::find(const std::string& algorithm_id) const {
    const auto it = entries_.find(normalized_algorithm_id(algorithm_id));
    return it == entries_.end() ? std::nullopt
                                : std::optional<entry>(it->second);
}

std::unique_ptr<processing_algorithm>
processing_algorithm_registry::create(const std::string& algorithm_id) const {
    const auto entry_value = find(algorithm_id);
    return entry_value.has_value() ? entry_value->create() : nullptr;
}

std::vector<std::string> processing_algorithm_registry::algorithm_ids() const {
    std::vector<std::string> ids;
    ids.reserve(entries_.size());
    for (const auto& [algorithm_id, entry_value] : entries_) {
        (void)entry_value;
        ids.push_back(algorithm_id);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::string
processing_algorithm_registry::normalized_algorithm_id(std::string_view text) {
    std::string normalized;
    normalized.reserve(text.size());

    for (const char ch : text) {
        if (std::isspace(static_cast<unsigned char>(ch)) || ch == '-') {
            if (normalized.empty() || normalized.back() == '_') {
                continue;
            }
            normalized.push_back('_');
            continue;
        }

        normalized.push_back(
            static_cast<char>(std::tolower(static_cast<unsigned char>(ch)))
        );
    }

    while (!normalized.empty() && normalized.back() == '_') {
        normalized.pop_back();
    }

    return normalized;
}

processing_metric
make_processing_metric(std::string name, const double value, std::string unit) {
    return processing_metric {
        .name = std::move(name),
        .value = value,
        .unit = std::move(unit),
    };
}

void add_processing_metric(
    processing_result& result, std::string name, const double value,
    std::string unit
) {
    result.metrics.push_back(
        make_processing_metric(std::move(name), value, std::move(unit))
    );
}

processing_diagnostic
make_processing_diagnostic(std::string key, std::string value) {
    return processing_diagnostic {
        .key = std::move(key),
        .value = std::move(value),
    };
}

void add_processing_diagnostic(
    processing_result& result, std::string key, std::string value
) {
    result.diagnostics.push_back(
        make_processing_diagnostic(std::move(key), std::move(value))
    );
}

void add_algorithm_diagnostics(
    processing_result& result, const processing_algorithm& algorithm
) {
    add_processing_diagnostic(result, "algorithm", algorithm.algorithm_id());
    add_processing_diagnostic(result, "display_name", algorithm.display_name());
}

void add_prefixed_processing_metrics(
    processing_result& result, std::vector<processing_metric> metrics,
    const std::string_view prefix
) {
    for (auto& metric : metrics) {
        metric.name = std::string(prefix) + metric.name;
        result.metrics.push_back(std::move(metric));
    }
}

} // namespace yodau::core
