#ifndef YODAU_CORE_STREAM_DEMO_EVENT_RUNNER_HPP
#define YODAU_CORE_STREAM_DEMO_EVENT_RUNNER_HPP

#include "concurrency/stoppable_thread.hpp"
#include "streams/event.hpp"
#include "streams/frame.hpp"
#include "streams/stream.hpp"
#include "streams/stream_event_dispatcher.hpp"
#include "streams/stream_processed_frame_router.hpp"

#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace yodau::core {

using stream_demo_frame_processor_fn
    = std::function<std::vector<event>(const stream& s, const frame& f)>;
using stream_demo_snapshot_fn
    = std::function<std::vector<std::shared_ptr<stream>>()>;

/// Callbacks sampled together for a worker iteration.
struct stream_demo_hooks {
    stream_demo_frame_processor_fn frame_processor;
    stream_processed_frame_sink_fn processed_frame_sink;
    stream_event_sinks event_sinks;
};

using stream_demo_hooks_snapshot_fn = std::function<stream_demo_hooks()>;

/// Periodically captures streams and processing hooks on a worker. Captured
/// resources must survive stop. Do not join the runner from a callback.
class stream_demo_event_runner {
public:
    ~stream_demo_event_runner();

    void start(
        int interval_ms, stream_demo_snapshot_fn snapshot_streams,
        stream_demo_hooks_snapshot_fn snapshot_hooks
    );

    void stop();

private:
    void
    run(const stop_token& token,
        const stream_demo_snapshot_fn& snapshot_streams,
        const stream_demo_hooks_snapshot_fn& snapshot_hooks) noexcept;

    mutable std::mutex mtx_;
    mutable std::condition_variable_any wake_;
    stoppable_thread thread_;
    int interval_ms_ { 700 };
    bool enabled_ { false };
};

} // namespace yodau::core

#endif // YODAU_CORE_STREAM_DEMO_EVENT_RUNNER_HPP
