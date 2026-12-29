#ifndef CPP_UTILS_COMPILE
#include "../include/Dynamic-Library-Utils.hpp"
#include "../include/CPP-Utils.hpp"
#else
#include "Dynamic-Library-Utils.hpp"
#include "CPP-Utils.hpp"
#endif
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
#include <dlfcn.h>
#endif

/* C++-Utils namespace: */
namespace CPP_Utils
{
#if defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
	/* Dynamic-Library-Utils function to get the numeric error code of a failed POSIX dynamic library call: */
	static std::int64_t get_posix_dl_error_code()
	{
		if(errno != 0)
		{
			return (std::int64_t)errno;
		}

		return -1;
	}
#endif

	/******************************************/
	/* Dynamic-Library-Utils private functions: */
	/******************************************/

	/* Dynamic-Library-Utils function to report a system call error with its numeric error code: */
	void Dynamic_Library_Utils::report_system_error
	(
		const char *const function_name,
		const char *const call_name,
		const std::int64_t error_code
	) const
	{
		const char *const safe_function_name = function_name ? function_name : "CPP_Utils::Dynamic_Library_Utils::report_system_error";
		const char *const safe_call_name = call_name ? call_name : "Unknown call";
		const std::size_t prefix_size =
			std::strlen("Error in function ") + std::strlen(safe_function_name) +
			std::strlen(", function ") + std::strlen(safe_call_name) +
			std::strlen(" failed, error code: ");
		std::uint64_t absolute_code = (error_code < 0) ? (0ull - (std::uint64_t)error_code) : (std::uint64_t)error_code;
		std::size_t error_size = 1u;

		while(absolute_code >= 10u)
		{
			absolute_code /= 10u;
			error_size++;
		}

		if(error_code < 0)
		{
			error_size++;
		}

		char *const prefix = (char *)std::malloc(prefix_size + 1u);

		if(!prefix)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::report_system_error, function std::malloc failed");

			return;
		}

		std::sprintf(prefix, "Error in function %s, function %s failed, error code: ", safe_function_name, safe_call_name);

		::CPP_Utils::CPP_Utils cpp_utils;

		char *const error_string = cpp_utils.string_write
		(
			prefix,
			&error_code,
			sizeof(error_code),
			::CPP_Utils::CPP_Utils::TYPE_SIGNED_INTEGER,
			0u,
			::CPP_Utils::CPP_Utils::FLOAT_ROUNDING_MODE_NONE
		);

		std::free(prefix);

		if(!error_string)
		{
			return;
		}

		if(std::strlen(error_string) == prefix_size + error_size)
		{
			CPP_UTILS_REPORT_ERROR(error_string);
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::report_system_error, the error string size is invalid");
		}

		std::free(error_string);

		return;
	}

	/* Dynamic-Library-Utils function to close the opened dynamic library with a caller name (RAII): */
	bool Dynamic_Library_Utils::close_library(const char *const function_name)
	{
		const char *const safe_function_name = function_name ? function_name : "CPP_Utils::Dynamic_Library_Utils::close";
		bool close_failed = false;

		if(!library)
		{
			if(initialization_succeeded)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::close_library, the library is a null pointer but the object is initialized");

				initialization_succeeded = false;

				close_failed = true;
			}

			return close_failed;
		}

#if defined(_WIN32) || defined(_WIN64)
		SetLastError(0);

		if(!FreeLibrary(library))
		{
			report_system_error(safe_function_name, "FreeLibrary", (std::int64_t)GetLastError());

			close_failed = true;
		}
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
		dlerror();
		errno = 0;

		if(dlclose(library) != 0)
		{
			const std::int64_t error_code = get_posix_dl_error_code();

			dlerror();

			report_system_error(safe_function_name, "dlclose", error_code);

			close_failed = true;
		}

		else
		{
			dlerror();
		}
#endif

		if(library)
		{
			library = nullptr;
		}

		if(initialization_succeeded)
		{
			initialization_succeeded = false;
		}

		return close_failed;
	}

	/******************************************/
	/* Dynamic-Library-Utils constructors:    */
	/******************************************/

	/* Dynamic-Library-Utils constructor that opens the dynamic library at path: */
	Dynamic_Library_Utils::Dynamic_Library_Utils(const char *const path)
		: library(nullptr), initialization_succeeded(false)
	{
		if(!path)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::Dynamic_Library_Utils, the path is a null pointer");

			return;
		}

		if(path[0] == '\0')
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::Dynamic_Library_Utils, the path is an empty string");

			return;
		}

		if(library || initialization_succeeded)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::Dynamic_Library_Utils, the dynamic library is already opened");

			return;
		}

