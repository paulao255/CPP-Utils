/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_ERROR_UTILS_HPP
#define CPP_UTILS_ERROR_UTILS_HPP

/*****************************************/
/* If is not in C++23^ make fatal error: */
/*****************************************/

#ifndef __cplusplus
#error "FATAL ERROR: !__cplusplus (Not a C++ compiler)."
#endif

#if __cplusplus < 202302L && !(defined(_MSC_VER) && defined(_MSVC_LANG) && _MSVC_LANG >= 202302L)
#error "FATAL ERROR: __cplusplus < 202302L (Not a C++23 compiler)"
#endif

#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

#if !defined(_WIN32) && \
		!defined(_WIN64) && \
		!defined(__linux__) && \
		!defined(__ANDROID__) && \
		!defined(TARGET_OS_OSX) && \
		!defined(TARGET_OS_IOS)
#error "FATAL ERROR: Unknown platform"
#endif

/**********************************************/
/* Activate __USE_MINGW_ANSI_STDIO for MinGW: */
/**********************************************/

#if defined(__MINGW32__) && !defined(__USE_MINGW_ANSI_STDIO)
#define __USE_MINGW_ANSI_STDIO 1
#endif

/**********************************************************/
/* Activate _DEFAULT_SOURCE for Linux, Android and Apple: */
/**********************************************************/

#if (defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)) && !defined(_DEFAULT_SOURCE)
#define _DEFAULT_SOURCE
#endif

#ifdef CPP_UTILS_API
#error "FATAL ERROR: CPP_UTILS_API already defined."
#else
#if defined(_WIN32) || defined(_WIN64)
#if defined(CPP_UTILS_EXPORTS) || defined(CPP_UTILS_COMPILE)
#define CPP_UTILS_API __declspec(dllexport)
#else
#define CPP_UTILS_API __declspec(dllimport)
#endif
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
#define CPP_UTILS_API __attribute__((visibility("default")))
#endif
#endif

#ifdef CPP_UTILS_REPORT_ERROR
#error "FATAL ERROR: CPP_UTILS_REPORT_ERROR already defined."
#else
#define CPP_UTILS_REPORT_ERROR(error_string) ::CPP_Utils::Error_Utils::report_error(error_string, __FILE__, (std::int64_t)__LINE__)
#endif

/**************************/
/* Library importations:  */
/**************************/

#include <cstdint>
#include <mutex>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/**********************/
	/* Error-Utils types: */
	/**********************/

	/* Error-Utils typedef error callback function type: */
	typedef void (*error_callback_t)(const char *const error_string, const char *const file, const std::int64_t line);

	/* Error-Utils main class: */
	class CPP_UTILS_API Error_Utils
	{
	private:
		/* Error-Utils default error callback function: */
		static void default_error_callback
		(
			const char *const error_string,
			const char *const file,
			const std::int64_t line
		);

		/* Error-Utils error callback function pointer: */
		static error_callback_t error_callback_function;

		/* Error-Utils mutex that synchronizes access to the error callback function pointer. */
		static std::mutex mutex;

	public:
		/**************************/
		/* Error-Utils functions: */
		/**************************/

		/* Error-Utils function to set the error callback function (the callback must remain valid, or be reset, before its module is unloaded). */
		static bool set_error_callback(const error_callback_t callback_function);

		/* Error-Utils function to get the error callback function: */
		static error_callback_t get_error_callback();

		/* Error-Utils function to set the default error callback function: */
		static void set_default_error_callback();

		/* Error-Utils function to report an error: */
		static void report_error
		(
			const char *const error_string,
			const char *const file,
			const std::int64_t line
		);
	};
}

#endif
