#ifndef CPP_UTILS_COMPILE
#include "../include/CPP-Utils.hpp"
#else
#include "CPP-Utils.hpp"
#endif
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cfloat>
#if defined(_WIN32) || defined(_WIN64)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <direct.h>
#include <conio.h>
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#endif

namespace CPP_Utils
{
	/************************/
	/* C++-Utils constants: */
	/************************/

	const char *const CPP_Utils::TERMINAL_BASE = "\x1B[0m";
	const char *const CPP_Utils::TERMINAL_BOLD = "\x1B[1m";
	const char *const CPP_Utils::TERMINAL_BASE_BOLD = "\x1B[0m\x1B[1m";
	const char *const CPP_Utils::TERMINAL_ITALIC = "\x1B[3m";
	const char *const CPP_Utils::TERMINAL_UNDERLINE = "\x1B[4m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_BLACK_COLOR = "\x1B[30m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_RED_COLOR = "\x1B[31m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_GREEN_COLOR = "\x1B[32m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_YELLOW_COLOR = "\x1B[33m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_BLUE_COLOR = "\x1B[34m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_MAGENTA_COLOR = "\x1B[35m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_CYAN_COLOR = "\x1B[36m";
	const char *const CPP_Utils::TERMINAL_FOREGROUND_WHITE_COLOR = "\x1B[37m";

	const signed int CPP_Utils::PRECISION_MINIMUM_RECOMMENDED = 0;
	const signed int CPP_Utils::PRECISION_MAXIMUM_RECOMMENDED = 18;

	const std::uint8_t CPP_Utils::TYPE_CHARACTER = 0u;
	const std::uint8_t CPP_Utils::TYPE_STRING = 1u;
	const std::uint8_t CPP_Utils::TYPE_CHARACTER_POINTER = TYPE_STRING;
	const std::uint8_t CPP_Utils::TYPE_UNSIGNED_INTEGER = 2u;
	const std::uint8_t CPP_Utils::TYPE_SIGNED_INTEGER = 3u;
	const std::uint8_t CPP_Utils::TYPE_FLOAT = 4u;

	const std::uint8_t CPP_Utils::MACHINE_BITS =
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || defined(__powerpc64__) || defined(__ppc64__)
		64u
#elif defined(_WIN32) || defined(__i386__) || defined(__arm__) || defined(ESP_PLATFORM) || defined(__386__)
		32u
#else
#error "Unknown architecture"
#endif
	;

	const std::uint64_t CPP_Utils::VERSION_FULL = 2026121101ull;
	const std::uint64_t CPP_Utils::VERSION_YEAR = 2026ull;
	const std::uint64_t CPP_Utils::VERSION_MONTH = 12ull;
	const std::uint64_t CPP_Utils::VERSION_DAY = 11ull;
	const std::uint64_t CPP_Utils::VERSION_REVISION = 1ull;

	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_UNKNOWN = 0u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_WINDOWS = 1u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_NO_GRAPHICS = 2u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_X11 = 3u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_WAYLAND = 4u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_WAYLAND_AND_XWAYLAND = 5u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_MACOS = 6u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_ANDROID = 7u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_IOS = 8u;

	const float Math_Utils::PI_FLOAT32 = 3.141592653589793f;
	const float Math_Utils::E_FLOAT32 = 2.718281828459045f;
	const double Math_Utils::PI_FLOAT64 = 3.141592653589793;
	const double Math_Utils::E_FLOAT64 = 2.718281828459045;

	const float Math_Utils::MINIMUM_CELSIUS_FLOAT32 = -273.15f;
	const float Math_Utils::MINIMUM_FAHRENHEIT_FLOAT32 = -459.67f;
	const float Math_Utils::MINIMUM_KELVIN_FLOAT32 = 0.0f;
	const double Math_Utils::MINIMUM_CELSIUS_FLOAT64 = -273.15;
	const double Math_Utils::MINIMUM_FAHRENHEIT_FLOAT64 = -459.67;
	const double Math_Utils::MINIMUM_KELVIN_FLOAT64 = 0.0;

	error_callback_t CPP_Utils::error_callback_function = CPP_Utils::default_error_callback;

	/********************/
	/* CPP-Utils class: */
	/********************/

	CPP_Utils::CPP_Utils()
	{
	}

	CPP_Utils::~CPP_Utils()
	{
	}

	bool CPP_Utils::file_create(const std::filesystem::path &path, const char *const content)
	{
		try
		{
			if(path.has_parent_path())
			{
				std::filesystem::create_directories(path.parent_path());
			}
		}

		catch(const std::filesystem::filesystem_error &)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::file_create, function std::filesystem::create_directories failed");

			return true;
		}

		std::FILE *file = std::fopen(path.string().c_str(), "w");

		if(!file)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::file_create, function std::fopen failed");

			return true;
		}

		if(content && std::fputs(content, file) == EOF)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::file_create, function std::fputs failed");

			if(std::fclose(file) == EOF)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::file_create, function std::fclose failed");
			}

			return true;
		}

		if(std::fclose(file) == EOF)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::file_create, function std::fclose failed");

			return true;
		}

