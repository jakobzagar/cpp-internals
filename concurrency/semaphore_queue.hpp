#pragma once

#include <array>
#include <optional>
#include <mutex>
#include <semaphore>

template<typename T, std::size_t Capacity>
class semaphore_queue
{
    static_assert(Capacity > 0);

public:
    [[nodiscard]] bool is_empty() const
    {
        std::scoped_lock lock { mutex_ };
        return size_ == 0;
    }

    [[nodiscard]] bool is_full() const
    {
        std::scoped_lock lock { mutex_ };
        return size_ == Capacity;
    }

    [[nodiscard]] std::size_t size() const
    {
        std::scoped_lock lock { mutex_ };
        return size_;
    }

    [[nodiscard]] static constexpr std::size_t capacity() noexcept
    {
        return Capacity;
    }

    void push(const T& value)
    {
        empty_slots_.acquire();

        try
        {
            std::scoped_lock lock { mutex_ };

            data_[tail_].emplace(value);
            tail_ = (tail_ + 1) % Capacity;
            ++size_;
        } catch (...)
        {
            empty_slots_.release();
            throw;
        }

        filled_slots_.release();
    }

    [[nodiscard]] bool try_push(const T& value)
    {
        if (!empty_slots_.try_acquire())
            return false;

        try
        {
            std::scoped_lock lock { mutex_ };

            data_[tail_].emplace(value);
            tail_ = (tail_ + 1) % Capacity;
            ++size_;
        } catch (...)
        {
            empty_slots_.release();
            throw;
        }

        filled_slots_.release();

        return true;
    }

    [[nodiscard]] T pop()
    {
        filled_slots_.acquire();

        std::optional<T> value { std::nullopt };

        try
        {
            std::scoped_lock lock { mutex_ };

            value.emplace(*data_[head_]);

            data_[head_].reset();
            head_ = (head_ + 1) % Capacity;
            --size_;
        } catch (...)
        {
            filled_slots_.release();
            throw;
        }

        empty_slots_.release();

        return *value;
    }

    [[nodiscard]] std::optional<T> try_pop()
    {
        if (!filled_slots_.try_acquire())
            return std::nullopt;

        std::optional<T> value { std::nullopt };

        try
        {
            std::scoped_lock lock { mutex_ };

            value.emplace(*data_[head_]);

            data_[head_].reset();
            head_ = (head_ + 1) % Capacity;
            --size_;
        } catch (...)
        {
            filled_slots_.release();
            throw;
        }

        empty_slots_.release();

        return value;
    }

private:
    std::array<std::optional<T>, Capacity> data_;

    std::size_t head_ { };
    std::size_t tail_ { };
    std::size_t size_ { };

    mutable std::mutex mutex_;
    std::counting_semaphore<Capacity> empty_slots_ { Capacity };
    std::counting_semaphore<Capacity> filled_slots_ { 0 };
};
