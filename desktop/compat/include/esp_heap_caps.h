#pragma once

#include <stddef.h>

#define MALLOC_CAP_DEFAULT 0
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_8BIT 2
#define MALLOC_CAP_INTERNAL 4

void *heap_caps_malloc(size_t size, unsigned capabilities);
void *heap_caps_calloc(
    size_t count, size_t size, unsigned capabilities);
void *heap_caps_aligned_alloc(
    size_t alignment, size_t size, unsigned capabilities);
void heap_caps_free(void *memory);
size_t local_heap_live_blocks();
void heap_caps_malloc_extmem_enable(size_t limit);

// Test-only, one-shot failure on the calling thread. Background decoders
// and network workers cannot consume the UI's allocation counter.
class LocalHeapFailure
{
public:
    LocalHeapFailure(size_t nth, unsigned mask)
        : previous_(current_), remaining_(nth), mask_(mask) { current_ = this; }
    ~LocalHeapFailure() { current_ = previous_; }
    LocalHeapFailure(const LocalHeapFailure &) = delete;
    LocalHeapFailure &operator=(const LocalHeapFailure &) = delete;
    bool triggered() const { return fired_; }
    static bool reject(unsigned caps)
    {
        auto *fault = current_;
        if (!fault || !fault->remaining_ || (caps & fault->mask_) != fault->mask_)
            return false;
        fault->fired_ = --fault->remaining_ == 0;
        return fault->fired_;
    }
private:
    static inline thread_local LocalHeapFailure *current_ = nullptr;
    LocalHeapFailure *previous_;
    size_t remaining_;
    unsigned mask_;
    bool fired_ = false;
};
