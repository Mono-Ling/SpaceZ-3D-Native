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
    void ThreadPool::ClearTask()
    {
        lock_guard<mutex> lock(_lock);
        size_t size = _tasks.size();
        while (!_tasks.empty())
            _tasks.pop();

        _runningTasks -= size;
        if(!_runningTasks)
            _waitCondition.notify_all();
    }
    void ThreadPool::Reset(size_t taskCount)
    {
        ClearTask();
        taskCount = Clamp<size_t>(taskCount, 1, thread::hardware_concurrency());
        if(!taskCount)
            taskCount = 1;

        size_t curr = _workers.size();
        size_t target = taskCount;
        if(target <= curr)
            return;
        target -= curr;
        try
        {
            _workers.reserve(taskCount);
            for(size_t i = 0; i < target; i++)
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
        _taskCondition.notify_all();
        _workers.clear();

        _src = stop_source();
    }
    void ThreadPool::Wait()
    {
        if(!*this)
            return;
        unique_lock<mutex> lock(_lock);
        _waitCondition.wait(lock, [&]() -> bool
        {
            return _runningTasks == 0;
        });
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
            _runningTasks++;
        }
        _taskCondition.notify_one();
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
            _runningTasks++;
        }
        _taskCondition.notify_one();
    }

    void ThreadPool::ThreadFunc(stop_token token)
    {
        while(true)
        {
            function<void()> task;

            unique_lock<mutex> lock(_lock);
            _taskCondition.wait(lock, [&]() -> bool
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

            lock.lock();
            if(--_runningTasks == 0)
                _waitCondition.notify_all();
        }
    }
}
