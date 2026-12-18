#include "linear_allocator.hpp"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

template <std::size_t Size>
struct alignas(std::max_align_t) AllocationBlock {
    std::byte bytes[Size];
};

template <typename Block>
bool run_case(std::ofstream& csv, std::size_t count) {
    constexpr std::size_t object_size = sizeof(Block);
    constexpr std::size_t repetitions = 100;
    const std::size_t allocation_count = count * repetitions;
    const std::size_t total_bytes = allocation_count * object_size;
    constexpr int trials = 7;
    std::vector<void*> pointers(allocation_count);

    for (int trial = 0; trial < trials; ++trial) {
        {
            Linear_Allocator<Block> allocator(total_bytes);
            const auto start = Clock::now();
            bool failed = false;
            for (std::size_t i = 0; i < allocation_count; ++i) {
                pointers[i] = allocator.allocate();
                if (!pointers[i]) {
                    failed = true;
                    break;
                }
            }
            const auto stop = Clock::now();
            if (failed) {
                std::cerr << "Linear allocator failed for " << allocation_count
                          << " allocations of " << object_size << " bytes\n";
                return false;
            }
            const auto elapsed =
                std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
            csv << "linear," << allocation_count << ',' << object_size << ',' << total_bytes
                << ',' << trial << ',' << elapsed << '\n';
        }

        const auto start = Clock::now();
        std::size_t allocated = 0;
        for (; allocated < allocation_count; ++allocated) {
            pointers[allocated] = std::malloc(object_size);
            if (!pointers[allocated]) {
                break;
            }
        }
        const auto stop = Clock::now();
        if (allocated != allocation_count) {
            for (std::size_t i = 0; i < allocated; ++i) {
                std::free(pointers[i]);
            }
            std::cerr << "malloc failed for " << allocation_count
                      << " allocations of " << object_size << " bytes\n";
            return false;
        }
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count();
        csv << "malloc," << allocation_count << ',' << object_size << ',' << total_bytes
            << ',' << trial << ',' << elapsed << '\n';

        for (void* pointer : pointers) {
            std::free(pointer);
        }
    }
    return true;
}

template <std::size_t Size>
bool run_size(std::ofstream& csv, const std::array<std::size_t, 6>& counts) {
    using Block = AllocationBlock<Size>;
    for (std::size_t count : counts) {
        if (!run_case<Block>(csv, count)) {
            return false;
        }
    }
    return true;
}
}

int main(int argc, char* argv[]) {
    const std::string output_path = argc > 1 ? argv[1] : "results.csv";
    std::ofstream csv(output_path);
    if (!csv) {
        std::cerr << "Could not open benchmark output file: " << output_path << '\n';
        return 1;
    }

    constexpr std::array<std::size_t, 6> allocation_counts{8, 16, 32, 64, 128, 256};
    csv << "allocator,allocations,allocation_size_bytes,total_memory_bytes,trial,time_ns\n";

    const bool succeeded =
        run_size<16>(csv, allocation_counts) &&
        run_size<32>(csv, allocation_counts) &&
        run_size<64>(csv, allocation_counts) &&
        run_size<128>(csv, allocation_counts) &&
        run_size<256>(csv, allocation_counts) &&
        run_size<512>(csv, allocation_counts);
    csv.close();
    if (!succeeded || !csv) {
        std::cerr << "Benchmark did not finish writing all results\n";
        return 1;
    }

    std::cout << "Wrote benchmark results to " << output_path << '\n';
    return 0;
}
