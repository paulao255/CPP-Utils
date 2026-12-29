#ifndef CPP_UTILS_COMPILE
#include "../include/Thread-Pool-Utils.hpp"
#else
#include "Thread-Pool-Utils.hpp"
#endif

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/***********************************/
	/* Thread-Pool-Utils constructors: */
	/***********************************/

	/* Thread-Pool-Utils constructor that creates initial_thread_count worker jthreads: */
	Thread_Pool_Utils::Thread_Pool_Utils(std::size_t initial_thread_count)
		: thread_count(initial_thread_count), pending_tasks(0u), active_tasks(0u), stop(false)
	{
		if(initial_thread_count == 0u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::Thread_Pool_Utils, the initial_thread_count is zero");

			stop = true;

			return;
		}

		try
		{
			threads.reserve(initial_thread_count);

			for(std::size_t index = 0u; index < initial_thread_count; index++)
			{
				threads.emplace_back
				(
					[this](std::stop_token token)
					{
						worker_thread(token);
					}
				);
			}
		}

		catch(...)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::Thread_Pool_Utils, failed to create worker threads");

			{
				std::lock_guard<std::mutex> lock(mutex);

				stop = true;
			}

			stop_source.request_stop();
			condition_has_tasks.notify_all();

			return;
		}
	}

	/* Thread-Pool-Utils destructor that stops and joins all worker jthreads (RAII): */
	Thread_Pool_Utils::~Thread_Pool_Utils()
	{
		try
		{
			{
				std::lock_guard<std::mutex> lock(mutex);

				stop = true;
			}

			stop_source.request_stop();
			condition_has_tasks.notify_all();
			condition_idle.notify_all();
		}

		catch(...)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::~Thread_Pool_Utils, failed to stop the thread pool");
		}

		/* The std::jthread destructor automatically requests stop and joins each worker. */
		return;
	}

	/******************************************/
	/* Thread-Pool-Utils functions:           */
	/******************************************/

	/* Thread-Pool-Utils worker loop that consumes tasks until a stop is requested: */
	void Thread_Pool_Utils::worker_thread(std::stop_token stop_token)
	{
		for(;;)
		{
			std::function<void()> current_task;

			{
				std::unique_lock<std::mutex> lock(mutex);

				condition_has_tasks.wait
				(
					lock,
					[this, &stop_token]()
					{
						return stop || stop_token.stop_requested() || !tasks.empty();
					}
				);

				if(tasks.empty())
				{
					if(stop || stop_token.stop_requested())
					{
						return;
					}

					else
					{
						continue;
					}
				}

				current_task = std::move(tasks.front());
				tasks.pop();
				pending_tasks--;
				active_tasks++;
			}

			try
			{
				current_task();
			}

			catch(...)
			{
				/* The error callback must never terminate a worker thread by throwing. */
				try
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::worker_thread, an exception was thrown while executing a task");
				}

				catch(...)
				{
				}
			}

			{
				std::lock_guard<std::mutex> lock(mutex);

				active_tasks--;

				if(pending_tasks == 0u && active_tasks == 0u)
				{
					condition_idle.notify_all();
				}
			}
		}
	}

	/* Thread-Pool-Utils function to enqueue a nullary callable as a task: */
	bool Thread_Pool_Utils::add_task(std::function<void()> task)
	{
		if(!task)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::add_task, the task is empty");

			return true;
		}

		{
			std::lock_guard<std::mutex> lock(mutex);

			if(stop || stop_source.stop_requested())
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::add_task, the thread pool is stopped");

				return true;
			}

			tasks.push(std::move(task));
			pending_tasks++;
		}

		condition_has_tasks.notify_one();

		return false;
	}

	/* Thread-Pool-Utils function to wait until all pending and active tasks finish: */
	bool Thread_Pool_Utils::wait()
	{
		std::unique_lock<std::mutex> lock(mutex);

		if(stop || stop_source.stop_requested())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::wait, the thread pool is stopped");

			return true;
		}

		condition_idle.wait
		(
			lock,
			[this]()
			{
				return pending_tasks == 0u && active_tasks == 0u;
			}
		);

		return false;
	}

	/* Thread-Pool-Utils function to remove all pending tasks from the queue: */
	bool Thread_Pool_Utils::clear()
	{
		std::lock_guard<std::mutex> lock(mutex);

		if(stop || stop_source.stop_requested())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::clear, the thread pool is stopped");

			return true;
		}

		while(!tasks.empty())
		{
			tasks.pop();
		}

		pending_tasks = 0u;
		condition_idle.notify_all();

		return false;
	}

	/* Thread-Pool-Utils function to return the number of pending tasks: */
	std::size_t Thread_Pool_Utils::get_pending_tasks() const
	{
		std::lock_guard<std::mutex> lock(mutex);

		return pending_tasks;
	}

	/* Thread-Pool-Utils function to return the number of active tasks: */
	std::size_t Thread_Pool_Utils::get_active_tasks() const
	{
		std::lock_guard<std::mutex> lock(mutex);

		return active_tasks;
	}

	/* Thread-Pool-Utils function to return the number of worker threads: */
	std::size_t Thread_Pool_Utils::get_thread_count() const noexcept
	{
		return thread_count;
	}

	/* Thread-Pool-Utils function to write the number of pending tasks into output: */
	bool Thread_Pool_Utils::get_pending_tasks(std::size_t *const output) const
	{
		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::get_pending_tasks, the output is a null pointer");

			return true;
		}

		*output = get_pending_tasks();

		return false;
	}

	/* Thread-Pool-Utils function to write the number of active tasks into output: */
	bool Thread_Pool_Utils::get_active_tasks(std::size_t *const output) const
	{
		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::get_active_tasks, the output is a null pointer");

			return true;
		}

		*output = get_active_tasks();

		return false;
	}

	/* Thread-Pool-Utils function to write the number of worker threads into output: */
	bool Thread_Pool_Utils::get_thread_count(std::size_t *const output) const
	{
		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::get_thread_count, the output is a null pointer");

			return true;
		}

		*output = get_thread_count();

		return false;
	}
}
