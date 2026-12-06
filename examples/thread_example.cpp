// Klein voorbeeld: twee threads, elk gepind op een eigen core.
// Draai met: ./build/thread_example

#include <iostream>
#include <thread>

#include "thread_utils.h"

namespace {

void work(int id, int sleep_ms) {
    std::cout << "worker " << id << " draait op cpu " << sched_getcpu() << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
    std::cout << "worker " << id << " klaar" << std::endl;
}

}  // namespace

int main() {
    auto t1 = Common::createAndStartThread(0, "worker-1", work, 1, 100);
    auto t2 = Common::createAndStartThread(1, "worker-2", work, 2, 50);
    t1.join();
    t2.join();
}
