//<LICENSE>

#ifndef THREADPOOL_H
#define THREADPOOL_H

#include "../kipl_global.h"
#include <iostream>
#include <sstream>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <functional>
#include <algorithm>
#include <cstddef>
#include <exception>
#include <memory>
#include <stdexcept>
#include <vector>

#include "../logging/logger.h"

namespace kipl {
namespace utilities {

namespace detail {

/// @brief Hands out the blocks of one ThreadPool::parallel_for call and waits for them. For internal use.
///
/// Shared by the calling thread and the tasks in the queue: a task may start after the call has returned, it finds no
/// block then.
class ParallelForBlocks
{
public:
    explicit ParallelForBlocks(size_t blocks) : m_blocks(blocks) {}

    /// @brief Processes blocks until none is left
    /// @param f Called as f(block number)
    template<class F>
    void work(F &f) noexcept
    {
        size_t block = 0;
        while (next(block))
        {
            std::exception_ptr error;
            try {
                f(block);
            }
            catch (...) {
                error = std::current_exception();
            }
            finished(error);
        }
    }

    /// @brief Waits for the blocks that other threads still process. Call it after work().
    /// @throws the first exception from a block
    void wait()
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_done.wait(lock, [this] { return m_running == 0; });
        if (m_error)
            std::rethrow_exception(m_error);
    }

private:
    bool next(size_t &block)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_next == m_blocks)
            return false;
        block = m_next++;
        ++m_running;
        return true;
    }

    void finished(const std::exception_ptr &error)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (error)
        {
            if (!m_error)
                m_error = error;
            m_next = m_blocks; // start no new blocks
        }
        if (--m_running == 0)
            m_done.notify_all();
    }

    const size_t m_blocks;
    size_t m_next = 0;
    size_t m_running = 0;
    std::exception_ptr m_error;
    std::mutex m_mutex;
    std::condition_variable m_done;
};

}

/// @brief A generic thread pool that processes submitted tasks in available threads 
class KIPLSHARED_EXPORT ThreadPool 
{
    kipl::logging::Logger logger; ///< Logger instance, the messaging is thread safe.

public:
    /// @brief C'tor to set up the thread pool with requested number of threads
    /// @param numThreads Number of threads in the pool. Ideally, this should be number of cores (use std::thread::hardware_concurrency()).
    ThreadPool(unsigned int numThreads); 

    /// @brief Submit tasks to the queue
    /// @tparam F lambda function template
    /// @param f The lambda containing the task.
    template<class F>
    void enqueue(F &&f) {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            tasks.emplace(std::forward<F>(f));
            ++submitted_tasks;
        }
        condition.notify_one();
    }
    /// @brief Waits until all tasks have be processed by comparing submitted and processed.
    void barrier();

    /// @brief Waits until all tasks submitted up to the call are processed.
    ///        Tasks enqueued after the call may still be running when this returns.
    void barrier_flush();

    /// @brief Tells how many threads the pool has
    /// @return the number of threads
    size_t pool_size();

    /// @brief Tells how many tasks remains. This is a continuously changing number.
    /// @return number of tasks in the queue
    size_t queue_size();

    /// @brief Tells how many tasks have been processed
    /// @return the number of processed tasks
    size_t tasks_processed();

    /// @brief Tells how many tasks have been submitted to the task queue
    /// @return the number of submitted tasks
    size_t tasks_submitted();


    /// @brief Transforms the data in parallel
    /// @tparam T data type
    /// @tparam F lambda function template
    /// @param data The data to be transformed
    /// @param size The size of the data
    /// @param f The lambda containing the transformation
    /// @param block_size The size of the block to be processed in one go
    template<class T, class F>
    void transform(T* data, size_t size, F &&f, size_t block_size = 1024) {
        for (size_t i = 0; i < size; i += block_size) {
            this->enqueue([&, i, block_size, size, f] {
                for (size_t j = i; j < (std::min)(i + block_size, size); ++j)
                {
                    f(data[j]);
                }
            });
        }
        this->barrier();
    }   

    /// @brief Calls f(first, last) for blocks of the range [begin, end), in parallel. Returns when all blocks are finished.
    /// @tparam F lambda function template
    /// @param begin First index
    /// @param end Index after the last one. Nothing is done if it is not larger than begin.
    /// @param block_size Indices per block; the last block may be smaller. A block should take much longer than starting
    ///        a task: many pixels, or one slice.
    /// @param f Called as f(size_t first, size_t last), from several threads at the same time
    ///
    /// The blocks depend only on begin, end and block_size, not on the number of threads. Sums per block, added in the
    /// order of the blocks, are therefore reproducible.
    ///
    /// The calling thread processes blocks too, and at most pool_size() threads work at the same time. The call waits only
    /// for its own blocks: several threads can use the same pool, and f may call parallel_for of the same pool. f must not
    /// call barrier().
    ///
    /// If f throws, no new blocks are started and the first exception is thrown to the caller when the running blocks are
    /// finished.
    /// @throws std::invalid_argument if block_size is 0
    template<class F>
    void parallel_for(size_t begin, size_t end, size_t block_size, F &&f) {
        if (block_size == 0)
            throw std::invalid_argument("ThreadPool::parallel_for: the block size must be larger than 0");

        if (end <= begin)
            return;

        const size_t size   = end - begin;
        const size_t blocks = size / block_size + (size % block_size != 0 ? 1 : 0);

        auto process = [&f, begin, end, block_size](size_t block) {
            const size_t first = begin + block * block_size;
            f(first, first + (std::min)(block_size, end - first));
        };

        auto state = std::make_shared<detail::ParallelForBlocks>(blocks);

        // The tasks use process only while they have a block, and this function waits for these blocks
        const size_t workers = (std::min)(blocks, this->pool_size());
        for (size_t i = 1; i < workers; ++i)
        {
            try {
                this->enqueue([state, &process] { state->work(process); });
            }
            catch (...) {
                break; // not enough memory for a task: the threads that have one do the work
            }
        }

        state->work(process);
        state->wait();
    }

    ~ThreadPool();

private:
    std::vector<std::thread>           threads;
    std::queue<std::function<void() >> tasks;

    std::mutex queue_mutex;

    std::condition_variable condition;
    std::condition_variable cv_completed; ///< Notifies when tasks complete for low-CPU barrier
    bool stop;
    std::atomic_size_t submitted_tasks;
    std::atomic_size_t processed_tasks;
};

}}

#endif