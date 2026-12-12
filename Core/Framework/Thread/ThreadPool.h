#pragma once
#include <vector>
#include <queue>
#include <functional>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <stop_token>

namespace SpaceZ_3D::Thread
{
    class ThreadPool
    {
        std::stop_source _src;
        std::size_t _runningTasks = 0;
        std::queue<std::function<void()>> _tasks;
        std::condition_variable _taskCondition;
        std::condition_variable _waitCondition;
        std::mutex _lock;
        std::vector<std::jthread> _workers;

    public:
        ThreadPool() = default;
        explicit ThreadPool(std::size_t task);
        ~ThreadPool();

        explicit operator bool() const;
        void ClearTask();
        void Reset(std::size_t taskCount);
        void Join();
        void Wait();
        void Run(const std::function<void()>& task);
        void Run(std::function<void()>&& task);

    private:
        void ThreadFunc(std::stop_token token);
    };
}
