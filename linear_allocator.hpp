#pragma once

#include <cstddef>
#include <memory>
#include <new>
#include <utility>

template <typename T>
class Linear_Allocator {
    static constexpr std::align_val_t kAlign{alignof(T)};
    static constexpr std::size_t kSize{sizeof(T)};

    std::byte* buffer = nullptr;
    std::size_t capacity = 0;
    std::size_t offset = 0;
    std::size_t constructed = 0;

public:
    explicit Linear_Allocator(std::size_t size)
        : buffer(size ? static_cast<std::byte*>(::operator new(size, kAlign)) : nullptr),
          capacity(size) {}

    ~Linear_Allocator() {
        destroy_objects();
        ::operator delete(buffer, kAlign);
    }

    Linear_Allocator(const Linear_Allocator&) = delete;
    Linear_Allocator& operator=(const Linear_Allocator&) = delete;

    template <typename... Args>
    T* allocate(Args&&... args) {
        if (!buffer) {
            return nullptr;
        }

        void* current = buffer + offset;
        std::size_t space = capacity - offset;
        void* aligned = std::align(alignof(T), kSize, current, space);
        if (!aligned) {
            return nullptr;
        }

        T* object = std::construct_at(static_cast<T*>(aligned), std::forward<Args>(args)...);
        ++constructed;
        offset = static_cast<std::byte*>(aligned) - buffer + kSize;
        return object;
    }

    std::size_t reset() {
        destroy_objects();
        offset = 0;
        return 0;
    }

    [[nodiscard]] std::size_t used() const noexcept {
        return offset;
    }

private:
    void destroy_objects() noexcept {
        while (constructed > 0) {
            --constructed;
            T* object = reinterpret_cast<T*>(buffer + constructed * sizeof(T));
            std::destroy_at(object);
        }
    }
};