		return false;
	}

	CPP_Utils::memory_handle::memory_handle(std::size_t initial_size) : pointer(nullptr), size(0u)
	{
		if(initial_size == 0u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_handle::memory_handle, the initial_size is zero");
		}

		else
		{
			void *const allocated = std::malloc(initial_size);

			if(!allocated)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_handle::memory_handle, function std::malloc failed");
			}

			else
			{
				pointer = allocated;
				size = initial_size;
			}
		}
	}

	CPP_Utils::memory_handle::~memory_handle()
	{
		if(pointer)
		{
			std::free(pointer);
			pointer = nullptr;
		}

		size = 0u;
	}

	CPP_Utils::memory_handle::memory_handle(memory_handle &&other) noexcept : pointer(other.pointer), size(other.size)
	{
		other.pointer = nullptr;
		other.size = 0u;
	}

	CPP_Utils::memory_handle &CPP_Utils::memory_handle::operator=(memory_handle &&other) noexcept
	{
		if(this != &other)
		{
			if(pointer)
			{
				std::free(pointer);
			}

			pointer = other.pointer;
			size = other.size;

			other.pointer = nullptr;
			other.size = 0u;
		}

		return *this;
	}

	bool CPP_Utils::memory_handle::reallocate(std::size_t new_size)
	{
		if(new_size == 0u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_handle::reallocate, the new_size is zero");

			return true;
		}

		else
		{
			void *const resized = std::realloc(pointer, new_size);

			if(!resized)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_handle::reallocate, function std::realloc failed");

				return true;
			}

			else
			{
				pointer = resized;
				size = new_size;
			}
		}

		return false;
	}

	void *CPP_Utils::memory_handle::get_pointer() const noexcept
	{
		return pointer;
	}

	size_t CPP_Utils::memory_handle::get_size() const noexcept
	{
		return size;
	}

	bool CPP_Utils::get_current_time(struct std::tm *const time_struct)
	{
		if(!time_struct)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::get_current_time, the time_struct is a null pointer");

			return true;
		}

		else
		{
			const std::time_t now = std::time(nullptr);

			if(now == (std::time_t)-1)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::get_current_time, function std::time failed");

				return true;
			}

			else
			{
#if defined(_WIN32) || defined(_WIN64)
				if(localtime_s(time_struct, &now))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::get_current_time, function localtime_s failed");

					return true;
				}
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
				if(!localtime_r(&now, time_struct))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::get_current_time, function localtime_r failed");

					return true;
				}
