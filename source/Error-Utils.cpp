#ifndef CPP_UTILS_COMPILE
#include "../include/Error-Utils.hpp"
#else
#include "Error-Utils.hpp"
#endif
#include <cstdio>

namespace CPP_Utils
{
	error_callback_t Error_Utils::error_callback_function = Error_Utils::default_error_callback;

	std::mutex Error_Utils::mutex;

	void Error_Utils::default_error_callback
	(
		const char *const error_string,
		const char *const file,
		const std::int64_t line
	)
	{
		std::fprintf(stderr, "%s (File: %s, Line: %lld)...\n", error_string, file, (long long int)line);

		return;
	}

	bool Error_Utils::set_error_callback(const error_callback_t callback_function)
	{
		if(!callback_function)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Error_Utils::set_error_callback, the callback_function is a null pointer");

			return true;
		}

		{
			std::lock_guard<std::mutex> lock(mutex);

			error_callback_function = callback_function;
		}

		return false;
	}

	error_callback_t Error_Utils::get_error_callback()
	{
		std::lock_guard<std::mutex> lock(mutex);

		return error_callback_function;
	}

	void Error_Utils::set_default_error_callback()
	{
		{
			std::lock_guard<std::mutex> lock(mutex);

			error_callback_function = default_error_callback;
		}

		return;
	}

	void Error_Utils::report_error
	(
		const char *const error_string,
		const char *const file,
		const std::int64_t line
	)
	{
		error_callback_t callback = nullptr;

		{
			std::lock_guard<std::mutex> lock(mutex);

			callback = error_callback_function;
		}

		callback(error_string ? error_string : "Unknown error", file ? file : "Unknown file", line);

		return;
	}
}
