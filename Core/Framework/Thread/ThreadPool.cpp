#include <Core/Framework/Thread/ThreadPool.h>
#include <Core/Framework/Math/Math.h>
#include <utility>
using namespace SpaceZ_3D::Math;
using namespace std;

namespace SpaceZ_3D::Thread
{
    ThreadPool::ThreadPool(size_t threadCount)
    {
        threadCount = Clamp<size_t>(threadCount, 1, thread::hardware_concurrency());
        if(!threadCount)
            threadCount = 1;
        try
        {
            _workers.reserve(threadCount);
            for(int i = 0; i < threadCount; i++)
                _workers.emplace_back(jthread(&ThreadPool::ThreadFunc, this, _src.get_token()));
        }
        catch(...)
        {
            Stop();
            throw;
        }
    }
    ThreadPool::~ThreadPool()
    {
        Stop();
    }

    void ThreadPool::Run(const function<void()>& task)
    {
        if(!task)
            return;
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
        {
            lock_guard<mutex> lock(_lock);
            _tasks.emplace(move(task));
        }
        _condition.notify_one();
    }

    void ThreadPool::Stop()
    {
        {
            lock_guard<mutex> lock(_lock);
            _src.request_stop();
        }
        _condition.notify_all();
        _workers.clear();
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
            catch(...) {}
        }
    }
}
