/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_CPP_UTILS_HPP
#define CPP_UTILS_CPP_UTILS_HPP

/*****************************************/
/* If is not in C++23^ make fatal error: */
/*****************************************/

#ifndef __cplusplus
#error "FATAL ERROR: !__cplusplus (Not a C++ compiler)."
#endif

#if __cplusplus < 202302L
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
#define CPP_UTILS_API __declspec(dllexport)
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
#define CPP_UTILS_API __attribute__((visibility("default")))
#endif
#endif

#ifdef CPP_UTILS_REPORT_ERROR
#error "FATAL ERROR: CPP_UTILS_REPORT_ERROR already defined."
#else
#define CPP_UTILS_REPORT_ERROR(error_string) CPP_Utils::CPP_Utils::report_error(error_string, __FILE__, (std::int64_t)__LINE__)
#endif

/**************************/
/* Library importations:  */
/**************************/

#include <cstdint>
#include <cstddef>
#include <ctime>
#include <filesystem>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/********************/
	/* C++-Utils types: */
	/********************/

	/* C++-Utils typedef error callback function type: */
	typedef void (*error_callback_t)(const char *const error_string, const char *const file, const std::int64_t line);

	/* C++-Utils main class: */
	class CPP_UTILS_API CPP_Utils
	{
	private:
		/* C++-Utils default error callback function: */
		static void default_error_callback
		(
			const char *const error_string,
			const char *const file,
			const std::int64_t line
		);

		/* C++-Utils error callback function pointer: */
		static error_callback_t error_callback_function;

	public:
		/************************/
		/* C++-Utils constants: */
		/************************/

		/* C++-Utils Reset terminal text constant. */
		static const char *const TERMINAL_BASE;

		/* C++-Utils Bold terminal text constant. */
		static const char *const TERMINAL_BOLD;

		/* C++-Utils Reset and bold terminal text constant. */
		static const char *const TERMINAL_BASE_BOLD;

		/* C++-Utils Italic terminal text constant. */
		static const char *const TERMINAL_ITALIC;

		/* C++-Utils Underline terminal text constant. */
		static const char *const TERMINAL_UNDERLINE;

		/* C++-Utils Black terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_BLACK_COLOR;

		/* C++-Utils Red terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_RED_COLOR;

		/* C++-Utils Green terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_GREEN_COLOR;

		/* C++-Utils Yellow terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_YELLOW_COLOR;

		/* C++-Utils Blue terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_BLUE_COLOR;

		/* C++-Utils Magenta terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_MAGENTA_COLOR;

		/* C++-Utils Cyan terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_CYAN_COLOR;

		/* C++-Utils White terminal text constant. */
		static const char *const TERMINAL_FOREGROUND_WHITE_COLOR;

		/* C++-Utils Minimum recommended precision constant. */
		static const signed int PRECISION_MINIMUM_RECOMMENDED;

		/* C++-Utils Maximum recommended precision constant. */
		static const signed int PRECISION_MAXIMUM_RECOMMENDED;

		/* C++-Utils type character constant. */
		static const std::uint8_t TYPE_CHARACTER;

		/* C++-Utils type string constant. */
		static const std::uint8_t TYPE_STRING;

		/* C++-Utils type character pointer constant. */
		static const std::uint8_t TYPE_CHARACTER_POINTER;

		/* C++-Utils type unsigned integer constant. */
		static const std::uint8_t TYPE_UNSIGNED_INTEGER;

		/* C++-Utils type signed integer constant. */
		static const std::uint8_t TYPE_SIGNED_INTEGER;

		/* C++-Utils type float constant. */
		static const std::uint8_t TYPE_FLOAT;

		/* C++-Utils machine bits constant. */
		static const std::uint8_t MACHINE_BITS;

		/* C++-Utils version full constant. */
		static const std::uint64_t VERSION_FULL;

		/* C++-Utils version year constant. */
		static const std::uint64_t VERSION_YEAR;

		/* C++-Utils version month constant. */
		static const std::uint64_t VERSION_MONTH;

		/* C++-Utils version day constant. */
		static const std::uint64_t VERSION_DAY;

		/* C++-Utils version revision constant. */
		static const std::uint64_t VERSION_REVISION;

		/* C++-Utils Operacional System unknown constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_UNKNOWN;

		/* C++-Utils Operacional System Windows constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_WINDOWS;

		/* C++-Utils Operacional System Linux no graphics constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_LINUX_NO_GRAPHICS;

		/* C++-Utils Operacional System Linux X11 constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_LINUX_X11;

		/* C++-Utils Operacional System Linux Wayland constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_LINUX_WAYLAND;

		/* C++-Utils Operacional System Linux Wayland and XWayland constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_LINUX_WAYLAND_AND_XWAYLAND;

		/* C++-Utils Operacional System MacOS constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_MACOS;

		/* C++-Utils Operacional System Android constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_ANDROID;

		/* C++-Utils Operacional System iOS constant. */
		static const std::uint16_t OPERATIONAL_SYSTEM_IOS;

		/************************/
		/* C++-Utils functions: */
		/************************/

		/* C++-Utils constructor. */
		CPP_Utils();

		/* C++-Utils destructor. */
		~CPP_Utils();

		/* C++-Utils function to clear a pointer with zeros (clear memory). */
		bool memory_clear(void *const pointer, std::size_t size);

		/* C++-Utils function to allocate/reallocate memory for a pointer. */
		bool memory_allocate(void *pointer, std::size_t size);

		/* C++-Utils function to free memory for a pointer. */
		void memory_free(void *pointer);

		/* C++-Utils function to create a file in the path variable, with the content of content variable. */
		bool file_create(const std::filesystem::path &path, const char *const content);

		/* C++-Utils function to get the current_time returning it on the time_struct pointer. */
		bool get_current_time(struct std::tm *const time_struct);

		/* C++-Utils function to clear the standard output. */
		void clear_standard_output();

		/* C++-Utils function to clear the standard input. */
		void clear_standard_input();

		/* C++-Utils function to read characters until the enter key. */
		bool scan_enter();

		/* C++-Utils function to get the current operational system returning it to the caller. */
		std::uint16_t get_operational_system();

		/* C++-Utils function to set the error callback function. */
		static bool set_error_callback(const error_callback_t callback_function);

		/* C++-Utils function to get the error callback function. */
		static error_callback_t get_error_callback();

		/* C++-Utils function to set the default error callback function. */
		static void set_default_error_callback();

		/* C++-Utils function to report an error. */
		static void report_error
		(
			const char *const error_string,
			const char *const file,
			const std::int64_t line
		);

		class CPP_UTILS_API memory_handle
		{
		private:
			/* Pointer */
			void *pointer;

			/* Size allocated in pointer. */
			std::size_t size;

		public:
			/* C++-Utils memory handle constructor. */
			explicit memory_handle(std::size_t initial_size);

			/* C++-Utils memory handle destructor. */
			~memory_handle();

			/* Disable copy constructor to prevent double-free. */
			memory_handle(const memory_handle &) = delete;

			/* Disable copy assignment operator to prevent double-free. */
			memory_handle &operator=(const memory_handle &) = delete;

			/* Move constructor (transfers memory ownership). */
			memory_handle(memory_handle &&other) noexcept;

			/* Move assignment operator (transfers memory ownership). */
			memory_handle &operator=(memory_handle &&other) noexcept;

			/* Reallocate a new value. */
			bool reallocate(std::size_t new_size);

			/* Return the pointer allocated. */
			void *get_pointer() const noexcept;

			/* Return the size in bytes allocated. */
			std::size_t get_size() const noexcept;
		};
	};

	/* Math-Utils main class: */
	class CPP_UTILS_API Math_Utils
	{
	public:
		/*************************/
		/* Math-Utils constants: */
		/*************************/

		/* C++-Utils PI constant using a 32 bits float type. */
		static const float PI_FLOAT32;

		/* C++-Utils Euler constant using a 32 bits float type. */
		static const float E_FLOAT32;

		/* C++-Utils PI constant using a 64 bits float type. */
		static const double PI_FLOAT64;

		/* C++-Utils Euler constant using a 64 bits float type. */
		static const double E_FLOAT64;

		/* C++-Utils minimum Celsius temperature constant (in float). */
		static const float MINIMUM_CELSIUS_FLOAT32;

		/* C++-Utils minimum Fahrenheit temperature constant (in float). */
		static const float MINIMUM_FAHRENHEIT_FLOAT32;

		/* C++-Utils minimum Kelvin temperature constant (in float). */
		static const float MINIMUM_KELVIN_FLOAT32;

		/* C++-Utils minimum Celsius temperature constant (in double). */
		static const double MINIMUM_CELSIUS_FLOAT64;

		/* C++-Utils minimum Fahrenheit temperature constant (in double). */
		static const double MINIMUM_FAHRENHEIT_FLOAT64;

		/* C++-Utils minimum Kelvin temperature constant (in double). */
		static const double MINIMUM_KELVIN_FLOAT64;

		/*************************/
		/* Math-Utils functions: */
		/*************************/

		/* C++-Utils function to calculate the summation of a sequence. */
		bool generic_summation
		(
			const void *const lower_bound,
			const void *const upper_bound,
			const void *(*const f)(const void *const i, const size_t f_element_size),
			const size_t element_size,
			const void *const result
		);

		/* C++-Utils function to calculate the product of a sequence. */
		bool generic_product
		(
			const void *const lower_bound,
			const void *const upper_bound,
			const void *(*const f)(const void *const i, const size_t f_element_size),
			const size_t element_size,
			const void *const result
		);

		/* C++-Utils function to calculate the termial of a number. */
		bool generic_termial
		(
			const void *const value,
			const size_t element_size,
			const void *const result
		);

		/* C++-Utils function to calculate the factorial of a number. */
		bool generic_factorial
		(
			const void *const value,
			const size_t element_size,
			const void *const result
		);

		/* C++-Utils function to calculate the logarithm of a number in a given base. */
		bool generic_log_base
		(
			const void *const base,
			const void *const value,
			const size_t element_size,
			void *const result
		);

		/* C++-Utils generic Kelvin to Celsius conversion function. */
		bool generic_kelvin_to_celsius
		(
			const void *const kelvin_value_pointer,
			size_t element_size,
			void *const output
		);

		/* C++-Utils generic Kelvin to Fahrenheit conversion function. */
		bool generic_kelvin_to_fahrenheit
		(
			const void *const kelvin_value_pointer,
			size_t element_size,
			void *const output
		);

		/* C++-Utils generic Celsius to Fahrenheit conversion function. */
		bool generic_celsius_to_fahrenheit
		(
			const void *const celsius_value_pointer,
			size_t element_size,
			void *const output
		);

		/* C++-Utils generic Celsius to Kelvin conversion function. */
		bool generic_celsius_to_kelvin
		(
			const void *const celsius_value_pointer,
			size_t element_size,
			void *const output
		);

		/* C++-Utils generic Fahrenheit to Celsius conversion function. */
		bool generic_fahrenheit_to_celsius
		(
			const void *const fahrenheit_value_pointer,
			size_t element_size,
			void *const output
		);

		/* C++-Utils generic Fahrenheit to Kelvin conversion function. */
		bool generic_fahrenheit_to_kelvin
		(
			const void *const fahrenheit_value_pointer,
			size_t element_size,
			void *const output
		);
	};
}

#endif
