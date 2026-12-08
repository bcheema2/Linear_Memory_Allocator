#include <iostream>
#include <memory>
#include <cstddef>
#include <new>

namespace {
template <typename T>
class Linear_Allocator {
    std::byte* buffer;
    std::size_t capacity;
    std::size_t offset;

public:
    explicit Linear_Allocator(std::size_t size):
                  buffer(static_cast<std::byte*>(:: operator new (size,std::align_val_t{64})))
                , capacity(size)
                , offset(0)
                {}

    ~Linear_Allocator() {
        :: operator delete(buffer, std::align_val_t{64});
    }

    Linear_Allocator(const Linear_Allocator&) = delete;
    Linear_Allocator& operator=(const Linear_Allocator&) = delete;

    void* allocate(const std::size_t size = sizeof(T), const std::size_t alignment = alignof(T)) {
        void* current = buffer + offset;
        std::size_t space = capacity - offset;
        void* aligned = std::align(
                            alignment,
                            size,
                            current,
                            space);

        if (!aligned) {
            return nullptr;
        }
        offset = static_cast<std::byte*>(aligned) - buffer + size;
        return aligned;
    }
};

    }




int main() {

    Linear_Allocator<std::string> allocator(256);

    void* ptr = allocator.allocate(24);
    std::cout << ptr << '\n';

    void* ptr1 = allocator.allocate(24);
    std::cout << ptr1 << '\n';


    return 0;
}
