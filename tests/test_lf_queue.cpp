#include <cstdint>
#include <cstdio>
#include <thread>

#include "lf_queue.h"
#include "thread_utils.h"

using Common::LFQueue;

namespace {

int failures = 0;

void check(bool cond, const char* what) {
    std::printf("[%s] %s\n", cond ? " OK " : "FAIL", what);
    if (!cond) ++failures;
}

bool push(LFQueue<int>& q, int v) {
    int* slot = q.getNextToWriteTo();
    if (!slot) return false;
    *slot = v;
    q.updateWriteIndex();
    return true;
}

// Test 1: een thread, kijkt of FIFO-volgorde en vol/leeg kloppen.
bool singleThreaded() {
    LFQueue<int> q(4);
    check(q.getNextToRead() == nullptr, "lege queue geeft nullptr bij lezen");

    for (int i = 0; i < 4; ++i) push(q, i * 10);
    check(q.size() == 4, "size na 4 pushes");
    check(!push(q, 999), "volle queue weigert push");

    const int* e = q.getNextToRead();
    if (!e) {
        check(false, "getNextToRead geeft data terug (TODO in lf_queue.h nog niet af?)");
        return false;
    }
    check(*e == 0, "eerste element is 0 (FIFO)");
    q.updateReadIndex();
    check(q.size() == 3, "size daalt na updateReadIndex");
    check(push(q, 40), "na lezen is er weer plaats (wrap-around)");

    int expected[] = {10, 20, 30, 40};
    bool order_ok = true;
    for (int x : expected) {
        const int* p = q.getNextToRead();
        if (!p || *p != x) order_ok = false;
        q.updateReadIndex();
    }
    check(order_ok, "rest komt in volgorde terug, ook over de rand van de ring");
    check(q.getNextToRead() == nullptr, "queue weer leeg");
    return failures == 0;
}

// Test 2: echte producer en consumer op twee threads.
void multiThreaded() {
    constexpr int N = 1'000'000;
    LFQueue<int> q(1024);
    int64_t sum = 0;
    bool in_order = true;

    auto consumer = Common::createAndStartThread(-1, "consumer", [&] {
        int next = 0;
        while (next < N) {
            if (const int* e = q.getNextToRead()) {
                if (*e != next) in_order = false;
                sum += *e;
                ++next;
                q.updateReadIndex();
            }
        }
    });

    for (int i = 0; i < N; ++i) {
        while (!push(q, i)) {
            // queue vol: wacht tot de consumer bijbeent
        }
    }
    consumer.join();

    check(in_order, "1M elementen over 2 threads in volgorde");
    check(sum == int64_t(N) * (N - 1) / 2, "som klopt (niets verloren of dubbel)");
}

}  // namespace

int main() {
    if (singleThreaded()) {
        multiThreaded();
    } else {
        std::printf("Multithreaded test overgeslagen tot de single-threaded test slaagt.\n");
    }
    std::printf("\n%s (%d fout)\n", failures == 0 ? "ALLES OK" : "ER ZIJN FOUTEN", failures);
    return failures == 0 ? 0 : 1;
}
