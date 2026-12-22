#pragma once

#include <atomic>
#include <deque>
#include <functional>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>

namespace spectrair
{
/** The background work of one instance: one job after the other, on a thread that exists only while there is work and is
    never ended by force.

    It replaces juce::ThreadPool, whose thread starts with every instance and, when the instance goes, has 500 ms to end
    before TerminateThread. On a saturated machine that is not always enough, and a thread killed while Windows is
    detaching it keeps the loader lock: from then on every thread that starts or ends in the process waits for ever, in
    other words the host freezes. (Found by the test suite of v0.5.0 on a busy machine: a test that never came back, the
    loader lock owned by a thread that no longer existed.)

    add(), finish() and the destructor belong to one thread, the message thread. */
class BackgroundWorker
{
public:
    BackgroundWorker() = default;
    ~BackgroundWorker() { finish(); }
    BackgroundWorker (const BackgroundWorker&) = delete;
    BackgroundWorker& operator= (const BackgroundWorker&) = delete;

    /** Jobs run in the order they were added. */
    void add (std::function<void()> job)
    {
        {
            const std::scoped_lock lock (mutex);
            waiting.push_back (std::move (job));
            ++jobs;
            if (running)
                return; // the thread at work takes it next
            running = true;
        }
        if (thread.joinable())
            thread.join(); // the last one has left its loop and is only ending
        try
        {
            thread = std::thread ([this] { run(); });
        }
        catch (const std::system_error&)
        {
            run(); // no thread to be had: late is better than never
        }
    }

    /** Jobs waiting or running. */
    [[nodiscard]] int count() const noexcept { return jobs.load (std::memory_order_acquire); }

    /** Forgets the jobs that have not started and waits for the one in progress, as long as it takes: tell it to stop
        first. */
    void finish()
    {
        {
            const std::scoped_lock lock (mutex);
            jobs -= (int) waiting.size();
            waiting.clear();
        }
        if (thread.joinable())
            thread.join();
    }

private:
    void run()
    {
        for (;;)
        {
            std::function<void()> job;
            {
                const std::scoped_lock lock (mutex);
                if (waiting.empty())
                {
                    running = false;
                    return;
                }
                job = std::move (waiting.front());
                waiting.pop_front();
            }
            try
            {
                job();
            }
            catch (...)
            {
                // An exception that left the thread would end the host; the job has not set its result.
            }
            job = nullptr; // what it holds goes before it counts as done
            --jobs;
        }
    }

    std::mutex mutex;
    std::deque<std::function<void()>> waiting;
    bool running = false; // under the mutex: a thread is in its loop
    std::atomic<int> jobs { 0 };
    std::thread thread;
};
} // namespace spectrair
