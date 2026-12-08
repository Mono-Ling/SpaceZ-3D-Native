#include <Core/Framework/Thread/ThreadPool.h>
#include <Core/Framework/Math/Math.h>
#include <Core/Framework/Debug/Debug.h>
#include <utility>
#include <stdexcept>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Thread
{
    ThreadPool::ThreadPool(size_t taskCount)
    {
        Reset(taskCount);
    }
    ThreadPool::~ThreadPool()
    {
        Join();
    }

    ThreadPool::operator bool() const
    {
        return !_workers.empty();
    }
    void ThreadPool::Clear()
    {
        {
            lock_guard<mutex> lock(_lock);
            while (!_tasks.empty())
                _tasks.pop();
        }
        Join();
        _src = stop_source();
    }
    void ThreadPool::Reset(size_t taskCount)
    {
        Clear();
        taskCount = Clamp<size_t>(taskCount, 1, thread::hardware_concurrency());
        if(!taskCount)
            taskCount = 1;
        try
        {
            _workers.reserve(taskCount);
            for(size_t i = 0; i < taskCount; i++)
                _workers.emplace_back(jthread(&ThreadPool::ThreadFunc, this, _src.get_token()));
        }
        catch(...)
        {
            Join();
            throw;
        }
    }
    void ThreadPool::Join()
    {
        if(!*this)
            return;
        {
            lock_guard<mutex> lock(_lock);
            _src.request_stop();
        }
        _condition.notify_all();
        _workers.clear();
    }
    void ThreadPool::Run(const function<void()>& task)
    {
        if(!task)
            return;
        if(!*this)
            throw runtime_error("[ThreadPool] null workers");
        {
            lock_guard<mutex> lock(_lock);
            _tasks.push(task);
        }
        _condition.notify_one();
    }
    void ThreadPool::Run(function<void()>&& task)
    {
        if(!task)
            return;
        if(!*this)
            throw runtime_error("[ThreadPool] null workers");
        {
            lock_guard<mutex> lock(_lock);
            _tasks.emplace(move(task));
        }
        _condition.notify_one();
    }

    void ThreadPool::ThreadFunc(stop_token token)
    {
        while(true)
        {
            function<void()> task;

            unique_lock<mutex> lock(_lock);
            _condition.wait(lock, [&]() -> bool
            {
                return token.stop_requested() || !_tasks.empty();
            });

            if(token.stop_requested() && _tasks.empty())
                return;

            task = move(_tasks.front());
            _tasks.pop();
            lock.unlock();

            try
            {
                if(task)
                    task();
            }
            catch(const exception& e)
            {
                Debug::LogErrorFormat("[ThreadPool] thread runtime error:", e.what());
            }
            catch(...)
            {
                Debug::LogError("[ThreadPool] thread runtime unknown error");
            }
        }
    }
}
