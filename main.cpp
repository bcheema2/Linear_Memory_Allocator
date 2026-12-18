#include "linear_allocator.hpp"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
int checks_run = 0;

void check(bool condition, const char* expression, int line) {
    ++checks_run;
    if (!condition) {
        throw std::runtime_error(
            std::string("Check failed on line ") + std::to_string(line) + ": " + expression);
    }
}

#define CHECK(expression) check(static_cast<bool>(expression), #expression, __LINE__)

struct alignas(64) TrackedValue {
    static inline int alive = 0;
    static inline int destroyed[16]{};
    static inline int destroyed_count = 0;

    int value;

    explicit TrackedValue(int value) : value(value) { ++alive; }
    ~TrackedValue() {
        destroyed[destroyed_count++] = value;
        --alive;
    }
};

struct ThrowOnConstruction {
    static inline bool should_throw = false;
    int value;

    explicit ThrowOnConstruction(int value) : value(value) {
        if (should_throw) {
            throw std::runtime_error("intentional constructor failure");
        }
    }
};

void test_initial_state_and_zero_capacity() {
    Linear_Allocator<int> empty(0);
    CHECK(empty.used() == 0);
    CHECK(empty.allocate(1) == nullptr);
    CHECK(empty.reset() == 0);
    CHECK(empty.used() == 0);
}

void test_allocation_construction_and_alignment() {
    Linear_Allocator<TrackedValue> allocator(2 * sizeof(TrackedValue));
    TrackedValue* first = allocator.allocate(42);
    TrackedValue* second = allocator.allocate(7);

    CHECK(first != nullptr);
    CHECK(second != nullptr);
    CHECK(first->value == 42);
    CHECK(second->value == 7);
    CHECK(reinterpret_cast<std::uintptr_t>(first) % alignof(TrackedValue) == 0);
    CHECK(reinterpret_cast<std::uintptr_t>(second) % alignof(TrackedValue) == 0);
    CHECK(TrackedValue::alive == 2);
    CHECK(allocator.used() == 2 * sizeof(TrackedValue));
}

void test_capacity_exhaustion_does_not_change_state() {
    Linear_Allocator<int> allocator(sizeof(int));
    int* value = allocator.allocate(123);
    CHECK(value != nullptr);
    CHECK(*value == 123);

    const std::size_t used_before = allocator.used();
    CHECK(allocator.allocate(456) == nullptr);
    CHECK(allocator.used() == used_before);
    CHECK(*value == 123);
}

void test_reset_destroys_in_reverse_order_and_reuses_storage() {
    TrackedValue::destroyed_count = 0;
    {
        Linear_Allocator<TrackedValue> allocator(3 * sizeof(TrackedValue));
        CHECK(allocator.allocate(1) != nullptr);
        CHECK(allocator.allocate(2) != nullptr);
        CHECK(allocator.allocate(3) != nullptr);
        CHECK(TrackedValue::alive == 3);

        CHECK(allocator.reset() == 0);
        CHECK(allocator.used() == 0);
        CHECK(TrackedValue::alive == 0);
        CHECK(TrackedValue::destroyed_count == 3);
        CHECK(TrackedValue::destroyed[0] == 3);
        CHECK(TrackedValue::destroyed[1] == 2);
        CHECK(TrackedValue::destroyed[2] == 1);

        TrackedValue* reused = allocator.allocate(9);
        CHECK(reused != nullptr);
        CHECK(reused->value == 9);
        CHECK(TrackedValue::alive == 1);
    }
    CHECK(TrackedValue::alive == 0);
    CHECK(TrackedValue::destroyed[TrackedValue::destroyed_count - 1] == 9);
}

void test_destructor_cleans_up_live_objects() {
    TrackedValue::destroyed_count = 0;
    {
        Linear_Allocator<TrackedValue> allocator(2 * sizeof(TrackedValue));
        CHECK(allocator.allocate(10) != nullptr);
        CHECK(allocator.allocate(20) != nullptr);
        CHECK(TrackedValue::alive == 2);
    }
    CHECK(TrackedValue::alive == 0);
    CHECK(TrackedValue::destroyed_count == 2);
    CHECK(TrackedValue::destroyed[0] == 20);
    CHECK(TrackedValue::destroyed[1] == 10);
}

void test_throwing_constructor_does_not_consume_capacity() {
    Linear_Allocator<ThrowOnConstruction> allocator(sizeof(ThrowOnConstruction));
    ThrowOnConstruction::should_throw = true;
    bool threw = false;
    try {
        (void)allocator.allocate(1);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    ThrowOnConstruction::should_throw = false;

    CHECK(threw);
    CHECK(allocator.used() == 0);
    ThrowOnConstruction* value = allocator.allocate(2);
    CHECK(value != nullptr);
    CHECK(value->value == 2);
    CHECK(allocator.used() == sizeof(ThrowOnConstruction));
}
}

int main() {
    try {
        test_initial_state_and_zero_capacity();
        test_allocation_construction_and_alignment();
        CHECK(TrackedValue::alive == 0);
        test_capacity_exhaustion_does_not_change_state();
        test_reset_destroys_in_reverse_order_and_reuses_storage();
        test_destructor_cleans_up_live_objects();
        test_throwing_constructor_does_not_consume_capacity();

        std::cout << "Passed " << checks_run << " allocator checks.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
