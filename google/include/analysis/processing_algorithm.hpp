#ifndef YODAU_CORE_ANALYSIS_PROCESSING_ALGORITHM_HPP
#define YODAU_CORE_ANALYSIS_PROCESSING_ALGORITHM_HPP

#include "concurrency/stoppable_thread.hpp"
#include "streams/event.hpp"
#include "streams/frame.hpp"
#include "streams/stream.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace yodau::core {

/// Numeric observation from one processing result. The producer supplies the unit.
struct processing_metric {
    std::string name;
    double value { 0.0 };
    std::string unit;
};

/// Text metadata for interpreting one algorithm invocation.
struct processing_diagnostic {
    std::string key;
    std::string value;
};

enum class processing_overlay_kind { point, polyline, polygon, label };

/// Geometry in image percentages, independent of the displayed preview size.
struct processing_overlay {
    processing_overlay_kind kind { processing_overlay_kind::point };
    std::string label;
    std::vector<point> points_pct;
    std::optional<point> anchor_pct;
};

/// Algorithm-specific settings passed by value so implementations can retain them.
struct processing_algorithm_configuration {
    std::unordered_map<std::string, std::string> values;
};

/// Events, display geometry and diagnostic data produced from one input frame.
struct processing_result {
    std::vector<event> events;
    std::vector<processing_overlay> overlays;
    std::vector<processing_metric> metrics;
    std::vector<processing_diagnostic> diagnostics;
};

/// Extension point for stream acquisition and per-frame analysis.
/// The runtime owns the instance. A processor retaining frame data beyond a
/// call must copy it or arrange its own storage.
class processing_algorithm {
public:
    virtual ~processing_algorithm() = default;

    [[nodiscard]] virtual std::string algorithm_id() const = 0;
    [[nodiscard]] virtual std::string display_name() const = 0;

    [[nodiscard]] virtual processing_algorithm_configuration
    default_configuration() const {
        return {};
    }

    [[nodiscard]] virtual processing_algorithm_configuration
    configuration() const {
        return default_configuration();
    }

    /// The by-value API lets stateful overrides move configuration into storage.
    virtual void configure(
        processing_algorithm_configuration
            configuration // NOLINT(performance-unnecessary-value-param)
    ) {
        (void)configuration;
    }

    /// Pass acquired frames to the sink by move and observe cancellation
    /// through the supplied token. The caller owns the callback.
    virtual void daemon_start(
        const stream& stream_value,
        const std::function<void(frame&&)>& on_frame,
        const stop_token& stop_token
    ) = 0;

    virtual processing_result
    process_frame(const stream& stream_value, const frame& frame_value) = 0;
};

processing_metric make_processing_metric(
    std::string name, const double value, std::string unit = {}
);

void add_processing_metric(
    processing_result& result, std::string name, const double value,
    std::string unit = {}
);

processing_diagnostic
make_processing_diagnostic(std::string key, std::string value);

void add_processing_diagnostic(
    processing_result& result, std::string key, std::string value
);

void add_algorithm_diagnostics(
    processing_result& result, const processing_algorithm& algorithm
);

/// Appends metrics in input order after prefixing each name. Units and values are unchanged.
void add_prefixed_processing_metrics(
    processing_result& result, std::vector<processing_metric> metrics,
    const std::string_view prefix
);

/// Factory catalogue keyed by normalized IDs. Finish registration before
/// concurrent reads. No lock protects mutation or factory state.
class processing_algorithm_registry {
public:
    struct entry {
        std::string algorithm_id;
        std::string display_name;
        std::function<std::unique_ptr<processing_algorithm>()> create;
    };

    /// Rejects an empty normalized ID, a missing factory or a duplicate key.
    /// A failed registration leaves the existing entry intact.
    bool register_algorithm(entry entry_value);

    [[nodiscard]] bool contains(const std::string& algorithm_id) const;

    [[nodiscard]] std::optional<entry>
    find(const std::string& algorithm_id) const;

    /// Invokes the factory for the normalized ID. Unknown IDs return null.
    [[nodiscard]] std::unique_ptr<processing_algorithm>
    create(const std::string& algorithm_id) const;

    /// Returns normalized keys in lexical order, independent of hash iteration.
    [[nodiscard]] std::vector<std::string> algorithm_ids() const;

    static std::string normalized_algorithm_id(std::string_view text);

private:
    std::unordered_map<std::string, entry> entries_;
};

} // namespace yodau::core

#endif // YODAU_CORE_ANALYSIS_PROCESSING_ALGORITHM_HPP
