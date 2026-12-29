#pragma once

#include <memory>
#include <stdexcept>
#include <ranges>
#include <algorithm>
#include <limits>
#include <cassert>

template<typename T, typename Allocator = std::allocator<T>>
class vector
{
public:
    using value_type = T;
    using allocator_type = Allocator;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    using reference = T&;
    using const_reference = const T&;

    using pointer = T*;
    using const_pointer = const T*;

    using iterator = T*;
    using const_iterator = const T*;

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] size_type size() const noexcept { return size_; }
    [[nodiscard]] size_type max_size() const noexcept
    {
        return std::min<size_type>(
            std::numeric_limits<difference_type>::max(),
            std::allocator_traits<Allocator>::max_size(allocator_));
    }
    [[nodiscard]] size_type capacity() const noexcept { return capacity_; }

    [[nodiscard]] reference at(size_type idx)
    {
        if (size_ <= idx)
            throw std::out_of_range("vector::at");
        return *(data_ + idx);
    }
    [[nodiscard]] const_reference at(size_type idx) const
    {
        if (size_ <= idx)
            throw std::out_of_range("vector::at");
        return *(data_ + idx);
    }

    [[nodiscard]] reference operator[](size_type idx) noexcept { return *(data_ + idx); }
    [[nodiscard]] const_reference operator[](size_type idx) const noexcept { return *(data_ + idx); }

    [[nodiscard]] reference front() noexcept { return *data_; }
    [[nodiscard]] const_reference front() const noexcept { return *data_; }

    [[nodiscard]] reference back() noexcept { return *(data_ + size_ - 1); }
    [[nodiscard]] const_reference back() const noexcept { return *(data_ + size_ - 1); }

    [[nodiscard]] pointer data() noexcept { return data_; }
    [[nodiscard]] const_pointer data() const noexcept { return data_; }

    void clear() noexcept
    {
        std::ranges::destroy_n(data_, size_);
        size_ = 0;
    }

    void resize(size_type new_size)
    {
        if (size_ == new_size)
            return;

        if (size_ > new_size)
        {
            std::ranges::destroy(data_ + new_size, data_ + size_);
            size_ = new_size;
        }
        else // (size_ < new_size)
        {
            if (capacity_ < new_size)
                reserve(calculate_capacity_(new_size));

            size_type i { size_ };

            try
            {
                for ( ; i < new_size; ++i)
                    std::ranges::construct_at(data_ + i);
            }
            catch (...)
            {
                std::ranges::destroy(data_ + size_, data_ + i);
                throw;
            }

            size_ = new_size;
        }
    }

    void reserve(const size_type new_cap)
    {
        if (new_cap > max_size())
            throw std::length_error("vector::reserve");

        if (capacity_ < new_cap)
            reallocate_(new_cap);
    }

    void shrink_to_fit()
    {
        if (size_ < capacity_)
            reallocate_(size_);
    }

    void push_back(const_reference value)
    {
        if (is_full())
        {
            // copy the value before reallocation to prevent a dangling reference if it is alias to an element of this vector
            value_type temp { value };

            reserve(calculate_capacity_(size_ + 1));
            std::ranges::construct_at(data_ + size_, value);
        }
        else
        {
            std::ranges::construct_at(data_ + size_, value);
        }

        ++size_;
    }

    [[nodiscard]] iterator insert(const_iterator pos, const_reference value)
    {

    }

    /*
    [[nodiscard]] iterator insert( const_iterator pos, size_type count, const_reference value)
    {

    }
    */

private:
    [[nodiscard]] size_type calculate_capacity_(const size_type required) const
    {
        const size_type limit { max_size() };

        if (required > limit)
            throw std::length_error("vector capacity exceeded");

        if (limit / 2 < capacity_)
            return limit;

        return std::max(required, capacity_ * 2);
    }

    void reallocate_(const size_type new_cap)
    {
        assert(new_cap >= size_);

        if (capacity_ == new_cap)
            return;

        if (new_cap == 0)
        {
            if (data_)
                allocator_.deallocate(data_, capacity_);

            data_ = nullptr;
            capacity_ = 0;
            return;
        }

        pointer new_data { allocator_.allocate(new_cap) };
        size_type i { 0 };

        try
        {
            for ( ; i < size_; ++i)
                std::ranges::construct_at(new_data + i, *(data_ + i));
        }
        catch (...)
        {
            std::ranges::destroy_n(new_data, i);
            allocator_.deallocate(new_data, new_cap);
            throw;
        }

        std::ranges::destroy_n(data_, size_);

        if (data_)
            allocator_.deallocate(data_, capacity_);

        data_ = new_data;
        capacity_ = new_cap;
    }

    [[nodiscard]] bool is_full() const noexcept { return size_ == capacity_; }

    // PRIVATE DATA MEMBERS
    [[no_unique_address]] allocator_type allocator_ { };
    pointer data_ { nullptr };
    size_type size_ { };
    size_type capacity_ { };
};