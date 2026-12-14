#include <algorithm>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
#include "os_memory.hpp"
#include "page_heap.hpp"

static PageHeap heap;        // global: its arrays are too big for the stack
static void* mem = nullptr;  // the arena, reserved once in main

// Fresh heap with one free span covering the whole arena.
static void reset() {
    heap.init(mem, arenaSize);
    assert(heap.check());
    assert(heap.free_page_count() == kNumPages);
}

static void test_init() {
    reset();
    std::puts("[ok] init");
}

static void test_single() {
    reset();
    Span* s = heap.alloc_span(3);
    assert(s != nullptr);
    assert(s->start_page_id == 0);
    assert(s->num_pages == 3);
    assert(!s->free);
    assert(heap.check());
    assert(heap.free_page_count() == kNumPages - 3);

    heap.free_span(s);
    assert(heap.check());
    assert(heap.free_page_count() == kNumPages);
    std::puts("[ok] single alloc/free");
}

static void test_addresses() {
    reset();
    const size_t P = os_memory::kPageSize;
    Span* s = heap.alloc_span(3);
    Span* t = heap.alloc_span(2);
    assert(s && t);

    char* first = static_cast<char*>(heap.addr_of(s));
    char* last  = first + 3 * P - 1;
    first[0] = 'a';   // memory must be writable from first...
    *last    = 'z';   // ...to last byte of the span

    assert(heap.span_of(first) == s);
    assert(heap.span_of(first + P + 123) == s);  // somewhere in the middle page
    assert(heap.span_of(last) == s);
    assert(heap.span_of(last + 1) == t);         // first byte of the next span
    assert(heap.span_of(heap.addr_of(t)) == t);
    assert(static_cast<char*>(heap.addr_of(t)) == last + 1);  // spans are contiguous

    heap.free_span(s);
    heap.free_span(t);
    assert(heap.check());
    assert(heap.free_page_count() == kNumPages);
    std::puts("[ok] addr_of / span_of");
}

static void test_merge_orders() {
    // Allocate A(2) B(3) C(4), then free them in all 6 orders.
    // Covers: no merge, merge right, merge left, merge both sides.
    int order[3] = {0, 1, 2};
    int n = 0;
    do {
        reset();
        Span* spans[3] = {heap.alloc_span(2), heap.alloc_span(3), heap.alloc_span(4)};
        assert(spans[0] && spans[1] && spans[2]);
        assert(heap.check());
        for (int k = 0; k < 3; ++k) {
            heap.free_span(spans[order[k]]);
            assert(heap.check());
        }
        assert(heap.free_page_count() == kNumPages);
        ++n;
    } while (std::next_permutation(order, order + 3));
    assert(n == 6);
    std::puts("[ok] merge in all 6 free orders");
}

static void test_exhaustion() {
    reset();
    Span* all = heap.alloc_span(kNumPages);
    assert(all != nullptr);
    assert(heap.check());
    assert(heap.free_page_count() == 0);
    assert(heap.alloc_span(1) == nullptr);   // arena is full

    heap.free_span(all);
    assert(heap.check());
    assert(heap.free_page_count() == kNumPages);
    std::puts("[ok] exhaustion");
}

static void test_bad_input() {
    reset();
    assert(heap.alloc_span(0) == nullptr);
    assert(heap.alloc_span(kNumPages + 1) == nullptr);

    int local = 0;                           // lives on the stack, not in the arena
    assert(heap.span_of(&local) == nullptr);
    assert(heap.check());
    std::puts("[ok] bad input");
}

static void test_stress() {
    reset();
    std::mt19937 rng(42);                    // fixed seed: failures are reproducible
    std::uniform_int_distribution<int> coin(0, 1);
    std::uniform_int_distribution<size_t> size(1, 8);
    std::vector<Span*> live;

    const int kIters = 10000;
    for (int it = 0; it < kIters; ++it) {
        if (live.empty() || coin(rng) == 0) {
            Span* s = heap.alloc_span(size(rng));
            if (s) live.push_back(s);        // nullptr is fine if the arena is full
        } else {
            std::uniform_int_distribution<size_t> pick(0, live.size() - 1);
            size_t i = pick(rng);
            heap.free_span(live[i]);
            live[i] = live.back();           // O(1) removal from the vector
            live.pop_back();
        }
        assert(heap.check());
    }

    for (Span* s : live) heap.free_span(s);
    assert(heap.check());
    assert(heap.free_page_count() == kNumPages);
    std::printf("[ok] stress (%d random ops)\n", kIters);
}

int main() {
    mem = os_memory::reserve(arenaSize);
    assert(mem != nullptr);

    test_init();
    test_single();
    test_addresses();
    test_merge_orders();
    test_exhaustion();
    test_bad_input();
    test_stress();

    os_memory::release(mem, arenaSize);
    std::puts("all PageHeap tests passed");
    return 0;
}