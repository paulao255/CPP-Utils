/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_THREAD_POOL_UTILS_HPP
#define CPP_UTILS_THREAD_POOL_UTILS_HPP

/************************************************/
/* Import Error-Utils for macros and error API: */
/************************************************/

#include "Error-Utils.hpp"

/**************************/
/* Library importations:  */
/**************************/

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <stop_token>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Thread-Pool-Utils main class: */
	class CPP_UTILS_API Thread_Pool_Utils
	{
	private:
		/******************************************/
		/* Thread-Pool-Utils member variables:    */
		/******************************************/

		/* Thread-Pool-Utils mutex that protects the task queue and counters. */
		mutable std::mutex mutex;

		/* Thread-Pool-Utils condition variable used to notify workers about new tasks or stop. */
		std::condition_variable condition_has_tasks;

		/* Thread-Pool-Utils condition variable used to notify waiters when all tasks finish. */
		std::condition_variable condition_idle;

		/* Thread-Pool-Utils stop source used to request cancellation of all worker threads. */
		std::stop_source stop_source;

		/* Thread-Pool-Utils queue of pending tasks. */
		std::queue<std::function<void()>> tasks;

		/* Thread-Pool-Utils number of threads in the pool. */
		std::size_t thread_count;

		/* Thread-Pool-Utils number of tasks waiting in the queue. */
		std::size_t pending_tasks;

		/* Thread-Pool-Utils number of tasks currently being executed. */
		std::size_t active_tasks;

		/* Thread-Pool-Utils flag that indicates the pool was stopped. */
		bool stop;

		/* Thread-Pool-Utils vector that owns the worker jthreads (declared last so it is joined before the queue and counters are destroyed). */
		std::vector<std::jthread> threads;

		/******************************************/
		/* Thread-Pool-Utils functions:           */
		/******************************************/

		/* Thread-Pool-Utils worker loop that consumes tasks until a stop is requested. */
		void worker_thread(std::stop_token stop_token);

	public:
		/******************************************/
		/* Thread-Pool-Utils constructors:        */
		/******************************************/

		/* Thread-Pool-Utils constructor that creates initial_thread_count worker jthreads. */
		explicit Thread_Pool_Utils(std::size_t initial_thread_count);

		/* Thread-Pool-Utils destructor that stops and joins all worker jthreads (RAII). */
		~Thread_Pool_Utils();

		/* Disable copy constructor to avoid duplicating thread ownership. */
		Thread_Pool_Utils(const Thread_Pool_Utils &) = delete;

		/* Disable copy assignment operator to avoid duplicating thread ownership. */
		Thread_Pool_Utils &operator=(const Thread_Pool_Utils &) = delete;

		/* Disable move constructor because mutex and condition variables are not movable. */
		Thread_Pool_Utils(Thread_Pool_Utils &&) = delete;

		/* Disable move assignment because mutex and condition variables are not movable. */
		Thread_Pool_Utils &operator=(Thread_Pool_Utils &&) = delete;

		/******************************************/
		/* Thread-Pool-Utils functions:           */
		/******************************************/

		/* Thread-Pool-Utils function to enqueue a nullary callable as a task. */
		bool add_task(std::function<void()> task);

		/* Thread-Pool-Utils templated function to enqueue a callable with its arguments. */
		template <typename F, typename... Args>
		bool add_task(F &&function, Args &&...arguments)
		{
			return add_task
			(
				std::function<void()>
				(
					[f = std::forward<F>(function), task_arguments = std::tuple<Args...>(std::forward<Args>(arguments)...)]() mutable
					{
						std::apply
						(
							[&f](Args &&...unpacked_arguments)
							{
								std::invoke(f, std::forward<Args>(unpacked_arguments)...);
							},
							std::move(task_arguments)
						);
					}
				)
			);
		}

		/* Thread-Pool-Utils function to wait until all pending and active tasks finish. */
		bool wait();

		/* Thread-Pool-Utils function to remove all pending tasks from the queue. */
		bool clear();

		/* Thread-Pool-Utils function to return the number of pending tasks. */
		std::size_t get_pending_tasks() const;

		/* Thread-Pool-Utils function to return the number of active tasks. */
		std::size_t get_active_tasks() const;

		/* Thread-Pool-Utils function to return the number of worker threads. */
		std::size_t get_thread_count() const noexcept;

		/* Thread-Pool-Utils function to write the number of pending tasks into output. */
		bool get_pending_tasks(std::size_t *const output) const;

		/* Thread-Pool-Utils function to write the number of active tasks into output. */
		bool get_active_tasks(std::size_t *const output) const;

		/* Thread-Pool-Utils function to write the number of worker threads into output. */
		bool get_thread_count(std::size_t *const output) const;
	};
}

#endif
