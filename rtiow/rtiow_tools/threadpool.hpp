#pragma once

#include <type_traits>
#include <vector>
#include <queue>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>

namespace rtiow
{

class ThreadPool
{
public:
    ThreadPool(size_t);
    template<class Func, class... Args>
    auto enqueue(Func&& f, Args&&... args) 
        -> std::future<std::invoke_result_t<Func, Args...>>;
    ~ThreadPool();
private:
    // 需要保存线程
    // need to keep track of threads so we can join them
    std::vector<std::thread > workers;
    // 任务队列
    std::queue<std::function<void()>> tasks;
    
    // 同步
    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
};
 
// 构造函数，注册threads个线程
inline ThreadPool::ThreadPool(size_t threads)
    :   stop(false)
{
    for(size_t i = 0;i<threads;++i)
        workers.emplace_back(
            [this]
            {
                for(;;)
                {
                    // 任务
                    std::function<void()> task;

                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        // 条件变量阻塞 等待任务分配
                        this->condition.wait(lock,
                            [this]{
                                // 发生 停止 / 任务队列非空 唤醒
                                return this->stop || !this->tasks.empty();
                            });
                        // 停止 / 任务队列为空
                        if(this->stop && this->tasks.empty())
                            return;
                            // 停止且队列不为空：没有一个很好的语义控制该情况
                        // 取用队头任务
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    }

                    // 运行任务
                    task();
                    // 任务完成
                }
            }
        );
}

// 向线程池中添加新任务项
template<class Func, class... Args>
auto ThreadPool::enqueue(Func&& f, Args&&... args) 
    -> std::future<std::invoke_result_t<Func, Args...>>
{
    using return_type = typename std::result_of<Func(Args...)>::type;

    // 任务包装
    //      已经提供了 Type(Args ...) -> void() 的转换包装
    auto task = std::make_shared< std::packaged_task<return_type()> >(
            std::bind(std::forward<Func>(f), std::forward<Args>(args)...)
        );

    // 将任务返回值进行异步包装
    std::future<return_type> res = task->get_future();
    {
        std::unique_lock<std::mutex> lock(queue_mutex);

        // 在停止后无法入队
        //      这部分错误处理需要斟酌
        if(stop)
            throw std::runtime_error("enqueue on stopped ThreadPool");

        // 将任务入队
        //      Type(Args ...) -> void()
        tasks.emplace([task](){ (*task)(); });
    }
    condition.notify_one();
    // 返回异步包装的任务返回值
    return res;
}

// 析构函数加入所有的线程
inline ThreadPool::~ThreadPool()
{
    {
        // 原子化 设置停止
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
    }
    // 唤醒所有阻塞线程
    condition.notify_all();
    // 合并线程
    for(std::thread &worker: workers)
        worker.join();
}

} // namespace rtiow