#endif

				time_struct->tm_year += 1900;
				time_struct->tm_mon += 1;
			}
		}

		return false;
	}

	void CPP_Utils::clear_standard_output()
	{
		std::fputs("\033[2J\033[3J\033[H", stdout);

		return;
	}

	void CPP_Utils::clear_standard_input()
	{
		signed int characters = std::getchar();

		while(characters != '\n' && characters != EOF)
		{
			characters = std::getchar();
		}

		return;
	}

	bool CPP_Utils::scan_enter()
	{
		CPP_Utils::clear_standard_input();

		if(std::getchar() == EOF)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_enter, function std::getchar failed");

			return true;
		}

		return false;
	}

	bool CPP_Utils::memory_allocate(void *pointer, std::size_t size)
	{
		if(!pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_allocate, the pointer is a null pointer");

			return true;
		}

		if(!size)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_allocate, the size == 0u");

			return true;
		}

		void **const type_pointer = (void **)pointer;
		void *const new_pointer = std::realloc(*type_pointer, size);

		if(!new_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_allocate, function std::realloc failed");

			return true;
		}

		*type_pointer = new_pointer;
	
		return false;
	}

	void CPP_Utils::memory_free(void *pointer)
	{
		if(pointer)
		{
			void **const type_pointer = (void **)pointer;

			std::free(*type_pointer);
			*type_pointer = nullptr;
		}
	}

	bool CPP_Utils::memory_clear(void *const pointer, std::size_t size)
	{
		if(!pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_clear, the pointer is a null pointer");

			return true;
		}

		if(size == 0u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_clear, the size is zero");

			return true;
		}

		void *(*const volatile memset_pointer)(void *s, int c, size_t n) = std::memset;

		memset_pointer(pointer, 0, size);

		return false;
	}

	void CPP_Utils::default_error_callback
	(
		const char *const error_string,
		const char *const file,
		const std::int64_t line
	)
	{
		std::fprintf(stderr, "%s (File: %s, Line: %lld)...\n", error_string, file, (long long int)line);

		return;
	}

	bool CPP_Utils::set_error_callback(const error_callback_t callback_function)
	{
		if(!callback_function)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::set_error_callback, the callback_function is a null pointer");

			return true;
		}

		error_callback_function = callback_function;

		return false;
	}

	error_callback_t CPP_Utils::get_error_callback()
	{
		return error_callback_function;
	}

	void CPP_Utils::set_default_error_callback()
	{
		error_callback_function = default_error_callback;

		return;
	}

	void CPP_Utils::report_error
	(
		const char *const error_string,
		const char *const file,
		const std::int64_t line
	)
	{
		error_callback_function(error_string ? error_string : "Unknown error", file ? file : "Unknown file", line);

		return;
	}

	uint16_t CPP_Utils::get_operational_system()
	{
#if defined(_WIN32) || defined(_WIN64)
		return CPP_Utils::OPERATIONAL_SYSTEM_WINDOWS;
#elif defined(__ANDROID__)
		return CPP_Utils::OPERATIONAL_SYSTEM_ANDROID;
#elif defined(__linux__)
		const char *const is_wayland = std::getenv("WAYLAND_DISPLAY");
		const char *const is_x11 = std::getenv("DISPLAY");

		if(is_wayland)
		{
			if(is_x11)
			{
				return OPERATIONAL_SYSTEM_LINUX_WAYLAND_AND_XWAYLAND;
			}

			else
			{
				return OPERATIONAL_SYSTEM_LINUX_WAYLAND;
			}
		}

		else if(is_x11)
		{
			return OPERATIONAL_SYSTEM_LINUX_X11;
		}

		else
		{
			return OPERATIONAL_SYSTEM_LINUX_NO_GRAPHICS;
		}
#elif defined(TARGET_OS_OSX)
		return OPERATIONAL_SYSTEM_MACOS;
#elif defined(TARGET_OS_IOS)
		return OPERATIONAL_SYSTEM_IOS;
#else
		return OPERATIONAL_SYSTEM_UNKNOWN;
#endif
	}

	/*********************/
	/* Math-Utils class: */
	/*********************/

	bool Math_Utils::generic_summation
	(
		const void *const lower_bound,
		const void *const upper_bound,
		const void *(*const f)(const void *const i, const std::size_t f_element_size),
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!lower_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the lower_bound is a null pointer");

			return true;
		}

		if(!upper_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the upper_bound is a null pointer");

			return true;
		}

		if(!f)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the f is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_lower_bound = *(float *)lower_bound;
			float type_upper_bound = *(float *)upper_bound;
			float accumulator = 0.0f;
			float counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation type_lower_bound is greater than type_upper_bound");

				return true;
			}

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				float current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					float type_term = *(float *)term_pointer;
					float previous_accumulator = accumulator;
					accumulator += type_term;

					if(accumulator > FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is greater than FLT_MAX");

						return true;
					}

					if(accumulator < -FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is less than -FLT_MAX");

						return true;
					}

					if(previous_accumulator != 0.0f && type_term != 0.0f && accumulator == previous_accumulator && (previous_accumulator > 0.0f ? type_term > 0.0f : type_term < 0.0f))
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, overflow");

						return true;
					}
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_lower_bound = *(double *)lower_bound;
			double type_upper_bound = *(double *)upper_bound;
			double accumulator = 0.0;
			double counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation type_lower_bound is greater than type_upper_bound");

				return true;
			}

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				double current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					double type_term = *(double *)term_pointer;
					double previous_accumulator = accumulator;
					accumulator += type_term;

					if(accumulator > DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is greater than DBL_MAX");

						return true;
					}

					if(accumulator < -DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is less than -DBL_MAX");

						return true;
					}

					if(previous_accumulator != 0.0 && type_term != 0.0 && accumulator == previous_accumulator && (previous_accumulator > 0.0 ? type_term > 0.0 : type_term < 0.0))
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, overflow");

						return true;
					}
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_product
	(
		const void *const lower_bound,
		const void *const upper_bound,
		const void *(*const f)(const void *const i, const std::size_t f_element_size),
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!lower_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the lower_bound is a null pointer");

			return true;
		}

		if(!upper_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the upper_bound is a null pointer");

			return true;
		}

		if(!f)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the f is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_lower_bound = *(float *)lower_bound;
			float type_upper_bound = *(float *)upper_bound;
			float accumulator = 1.0f;
			float counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the type_lower_bound is greater than type_upper_bound");

				return true;
			}

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				float current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					float type_term = *(float *)term_pointer;
					accumulator *= type_term;

					if(accumulator > FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is greater than FLT_MAX");

						return true;
					}

					if(accumulator < -FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is less than -FLT_MAX");

						return true;
					}

					if(type_term != 0.0f && accumulator == 0.0f)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, overflow");

						return true;
					}
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_lower_bound = *(double *)lower_bound;
			double type_upper_bound = *(double *)upper_bound;
			double accumulator = 1.0;
			double counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, type_lower_bound is greater than type_upper_bound");

				return true;
			}

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				double current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					double type_term = *(double *)term_pointer;
					accumulator *= type_term;

					if(accumulator > DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is greater than DBL_MAX");

						return true;
					}

					if(accumulator < -DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is less than -DBL_MAX");

						return true;
					}

					if(type_term != 0.0 && accumulator == 0.0)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, overflow");

						return true;
					}
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_termial
	(
		const void *const value,
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!value)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the value is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_value = *(float *)value;
			float accumulator = 0.0f;
			float counter;

			if(type_value < 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the value is negative");

				return true;
			}

			for(counter = 1.0f; counter <= type_value; counter++)
			{
				accumulator += counter;

				if(accumulator > FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is greater than FLT_MAX");

					return true;
				}

				if(accumulator < -FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is less than -FLT_MAX");

					return true;
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_value = *(double *)value;
			double accumulator = 0.0;
			double counter;

			if(type_value < 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the value is negative");

				return true;
			}

			for(counter = 1.0; counter <= type_value; counter++)
			{
				accumulator += counter;

				if(accumulator > DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is greater than DBL_MAX");

					return true;
				}

				if(accumulator < -DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is less than -DBL_MAX");

					return true;
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_factorial
	(
		const void *const value,
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!value)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the value is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_value = *(float *)value;
			float accumulator = 1.0f;
			float counter;

			if(type_value < 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the type_value is negative");

				return true;
			}

			for(counter = 2.0f; counter <= type_value; counter++)
			{
				accumulator *= counter;

				if(accumulator > FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is greater than FLT_MAX");

					return true;
				}

				if(accumulator < -FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is less than -FLT_MAX");

					return true;
				}

				if(accumulator == 0.0f)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is equal to zero");

					return true;
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_value = *(double *)value;
			double accumulator = 1.0;
			double counter;

			if(type_value < 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the type_value is negative");

				return true;
			}

			for(counter = 2.0; counter <= type_value; counter++)
			{
				accumulator *= counter;

				if(accumulator > DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is greater than DBL_MAX");

					return true;
				}

				if(accumulator < -DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is less than -DBL_MAX");

					return true;
				}

				if(accumulator == 0.0)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is equal to zero");

					return true;
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_log_base
	(
		const void *const base,
		const void *const value,
		const std::size_t element_size,
		void *const result
	)
	{
		if(!base)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the base is a null pointer");

			return true;
		}

		if(!value)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the value is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_base = *(float *)base;
			float type_value = *(float *)value;

			if(type_base <= 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is less than or equal to zero");

				return true;
			}

			if(type_base == 1.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is equal to one");

				return true;
			}

			if(type_value <= 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_value is less than or equal to zero");

				return true;
			}

			*(float *)result = (float)(log((double)type_value) / log((double)type_base));
		}

		else if(element_size == 8u)
		{
			double type_base = *(double *)base;
			double type_value = *(double *)value;

			if(type_base <= 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is less than or equal to zero");

				return true;
			}

			if(type_base == 1.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is equal to one");

				return true;
			}

			if(type_value <= 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_value is less than or equal to zero");

				return true;
			}

			*(double *)result = log(type_value) / log(type_base);
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_kelvin_to_celsius
	(
		const void *const kelvin_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!kelvin_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_celsius, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_celsius, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float kelvin_value = *(float *)kelvin_value_pointer;
			*(float *)output = kelvin_value - 273.15f;
		}

		else if(element_size == 8u)
		{
			double kelvin_value = *(double *)kelvin_value_pointer;
			*(double *)output = kelvin_value - 273.15;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_celsius, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_kelvin_to_fahrenheit
	(
		const void *const kelvin_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!kelvin_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_fahrenheit, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_fahrenheit, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float kelvin_value = *(float *)kelvin_value_pointer;
			*(float *)output = kelvin_value * (9.0f / 5.0f) - 459.67f;
		}

		else if(element_size == 8u)
		{
			double kelvin_value = *(double *)kelvin_value_pointer;
			*(double *)output = kelvin_value * (9.0 / 5.0) - 459.67;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_fahrenheit, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_celsius_to_fahrenheit
	(
		const void *const celsius_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!celsius_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_fahrenheit, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_fahrenheit, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float celsius_value = *(float *)celsius_value_pointer;
			*(float *)output = celsius_value * (9.0f / 5.0f) + 32.0f;
		}

		else if(element_size == 8u)
		{
			double celsius_value = *(double *)celsius_value_pointer;
			*(double *)output = celsius_value * (9.0 / 5.0) + 32.0;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_fahrenheit, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_celsius_to_kelvin
	(
		const void *const celsius_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!celsius_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_kelvin, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_kelvin, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float celsius_value = *(float *)celsius_value_pointer;
			*(float *)output = celsius_value + 273.15f;
		}

		else if(element_size == 8u)
		{
			double celsius_value = *(double *)celsius_value_pointer;
			*(double *)output = celsius_value + 273.15;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_kelvin, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_fahrenheit_to_celsius
	(
		const void *const fahrenheit_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!fahrenheit_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_celsius, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_celsius, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float fahrenheit_value = *(float *)fahrenheit_value_pointer;
			*(float *)output = (fahrenheit_value - 32.0f) * (5.0f / 9.0f);
		}

		else if(element_size == 8u)
		{
			double fahrenheit_value = *(double *)fahrenheit_value_pointer;
			*(double *)output = (fahrenheit_value - 32.0) * (5.0 / 9.0);
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_celsius, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_fahrenheit_to_kelvin
	(
		const void *const fahrenheit_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!fahrenheit_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_kelvin, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_kelvin, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float fahrenheit_value = *(float *)fahrenheit_value_pointer;
			*(float *)output = (fahrenheit_value - 32.0f) * (5.0f / 9.0f) + 273.15f;
		}

		else if(element_size == 8u)
		{
			double fahrenheit_value = *(double *)fahrenheit_value_pointer;
			*(double *)output = (fahrenheit_value - 32.0) * (5.0 / 9.0) + 273.15;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_kelvin, the element_size is invalid");

			return true;
		}

		return false;
	}
}
