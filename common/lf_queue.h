#pragma once

// Lock-free single-producer / single-consumer (SPSC) queue (hoofdstuk 4).
//
// Een thread schrijft (producer), een andere thread leest (consumer).
// Geen mutex: de twee threads communiceren alleen via twee atomics.
//
//   write_index_  wordt ALLEEN door de producer verhoogd
//   read_index_   wordt ALLEEN door de consumer verhoogd
//
// Beide indexen tellen gewoon op (0, 1, 2, ...) en worden nooit teruggezet.
// De positie in de ring is index % capacity. Daardoor is:
//   aantal elementen = write_index_ - read_index_
//   leeg  <=> write_index_ == read_index_
//   vol   <=> write_index_ - read_index_ == capacity
//
// Verschil met het boek: het boek houdt ook een gedeelde atomic teller
// num_elements_ bij die door BEIDE threads aangepast wordt. Die cache line
// pingpongt dan tussen de cores. Wij leiden de grootte af uit de twee indexen,
// die elk op hun eigen cache line staan.
//
// Gebruik (zoals in het boek, zonder kopie van T):
//   producer:  if (T* slot = q.getNextToWriteTo()) { *slot = x; q.updateWriteIndex(); }
//   consumer:  if (const T* e = q.getNextToRead()) { use(*e); q.updateReadIndex(); }

#include <atomic>
#include <cstddef>
#include <vector>

#include "macros.h"

namespace Common {

template <typename T>
class LFQueue final {
public:
    explicit LFQueue(std::size_t capacity) : store_(capacity) {
        ASSERT(capacity > 0, "LFQueue capacity moet > 0 zijn");
    }

    // ---------------- producer-kant ----------------

    // Geeft het slot terug waar de producer het volgende element mag schrijven,
    // of nullptr als de queue vol is.
    T* getNextToWriteTo() noexcept {
        // relaxed: alleen wijzelf (de producer) schrijven write_index_.
        const std::size_t w = write_index_.load(std::memory_order_relaxed);
        // acquire: we moeten zien hoe ver de consumer al gelezen heeft, anders
        // overschrijven we een slot dat hij nog aan het lezen is.
        const std::size_t r = read_index_.load(std::memory_order_acquire);
        if (w - r == store_.size()) {
            return nullptr;  // vol
        }
        return &store_[w % store_.size()];
    }

    // Publiceer het element dat net in het slot geschreven is.
    void updateWriteIndex() noexcept {
        const std::size_t w = write_index_.load(std::memory_order_relaxed);
        // release: alle schrijfacties naar het slot gebeuren-voor deze store.
        // Een consumer die met acquire de nieuwe waarde ziet, ziet dus ook de data.
        write_index_.store(w + 1, std::memory_order_release);
    }

    // ---------------- consumer-kant ----------------

    // Geeft het volgende te lezen element terug, of nullptr als de queue leeg is.
    const T* getNextToRead() const noexcept {
        // TODO(jij): spiegel getNextToWriteTo().
        //  - Welke index is "van jou" (relaxed) en welke moet je met acquire lezen?
        //  - Wanneer is de queue leeg?
        //  - Welk slot geef je terug?
        return nullptr;
    }

    // Markeer het huidige element als gelezen, zodat de producer het slot mag hergebruiken.
    void updateReadIndex() noexcept {
        // TODO(jij): spiegel updateWriteIndex().
        //  - Welke memory order heb je nodig zodat de producer het slot pas
        //    overschrijft NADAT jij klaar bent met lezen?
    }

    // ---------------- info ----------------

    std::size_t size() const noexcept {
        const std::size_t r = read_index_.load(std::memory_order_acquire);
        const std::size_t w = write_index_.load(std::memory_order_acquire);
        return w - r;
    }

    std::size_t capacity() const noexcept { return store_.size(); }

    LFQueue(const LFQueue&) = delete;
    LFQueue& operator=(const LFQueue&) = delete;
    LFQueue(LFQueue&&) = delete;
    LFQueue& operator=(LFQueue&&) = delete;

private:
    // 64 bytes = grootte van een cache line op x86. Elke index op zijn eigen line
    // voorkomt "false sharing" tussen producer- en consumer-core.
    static constexpr std::size_t CACHE_LINE = 64;

    std::vector<T> store_;
    alignas(CACHE_LINE) std::atomic<std::size_t> write_index_{0};
    alignas(CACHE_LINE) std::atomic<std::size_t> read_index_{0};
};

}  // namespace Common
