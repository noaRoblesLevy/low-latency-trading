#include <cstdio>
#include <string>

#include "mem_pool.h"

using Common::MemPool;

namespace {

int failures = 0;

void check(bool cond, const char* what) {
    std::printf("[%s] %s\n", cond ? " OK " : "FAIL", what);
    if (!cond) ++failures;
}

struct Order {
    int id;
    double price;
    static inline int alive = 0;  // telt hoeveel Orders er bestaan
    Order(int i, double p) : id(i), price(p) { ++alive; }
    ~Order() { --alive; }
};

}  // namespace

int main() {
    {
        MemPool<Order> pool(3);
        check(pool.capacity() == 3 && pool.available() == 3, "nieuwe pool is leeg");

        Order* a = pool.allocate(1, 100.5);
        Order* b = pool.allocate(2, 101.0);
        check(a->id == 1 && a->price == 100.5, "constructor-argumenten doorgegeven");
        check(pool.available() == 1, "available daalt na allocate");
        check(Order::alive == 2, "placement new roept constructor aan");

        pool.deallocate(a);
        check(Order::alive == 1, "deallocate roept destructor aan");
        check(pool.available() == 2, "available stijgt na deallocate");

        Order* c = pool.allocate(3, 99.0);
        check(c == a, "vrijgegeven blok wordt hergebruikt (free list)");

        pool.deallocate(b);
        pool.deallocate(c);
        check(pool.available() == 3, "alles terug in de pool");
    }
    check(Order::alive == 0, "geen lekken na vernietigen pool");

    std::printf("\n%s (%d fout)\n", failures == 0 ? "ALLES OK" : "ER ZIJN FOUTEN", failures);
    return failures == 0 ? 0 : 1;
}