#if defined(_WIN32) || defined(_WIN64)
		SetLastError(0);

		library = LoadLibraryA(path);

		if(!library)
		{
			report_system_error("CPP_Utils::Dynamic_Library_Utils::Dynamic_Library_Utils", "LoadLibraryA", (std::int64_t)GetLastError());

			return;
		}
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
		dlerror();
		errno = 0;

		library = dlopen(path, RTLD_LAZY);

		if(!library)
		{
			const std::int64_t error_code = get_posix_dl_error_code();

			dlerror();

			report_system_error("CPP_Utils::Dynamic_Library_Utils::Dynamic_Library_Utils", "dlopen", error_code);

			return;
		}

		else
		{
			dlerror();
		}
#endif

		if(library)
		{
			initialization_succeeded = true;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::Dynamic_Library_Utils, failed to open the dynamic library");
		}

		return;
	}

	/* Dynamic-Library-Utils destructor that closes the dynamic library (RAII): */
	Dynamic_Library_Utils::~Dynamic_Library_Utils()
	{
		if(library || initialization_succeeded)
		{
			try
			{
				close_library("CPP_Utils::Dynamic_Library_Utils::~Dynamic_Library_Utils");
			}

			catch(...)
			{
				/* The error callback must never terminate the object by throwing during destruction. */
				try
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::~Dynamic_Library_Utils, an exception was thrown while closing the dynamic library");
				}

				catch(...)
				{
				}
			}

			if(library || initialization_succeeded)
			{
				try
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::~Dynamic_Library_Utils, failed to release the dynamic library");
				}

				catch(...)
				{
				}
			}
		}

		return;
	}

	/* Dynamic-Library-Utils move constructor (transfers dynamic library ownership): */
	Dynamic_Library_Utils::Dynamic_Library_Utils(Dynamic_Library_Utils &&other) noexcept
		: library(nullptr), initialization_succeeded(false)
	{
		if(other.library)
		{
			library = other.library;
			initialization_succeeded = other.initialization_succeeded;

			other.library = nullptr;
			other.initialization_succeeded = false;
		}

		else
		{
			if(other.initialization_succeeded)
			{
				other.initialization_succeeded = false;
			}
		}

		return;
	}

	/* Dynamic-Library-Utils move assignment operator (transfers dynamic library ownership): */
	Dynamic_Library_Utils &Dynamic_Library_Utils::operator=(Dynamic_Library_Utils &&other) noexcept
	{
		if(this != &other)
		{
			try
			{
				close_library("CPP_Utils::Dynamic_Library_Utils::operator=");
			}

			catch(...)
			{
				try
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::operator=, an exception was thrown while closing the current dynamic library");
				}

				catch(...)
				{
				}
			}

			if(library || initialization_succeeded)
			{
				try
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::operator=, failed to release the current dynamic library");
				}

				catch(...)
				{
				}
			}

			else if(other.library)
			{
				library = other.library;
				initialization_succeeded = other.initialization_succeeded;

				other.library = nullptr;
				other.initialization_succeeded = false;
			}

			else
			{
				if(other.initialization_succeeded)
				{
					other.initialization_succeeded = false;
				}
			}
		}

		return *this;
	}

	/******************************************/
	/* Dynamic-Library-Utils functions:       */
	/******************************************/

	/* Dynamic-Library-Utils function to check whether the constructor initialized successfully: */
	bool Dynamic_Library_Utils::is_initialized() const noexcept
	{
		if(!library || !initialization_succeeded)
		{
			return false;
		}

		return true;
	}

	/* Dynamic-Library-Utils function to close the opened dynamic library manually (idempotent; disarms the destructor): */
	bool Dynamic_Library_Utils::close()
	{
		return close_library("CPP_Utils::Dynamic_Library_Utils::close");
	}

	/* Dynamic-Library-Utils function to load a function from the opened dynamic library: */
	bool Dynamic_Library_Utils::load_function
	(
		const char *const name,
		dynamic_library_function_t *const output
	) const
	{
		if(!library)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::load_function, the library is a null pointer");

			return true;
		}

		if(!initialization_succeeded)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::load_function, the dynamic library is not initialized");

			return true;
		}

		if(!name)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::load_function, the name is a null pointer");

			return true;
		}

		if(name[0] == '\0')
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::load_function, the name is an empty string");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::load_function, the output is a null pointer");

			return true;
		}

		else
		{
			dynamic_library_function_t function = nullptr;

#if defined(_WIN32) || defined(_WIN64)
			SetLastError(0);

			function = GetProcAddress(library, name);

			if(!function)
			{
				report_system_error("CPP_Utils::Dynamic_Library_Utils::load_function", "GetProcAddress", (std::int64_t)GetLastError());

				return true;
			}
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
			const char *error;

			dlerror();
			errno = 0;

			function = dlsym(library, name);
			error = dlerror();

			if(error || !function)
			{
				const std::int64_t error_code = get_posix_dl_error_code();

				report_system_error("CPP_Utils::Dynamic_Library_Utils::load_function", "dlsym", error_code);

				return true;
			}
#endif

			if(function)
			{
				*output = function;
			}

			else
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Dynamic_Library_Utils::load_function, failed to load the function");

				return true;
			}
		}

		return false;
	}
}
