#include <iostream>
#include <memory>
#include <cstddef>
#include <new>
#include <vector>
#include <utility>
#include <type_traits>



namespace {
template <typename T >
class Linear_Allocator {
    static constexpr std::align_val_t kAlign{alignof(T)};
    std::byte* buffer = nullptr;
    std::size_t capacity = 0;
    std::size_t offset = 0;
    std::size_t constructed = 0;



public:


    explicit Linear_Allocator(std::size_t size)
                : buffer(size ? static_cast<std::byte*>(
                    :: operator new (size, kAlign)) : nullptr)
                , capacity(size)

                {}

    ~Linear_Allocator() {

        while ()
        :: operator delete(buffer, std::align_val_t{64});
    }

    Linear_Allocator(const Linear_Allocator&) = delete;
    Linear_Allocator& operator=(const Linear_Allocator&) = delete;

    template<typename... Args>
    T* allocate(Args&&... args) {

        void* current = buffer + offset;
        std::size_t space = capacity - offset;

        const std::size_t alignment = alignof(T);
        const std::size_t size = sizeof(T);
        void* aligned = std::align(
                            alignment,
                            size,
                            current,
                            space);

        if (!aligned) {
            return nullptr;
        }

        T* object =
            std::construct_at(
                static_cast<T*>(aligned),
                std::forward<Args>(args)...
                );
        // Offset Calculation
        constructed++;

        const std::size_t new_offset =
            static_cast<std::byte*>(aligned) - buffer + size;

        offset = new_offset;
        return object;

    }

    std::size_t reset() {
        return offset = 0;
    }

    [[nodiscard]] std::size_t used() const {
        return offset;
    }
};

    }



int main() {

    // constexpr std::size_t allocation_size = 24;
    // constexpr int trials = 7;
    //
    // std::vector<std::size_t> allocation_counts = {
    //     8,
    //     16,
    //     24,
    //     32,
    //     64,
    //     128,
    //     256,
    //     512
    // };
    //
    // std::cout << "allocator,allocations,trial,time_ns\n";
    //
    // for (std::size_t count : allocation_counts) {
    //
    //     // Benchmark linear allocator
    //     for (int trial = 0; trial < trials; ++trial) {
    //
    //         Linear_Allocator<std::string> allocator(
    //             count * allocation_size
    //         );
    //
    //         std::vector<void*> pointers;
    //         pointers.reserve(count);
    //
    //         auto start = std::chrono::steady_clock::now();
    //
    //         for (std::size_t i = 0; i < count; ++i) {
    //             void* ptr = allocator.allocate(allocation_size);
    //
    //             if (!ptr) {
    //                 std::cerr << "Linear allocation failed\n";
    //                 return 1;
    //             }
    //
    //             pointers.push_back(ptr);
    //         }
    //
    //         auto end = std::chrono::steady_clock::now();
    //
    //         auto elapsed =
    //             std::chrono::duration_cast<std::chrono::nanoseconds>(
    //                 end - start
    //             ).count();
    //
    //         std::cout << "linear,"
    //                   << count << ","
    //                   << trial << ","
    //                   << elapsed << '\n';
    //     }
    //
    //     // Benchmark malloc
    //     for (int trial = 0; trial < trials; ++trial) {
    //
    //         std::vector<void*> pointers;
    //         pointers.reserve(count);
    //
    //         auto start = std::chrono::steady_clock::now();
    //
    //         for (std::size_t i = 0; i < count; ++i) {
    //             void* ptr = std::malloc(allocation_size);
    //
    //             if (!ptr) {
    //                 std::cerr << "malloc failed\n";
    //                 return 1;
    //             }
    //
    //             pointers.push_back(ptr);
    //         }
    //
    //         auto end = std::chrono::steady_clock::now();
    //
    //         auto elapsed =
    //             std::chrono::duration_cast<std::chrono::nanoseconds>(
    //                 end - start
    //             ).count();
    //
    //         std::cout << "malloc,"
    //                   << count << ","
    //                   << trial << ","
    //                   << elapsed << '\n';
    //
    //         // Free memory outside the timed region.
    //         for (void* ptr : pointers) {
    //             std::free(ptr);
    //         }
    //     }
    // }

    return 0;
}
