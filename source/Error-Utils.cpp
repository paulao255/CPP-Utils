#ifndef CPP_UTILS_COMPILE
#include "../include/Error-Utils.hpp"
#else
#include "Error-Utils.hpp"
#endif
#include <cstdio>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Error-Utils error callback function pointer initialized with the default callback: */
	error_callback_t Error_Utils::error_callback_function = Error_Utils::default_error_callback;

	/**************************/
	/* Error-Utils functions: */
	/**************************/

	/* Error-Utils default error callback function that prints the error to stderr: */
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

	/* Error-Utils function to set the error callback function: */
	bool Error_Utils::set_error_callback(const error_callback_t callback_function)
	{
		if(!callback_function)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Error_Utils::set_error_callback, the callback_function is a null pointer");

			return true;
		}

		error_callback_function = callback_function;

		return false;
	}

	/* Error-Utils function to get the error callback function: */
	error_callback_t Error_Utils::get_error_callback()
	{
		return error_callback_function;
	}

	/* Error-Utils function to set the default error callback function: */
	void Error_Utils::set_default_error_callback()
	{
		error_callback_function = default_error_callback;

		return;
	}

	/* Error-Utils function to report an error through the active error callback function: */
	void Error_Utils::report_error
	(
		const char *const error_string,
		const char *const file,
		const std::int64_t line
	)
	{
		error_callback_function(error_string ? error_string : "Unknown error", file ? file : "Unknown file", line);

		return;
	}
}
