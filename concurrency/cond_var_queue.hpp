#pragma once

#include <array>
#include <optional>
#include <mutex>
#include <condition_variable>

template<typename T, std::size_t Capacity>
class cond_var_queue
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
        std::unique_lock lock { mutex_ };

        not_full_.wait(lock, [this] -> bool
        {
            return size_ < Capacity;
        });

        data_[tail_].emplace(value);
        tail_ = (tail_ + 1) % Capacity;
        ++size_;

        lock.unlock();
        not_empty_.notify_one();
    }

    [[nodiscard]] bool tryPush(const T& value)
    {
        std::unique_lock lock { mutex_ };

        if (size_ == Capacity)
            return false;

        data_[tail_].emplace(value);
        tail_ = (tail_ + 1) % Capacity;
        ++size_;

        lock.unlock();
        not_empty_.notify_one();

        return true;
    }

    [[nodiscard]] T pop()
    {
        std::unique_lock lock { mutex_ };

        not_empty_.wait(lock, [this] -> bool
        {
            return size_ != 0;
        });

        T value { *data_[head_] };

        data_[head_].reset();
        head_ = (head_ + 1) % Capacity;
        --size_;

        lock.unlock();
        not_full_.notify_one();

        return value;
    }

    [[nodiscard]] std::optional<T> tryPop()
    {
        std::unique_lock lock { mutex_ };

        if (size_ == 0)
            return std::nullopt;

        T value { *data_[head_] };

        data_[head_].reset();
        head_ = (head_ + 1) % Capacity;
        --size_;

        lock.unlock();
        not_full_.notify_one();

        return value;
    }

private:
    std::array<std::optional<T>, Capacity> data_;

    std::size_t head_ { };
    std::size_t tail_ { };
    std::size_t size_ { };

    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
};
