#pragma once

// Threads starten en vastpinnen op een CPU-core (hoofdstuk 4).
// Linux-only: pthread_setaffinity_np bestaat niet op Windows, dus bouw in WSL.

#include <pthread.h>
#include <sched.h>

#include <atomic>
#include <iostream>
#include <string>
#include <thread>
#include <utility>

#include "macros.h"

namespace Common {

// Pin de huidige thread op core `core_id`.
// Waarom: als de OS-scheduler je thread naar een andere core verplaatst,
// ben je je warme L1/L2-cache kwijt en betaal je latency-pieken.
inline bool setThreadCore(int core_id) noexcept {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);
    return pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset) == 0;
}

// Start een thread die (optioneel) op een core gepind wordt en daarna `func(args...)` uitvoert.
// core_id < 0 betekent: niet pinnen, laat de scheduler kiezen.
//
// We wachten tot de nieuwe thread echt gestart is (en gepind), zodat de caller
// weet dat de affinity gelukt is voor hij verder gaat.
template <typename Func, typename... Args>
std::thread createAndStartThread(int core_id, const std::string& name, Func&& func, Args&&... args) {
    std::atomic<bool> running{false};
    std::atomic<bool> failed{false};

    std::thread t([&running, &failed, core_id, name, f = std::forward<Func>(func),
                   ... a = std::forward<Args>(args)]() mutable {
        if (core_id >= 0 && !setThreadCore(core_id)) {
            std::cerr << "Kon thread " << name << " niet pinnen op core " << core_id << std::endl;
            failed = true;
            running = true;  // laat de caller niet eeuwig wachten
            return;
        }
        std::cerr << "Thread " << name << " gestart op core " << core_id << std::endl;
        running = true;
        f(a...);
    });

    while (!running) {
        std::this_thread::yield();
    }
    if (failed) {
        t.join();
        FATAL("createAndStartThread: affinity mislukt voor " + name);
    }
    return t;
}

}  // namespace Common
