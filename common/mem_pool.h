#pragma once

// Memory pool (hoofdstuk 4).
//
// Idee: alloceer alle geheugen voor N objecten EEN keer bij het opstarten.
// Daarna is allocate()/deallocate() alleen nog wat pointer- en indexwerk:
// geen malloc, geen systeemcall, geen onvoorspelbare latency op het kritieke pad.
//
// Verschil met het boek: het boek zoekt lineair naar het volgende vrije blok.
// Wij houden een free list (stack van vrije indexen) bij, zodat allocate en
// deallocate allebei O(1) zijn, ook als de pool bijna vol zit.

#include <cstddef>
#include <new>
#include <string>
#include <utility>
#include <vector>

#include "macros.h"

namespace Common {

template <typename T>
class MemPool final {
public:
    explicit MemPool(std::size_t num_elems) : store_(num_elems) {
        free_indices_.reserve(num_elems);
        // Omgekeerd vullen zodat het eerste allocate() blok 0 geeft (mooier voor de cache).
        for (std::size_t i = num_elems; i > 0; --i) {
            free_indices_.push_back(i - 1);
        }
    }

    ~MemPool() {
        // Objecten die nog in gebruik zijn netjes destrueren.
        for (auto& block : store_) {
            if (block.in_use) {
                block.object()->~T();
            }
        }
    }

    // Construeer een T in een vrij blok met placement new.
    template <typename... Args>
    T* allocate(Args&&... args) noexcept {
        ASSERT(!free_indices_.empty(), "MemPool vol: verhoog num_elems");
        const std::size_t idx = free_indices_.back();
        free_indices_.pop_back();

        ObjectBlock& block = store_[idx];
        block.in_use = true;
        return new (block.storage) T(std::forward<Args>(args)...);
    }

    // Geef een object terug aan de pool.
    void deallocate(const T* elem) noexcept {
        // Omdat `storage` het eerste lid van ObjectBlock is, wijst de object-pointer
        // naar het begin van zijn blok. Zo vinden we de index terug.
        const auto* block = reinterpret_cast<const ObjectBlock*>(elem);
        const auto idx = static_cast<std::size_t>(block - store_.data());
        ASSERT(idx < store_.size(), "deallocate: pointer hoort niet bij deze pool");
        ASSERT(store_[idx].in_use, "deallocate: dubbele free op index " + std::to_string(idx));

        store_[idx].object()->~T();
        store_[idx].in_use = false;
        free_indices_.push_back(idx);
    }

    std::size_t capacity() const noexcept { return store_.size(); }
    std::size_t available() const noexcept { return free_indices_.size(); }

    // Een pool kopieren of verplaatsen zou pointers naar binnen ongeldig maken.
    MemPool(const MemPool&) = delete;
    MemPool& operator=(const MemPool&) = delete;
    MemPool(MemPool&&) = delete;
    MemPool& operator=(MemPool&&) = delete;

private:
    struct ObjectBlock {
        alignas(T) std::byte storage[sizeof(T)];  // ruwe bytes, nog geen T
        bool in_use = false;

        T* object() noexcept { return std::launder(reinterpret_cast<T*>(storage)); }
    };

    std::vector<ObjectBlock> store_;          // de eigenlijke objecten, aaneengesloten
    std::vector<std::size_t> free_indices_;   // stack van vrije posities
};

}  // namespace Common
