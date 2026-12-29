#pragma once

#include <cstddef>
#include <stdexcept>
#include <iterator>
#include <utility>

template<typename T, std::size_t N>
struct array
{
    using value_type = T;
    using size_type = std::size_t;

    using reference = value_type&;
    using const_reference = const value_type&;

    using pointer = value_type*;
    using const_pointer = const value_type*;

    using iterator = value_type*;
    using const_iterator = const value_type*;

    T data_[N];

    [[nodiscard]] constexpr bool empty() const noexcept { return N == 0; }
    [[nodiscard]] constexpr size_type size() const noexcept { return N; }
    [[nodiscard]] constexpr size_type max_size() const noexcept { return N; }

    [[nodiscard]] constexpr reference operator[](size_type idx) noexcept { return data_[idx]; }
    [[nodiscard]] constexpr const_reference operator[](size_type idx) const noexcept { return data_[idx]; }

    [[nodiscard]] constexpr reference at(size_type idx)
    {
        if (idx >= N) throw std::out_of_range("index out of bounds");
        return data_[idx];
    }
    [[nodiscard]] constexpr const_reference at(size_type idx) const
    {
        if (idx >= N) throw std::out_of_range("index out of bounds");
        return data_[idx];
    }

    [[nodiscard]] constexpr reference front() noexcept { return data_[0]; }
    [[nodiscard]] constexpr const_reference front() const noexcept { return data_[0]; }

    [[nodiscard]] constexpr reference back() noexcept { return data_[N - 1]; }
    [[nodiscard]] constexpr const_reference back() const noexcept { return data_[N - 1]; }

    [[nodiscard]] constexpr pointer data() noexcept { return data_; }
    [[nodiscard]] constexpr const_pointer data() const noexcept { return data_; }

    [[nodiscard]] constexpr iterator begin() noexcept { return data_; }
    [[nodiscard]] constexpr const_iterator begin() const noexcept { return data_; }
    [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return begin(); }

    [[nodiscard]] constexpr iterator end() noexcept { return data_ + N; }
    [[nodiscard]] constexpr const_iterator end() const noexcept { return data_ + N; }
    [[nodiscard]] constexpr const_iterator cend() const noexcept { return end(); }

    constexpr void fill(const_reference value)
    {
        for (auto& e : data_)
            e = value;
    }

    constexpr void swap(array& other) noexcept
    {
        for (auto i { 0uz }; i < N; ++i)
            std::swap(data_[i], other[i]);
    }
};

template<std::size_t I, typename T, std::size_t N>
[[nodiscard]] T& get(array<T, N>& arr) noexcept
{
    static_assert(I < N, "index out of bounds");
    return arr[I];
}

template<std::size_t I, typename T, std::size_t N>
[[nodiscard]] const T& get(const array<T, N>& arr) noexcept
{
    static_assert(I < N, "index out of bounds");
    return arr[I];
}
