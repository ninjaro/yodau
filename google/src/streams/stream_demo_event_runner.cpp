#include "streams/stream_demo_event_runner.hpp"

#include <chrono>
#include <thread>
#include <utility>

namespace yodau::core {

stream_demo_event_runner::~stream_demo_event_runner() { stop(); }

void stream_demo_event_runner::start(
    int interval_ms, stream_demo_snapshot_fn snapshot_streams,
    stream_demo_hooks_snapshot_fn snapshot_hooks
) {
    if (!snapshot_streams || !snapshot_hooks) {
        return;
    }

    {
        std::scoped_lock lock(mtx_);

        if (interval_ms > 0) {
            interval_ms_ = interval_ms;
        }

        if (enabled_) {
            return;
        }

        enabled_ = true;
    }

    stoppable_thread thread(
        [this, snapshot_streams = std::move(snapshot_streams),
         snapshot_hooks = std::move(snapshot_hooks)](const stop_token& token) {
            run(token, snapshot_streams, snapshot_hooks);
        }
    );

    {
        std::scoped_lock lock(mtx_);
        if (!enabled_) {
            thread.request_stop();
            return;
        }
        thread_ = std::move(thread);
    }
}

void stream_demo_event_runner::stop() {
    stoppable_thread thread;

    {
        std::scoped_lock lock(mtx_);

        if (!enabled_) {
            return;
        }

        enabled_ = false;
        thread = std::move(thread_);
        thread_ = stoppable_thread();
    }

    if (thread.joinable()) {
        thread.request_stop();
        wake_.notify_all();
    }
}

void stream_demo_event_runner::run(
    const stop_token& token, const stream_demo_snapshot_fn& snapshot_streams,
    const stream_demo_hooks_snapshot_fn& snapshot_hooks
) noexcept {
    frame dummy;

    while (!token.stop_requested()) {
        try {
            const auto streams = snapshot_streams();
            const auto hooks = snapshot_hooks();

            if (hooks.frame_processor) {
                for (const auto& stream_ptr : streams) {
                    if (!stream_ptr) {
                        continue;
                    }

                    auto events = hooks.frame_processor(*stream_ptr, dummy);

                    if (hooks.processed_frame_sink) {
                        hooks.processed_frame_sink(*stream_ptr, dummy, events);
                    }

                    hooks.event_sinks.dispatch(events, true);
                }
            }
        } catch (...) {
            // Never allow an injected processor or sink to terminate the
            // process from this background thread.
            std::scoped_lock lock(mtx_);
            enabled_ = false;
            return;
        }

        std::unique_lock lock(mtx_);
        wake_.wait_for(lock, std::chrono::milliseconds(interval_ms_), [&] {
            return token.stop_requested();
        });
    }
}

} // namespace yodau::core
