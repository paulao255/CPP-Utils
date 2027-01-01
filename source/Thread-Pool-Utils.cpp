#ifndef CPP_UTILS_COMPILE
#include "../include/Thread-Pool-Utils.hpp"
#else
#include "Thread-Pool-Utils.hpp"
#endif

namespace CPP_Utils
{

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
			{
				std::lock_guard<std::mutex> lock(mutex);

				stop = true;
				pending_tasks = 0u;
			}

			stop_source.request_stop();
			condition_has_tasks.notify_all();
			condition_idle.notify_all();
			thread_count = threads.size();

			try
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::Thread_Pool_Utils, failed to create worker threads");
			}

			catch(...)
			{
			}

			return;
		}
	}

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
			threads.clear();
		}

		catch(...)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Thread_Pool_Utils::~Thread_Pool_Utils, failed to stop the thread pool");
		}

		return;
	}

	void Thread_Pool_Utils::worker_thread(std::stop_token stop_token)
	{
		while(1)
		{
			std::function<void()> current_task;
			bool has_task = false;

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

				if(stop || stop_token.stop_requested())
				{
					while(!tasks.empty())
					{
						tasks.pop();
					}

					pending_tasks = 0u;
					condition_idle.notify_all();

					return;
				}

				if(!tasks.empty())
				{
					current_task = std::move(tasks.front());
					tasks.pop();
					pending_tasks--;
					active_tasks++;
					has_task = true;
				}
			}

			if(has_task)
			{
				try
				{
					current_task();
				}

				catch(...)
				{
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
	}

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

	std::size_t Thread_Pool_Utils::get_pending_tasks() const
	{
		std::lock_guard<std::mutex> lock(mutex);

		return pending_tasks;
	}

	std::size_t Thread_Pool_Utils::get_active_tasks() const
	{
		std::lock_guard<std::mutex> lock(mutex);

		return active_tasks;
	}

	std::size_t Thread_Pool_Utils::get_thread_count() const noexcept
	{
		return thread_count;
	}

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
