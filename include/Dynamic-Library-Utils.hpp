/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_DYNAMIC_LIBRARY_UTILS_HPP
#define CPP_UTILS_DYNAMIC_LIBRARY_UTILS_HPP

/************************************************/
/* Import Error-Utils for macros and error API: */
/************************************************/

#include "Error-Utils.hpp"

/*************************/
/* Library importations: */
/*************************/

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#endif

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/*******************************************/
	/* Dynamic-Library-Utils type definitions: */
	/*******************************************/

#if defined(_WIN32) || defined(_WIN64)
	/* Dynamic-Library-Utils dynamic library type: */
	typedef HMODULE dynamic_library_t;

	/* Dynamic-Library-Utils dynamic library function type: */
	typedef FARPROC dynamic_library_function_t;
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
	/* Dynamic-Library-Utils dynamic library type: */
	typedef void *dynamic_library_t;

	/* Dynamic-Library-Utils dynamic library function type: */
	typedef void *dynamic_library_function_t;
#else
#error "FATAL ERROR: Unknown platform"
#endif

	/* Dynamic-Library-Utils main class: */
	class CPP_UTILS_API Dynamic_Library_Utils
	{
	private:
		/* Dynamic-Library-Utils handle to the opened dynamic library. */
		dynamic_library_t library;

		/* Dynamic-Library-Utils flag that indicates whether this object initialized successfully. */
		bool initialization_succeeded;

		/* Dynamic-Library-Utils function to close the opened dynamic library with a caller name (RAII). */
		bool close_library(const char *const function_name);

		/* Dynamic-Library-Utils function to report a system call error with its numeric error code. */
		void report_system_error
		(
			const char *const function_name,
			const char *const call_name,
			const std::int64_t error_code
		) const;

	public:
		/******************************************/
		/* Dynamic-Library-Utils constructors:    */
		/******************************************/

		/* Dynamic-Library-Utils constructor that opens the dynamic library at path. */
		explicit Dynamic_Library_Utils(const char *const path);

		/* Dynamic-Library-Utils destructor that closes the dynamic library (RAII). */
		~Dynamic_Library_Utils();

		/* Disable copy constructor to prevent double-close. */
		Dynamic_Library_Utils(const Dynamic_Library_Utils &) = delete;

		/* Disable copy assignment operator to prevent double-close. */
		Dynamic_Library_Utils &operator=(const Dynamic_Library_Utils &) = delete;

		/* Move constructor (transfers dynamic library ownership). */
		Dynamic_Library_Utils(Dynamic_Library_Utils &&other) noexcept;

		/* Move assignment operator (transfers dynamic library ownership). */
		Dynamic_Library_Utils &operator=(Dynamic_Library_Utils &&other) noexcept;

		/******************************************/
		/* Dynamic-Library-Utils functions:       */
		/******************************************/

		/* Dynamic-Library-Utils function to check whether the constructor initialized successfully. */
		bool is_initialized() const noexcept;

		/* Dynamic-Library-Utils function to close the opened dynamic library manually (idempotent; disarms the destructor). */
		bool close();

		/* Dynamic-Library-Utils function to load a function from the opened dynamic library. */
		bool load_function(const char *const name, dynamic_library_function_t *const output) const;
	};
}

#endif
