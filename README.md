# Low Latency Trading

Een volledig elektronisch handelsecosysteem in C++20, gebouwd terwijl ik
*Building Low Latency Applications with C++* (Sourav Ghosh, Packt 2023) lees.
Eigen code, geen kopie van de boek-repo: waar ik afwijk van het boek staat dat in de commentaar.

## Doel (volgens de delen van het boek)

| Fase | Hoofdstuk | Onderdeel | Status |
|------|-----------|-----------|--------|
| 1 | 4 | Bouwstenen: threads, memory pool, lock-free queue, logger, sockets | bezig |
| 2 | 5-6 | Exchange: matching engine + order book | |
| 3 | 7 | Order gateway server, market data publisher | |
| 4 | 8 | Client: market data consumer, order gateway client | |
| 5 | 9-10 | Trading engine: market maker + liquidity taker | |
| 6 | 11-12 | Instrumentatie (rdtsc), latency meten en optimaliseren | |

## Wat er nu is (`common/`)

- `macros.h`: `LIKELY`/`UNLIKELY`, `ASSERT`, `FATAL`
- `thread_utils.h`: thread starten en op een core pinnen (`pthread_setaffinity_np`)
- `time_utils.h`: tijd in nanoseconden
- `mem_pool.h`: memory pool met free list, O(1) allocate/deallocate (boek: lineair zoeken)
- `lf_queue.h`: SPSC lock-free queue, indexen op aparte cache lines (boek: gedeelde teller).
  **De consumer-kant is nog een TODO.**

Volgende stappen in hoofdstuk 4: `logging.h` (logger op een eigen thread, via de LFQueue)
en `socket_utils.h` / `tcp_socket.h` / `tcp_server.h` / `mcast_socket.h`.

## Bouwen (Linux / WSL)

Linux-only (pthread affinity, later epoll en multicast).

```bash
sudo apt install cmake ninja-build g++
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/thread_example
```

Zonder CMake:

```bash
g++ -std=c++20 -O3 -march=native -Wall -Wextra -Werror -pthread -Icommon tests/test_lf_queue.cpp -o test_lf_queue
```

Data races opsporen met ThreadSanitizer:

```bash
g++ -std=c++20 -O1 -g -fsanitize=thread -pthread -Icommon tests/test_lf_queue.cpp -o tsan
setarch -R ./tsan   # setarch -R nodig op nieuwe kernels
```
