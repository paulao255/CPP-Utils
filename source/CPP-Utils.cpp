#ifndef CPP_UTILS_COMPILE
#include "../include/CPP-Utils.hpp"
#else
#include "CPP-Utils.hpp"
#endif
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>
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

/* C++-Utils namespace: */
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

	const std::uint8_t CPP_Utils::FLOAT_ROUNDING_MODE_NONE = 0u;
	const std::uint8_t CPP_Utils::FLOAT_ROUNDING_MODE_TOWARD_ZERO = 1u;
	const std::uint8_t CPP_Utils::FLOAT_ROUNDING_MODE_CEIL = 2u;
	const std::uint8_t CPP_Utils::FLOAT_ROUNDING_MODE_FLOOR = 3u;

	const std::uint64_t CPP_Utils::VERSION_FULL = 2026123001ull;
	const std::uint64_t CPP_Utils::VERSION_YEAR = 2026ull;
	const std::uint64_t CPP_Utils::VERSION_MONTH = 12ull;
	const std::uint64_t CPP_Utils::VERSION_DAY = 30ull;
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

#if defined(_WIN32) || defined(_WIN64)
	/* C++-Utils flag that indicates whether the Windows console was already initialized: */
	bool CPP_Utils::is_console_initialized = false;

	/* C++-Utils mutex that synchronizes the one-time Windows console initialization: */
	std::mutex CPP_Utils::console_mutex;
#endif

	/************************/
	/* C++-Utils functions: */
	/************************/

	/* C++-Utils function to report a system call error with its numeric error code: */
	void CPP_Utils::report_system_error
	(
		const char *const function_name,
		const char *const call_name,
		const std::int64_t error_code
	)
	{
		const std::size_t prefix_size =
			std::strlen("Error in function ") + std::strlen(function_name) +
			std::strlen(", function ") + std::strlen(call_name) +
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

		char *const error_buffer = (char *)std::malloc(prefix_size + error_size + 1u);

		if(!error_buffer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::report_system_error, function std::malloc failed");

			return;
		}

		std::sprintf(error_buffer, "Error in function %s, function %s failed, error code: %lld", function_name, call_name, (long long int)error_code);

		CPP_UTILS_REPORT_ERROR(error_buffer);

		std::free(error_buffer);

		return;
	}

	/* C++-Utils constructor that initializes the Windows console and stores the result: */
	CPP_Utils::CPP_Utils() : initialization_succeeded(false)
	{
#if defined(_WIN32) || defined(_WIN64)
		bool already_initialized = false;
		const char *failed_call = nullptr;
		std::int64_t error_code = 0;

		{
			std::lock_guard<std::mutex> lock(console_mutex);

			if(is_console_initialized)
			{
				already_initialized = true;
			}

			else
			{
				HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);

				if(hOut == INVALID_HANDLE_VALUE || !hOut)
				{
					failed_call = "GetStdHandle";
					error_code = (std::int64_t)GetLastError();
				}

				else
				{
					DWORD mode = 0u;

					if(!GetConsoleMode(hOut, &mode))
					{
						failed_call = "GetConsoleMode";
						error_code = (std::int64_t)GetLastError();
					}

					else
					{
						mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;

						if(!SetConsoleMode(hOut, mode))
						{
							failed_call = "SetConsoleMode";
							error_code = (std::int64_t)GetLastError();
						}

						else if(!SetConsoleOutputCP(CP_UTF8))
						{
							failed_call = "SetConsoleOutputCP";
							error_code = (std::int64_t)GetLastError();
						}

						else
						{
							is_console_initialized = true;
							initialization_succeeded = true;
						}
					}
				}
			}
		}

		if(already_initialized)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils, C++-Utils is already initialized");

			return;
		}

		if(failed_call)
		{
			report_system_error("CPP_Utils::CPP_Utils", failed_call, error_code);

			return;
		}
#endif

		initialization_succeeded = true;
	}

	/* C++-Utils function to check whether the constructor initialized successfully: */
	bool CPP_Utils::is_initialized() const noexcept
	{
		return initialization_succeeded;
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

	/* C++-Utils function to recursively create all directories in path: */
	bool CPP_Utils::directory_create(const std::filesystem::path &path)
	{
		if(path.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::directory_create, the path is empty");

			return true;
		}

		std::error_code error;

		std::filesystem::create_directories(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::directory_create", "std::filesystem::create_directories", (std::int64_t)error.value());

			return true;
		}

		const bool is_directory = std::filesystem::is_directory(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::directory_create", "std::filesystem::is_directory", (std::int64_t)error.value());

			return true;
		}

		if(!is_directory)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::directory_create, the path is not a directory");

			return true;
		}

		return false;
	}

	/* C++-Utils function to move or rename a file or directory (recursive for directories): */
	bool CPP_Utils::path_move(const std::filesystem::path &source, const std::filesystem::path &destination)
	{
		if(source.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_move, the source is empty");

			return true;
		}

		if(destination.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_move, the destination is empty");

			return true;
		}

		std::error_code error;
		const bool source_exists = std::filesystem::exists(source, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_move", "std::filesystem::exists", (std::int64_t)error.value());

			return true;
		}

		if(!source_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_move, the source path does not exist");

			return true;
		}

		std::filesystem::rename(source, destination, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_move", "std::filesystem::rename", (std::int64_t)error.value());

			return true;
		}

		const bool destination_exists = std::filesystem::exists(destination, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_move", "std::filesystem::exists", (std::int64_t)error.value());

			return true;
		}

		if(!destination_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_move, the destination path does not exist after moving");

			return true;
		}

		return false;
	}

	/* C++-Utils function to delete a file or an entire directory recursively: */
	bool CPP_Utils::path_remove(const std::filesystem::path &path)
	{
		if(path.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_remove, the path is empty");

			return true;
		}

		std::error_code error;
		const bool exists = std::filesystem::exists(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_remove", "std::filesystem::exists", (std::int64_t)error.value());

			return true;
		}

		if(!exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_remove, the path does not exist");

			return true;
		}

		const std::uintmax_t removed_count = std::filesystem::remove_all(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_remove", "std::filesystem::remove_all", (std::int64_t)error.value());

			return true;
		}

		if(removed_count == 0u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_remove, function std::filesystem::remove_all removed zero items");

			return true;
		}

		const bool still_exists = std::filesystem::exists(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_remove", "std::filesystem::exists", (std::int64_t)error.value());

			return true;
		}

		if(still_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_remove, the path still exists after removal");

			return true;
		}

		return false;
	}

	/* C++-Utils function to copy a file or an entire directory recursively, overwriting existing files: */
	bool CPP_Utils::path_copy(const std::filesystem::path &source, const std::filesystem::path &destination)
	{
		if(source.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_copy, the source is empty");

			return true;
		}

		if(destination.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_copy, the destination is empty");

			return true;
		}

		std::error_code error;
		const bool source_exists = std::filesystem::exists(source, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_copy", "std::filesystem::exists", (std::int64_t)error.value());

			return true;
		}

		if(!source_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_copy, the source path does not exist");

			return true;
		}

		const std::filesystem::copy_options options =
			std::filesystem::copy_options::recursive |
			std::filesystem::copy_options::overwrite_existing;

		std::filesystem::copy(source, destination, options, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_copy", "std::filesystem::copy", (std::int64_t)error.value());

			return true;
		}

		const bool destination_exists = std::filesystem::exists(destination, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_copy", "std::filesystem::exists", (std::int64_t)error.value());

			return true;
		}

		if(!destination_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_copy, the destination path does not exist after copying");

			return true;
		}

		return false;
	}

	/* C++-Utils function to check whether a file or directory exists at path, writing the result into exists: */
	bool CPP_Utils::get_path_exists(const std::filesystem::path &path, bool *const exists)
	{
		if(path.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::get_path_exists, the path is empty");

			return true;
		}

		if(!exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::get_path_exists, the exists is a null pointer");

			return true;
		}

		std::error_code error;
		const bool path_exists = std::filesystem::exists(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::get_path_exists", "std::filesystem::exists", (std::int64_t)error.value());

			return true;
		}

		*exists = path_exists;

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

	bool CPP_Utils::memory_allocate(void **const pointer, std::size_t size)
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

		void *const new_pointer = std::realloc(*pointer, size);

		if(!new_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::memory_allocate, function std::realloc failed");

			return true;
		}

		*pointer = new_pointer;

		return false;
	}

	void CPP_Utils::memory_free(void **const pointer)
	{
		if(pointer && *pointer)
		{
			std::free(*pointer);
			*pointer = nullptr;
		}

		return;
	}

	void CPP_Utils::memory_clear(void *const pointer, std::size_t size)
	{
		if(!pointer)
		{
			return;
		}

		if(size == 0u)
		{
			return;
		}

		void *(*const volatile memset_pointer)(void *s, int c, size_t n) = std::memset;

		memset_pointer(pointer, 0, size);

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

	/* C++-Utils function to validate a date (year, month and day), optionally allowing future dates: */
	bool CPP_Utils::validate_date
	(
		const std::int64_t year,
		const std::uint8_t month,
		const std::uint8_t day,
		const bool is_future_date_valid
	)
	{
		if(year < 1)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::validate_date, year is less than 1");

			return true;
		}

		if(month < 1u || month > 12u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::validate_date, month is less than 1u or greater than 12u");

			return true;
		}

		if(day < 1u || day > 31u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::validate_date, day is less than 1u or greater than 31u");

			return true;
		}

		else
		{
			const std::uint8_t days_in_month[12] =
			{
				31u,
				28u,
				31u,
				30u,
				31u,
				30u,
				31u,
				31u,
				30u,
				31u,
				30u,
				31u
			};

			std::uint8_t days_in_selected_month = days_in_month[month - 1u];

			if((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
			{
				if(month == 2u)
				{
					days_in_selected_month = 29u;
				}
			}

			if(day > days_in_selected_month)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::validate_date, day is greater than days in month");

				return true;
			}

			if(!is_future_date_valid)
			{
				struct std::tm current_date;

				if(get_current_time(&current_date))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::validate_date, function get_current_time failed");

					return true;
				}

				if(year > current_date.tm_year ||
					(year == current_date.tm_year && month > current_date.tm_mon) ||
					(year == current_date.tm_year && month == current_date.tm_mon && day > current_date.tm_mday))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::validate_date, date is greater than current date");

					return true;
				}
			}
		}

		return false;
	}

	/* C++-Utils function to open an URL in the default system browser: */
	bool CPP_Utils::url_open(const char *const url)
	{
		if(!url)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::url_open, URL is a null pointer");

			return true;
		}

		else
		{
#if defined(_WIN32) || defined(_WIN64)
			HINSTANCE result = ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL);

			if((INT_PTR)result <= 32)
			{
				report_system_error("CPP_Utils::url_open", "ShellExecuteA", (std::int64_t)(INT_PTR)result);

				return true;
			}
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
			pid_t pid = fork();

			if(pid == -1)
			{
				report_system_error("CPP_Utils::url_open", "fork", (std::int64_t)errno);

				return true;
			}

			if(!pid)
			{
				const char *arguments[3];

				arguments[1] = url;
				arguments[2] = nullptr;

#if defined(__linux__) || defined(__ANDROID__)
				arguments[0] = "xdg-open";
				execv("/usr/bin/xdg-open", (char *const *)arguments);
#elif defined(__APPLE__)
				arguments[0] = "open";
				execv("/usr/bin/open", (char *const *)arguments);
#endif
				_exit(1);
			}

			waitpid(pid, nullptr, 0);
#endif
		}

		return false;
	}

	/* C++-Utils function to sleep for the given seconds and milliseconds: */
	bool CPP_Utils::sleep(const std::uint32_t seconds, const std::uint16_t milliseconds)
	{
		if(!seconds && !milliseconds)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::sleep, seconds and milliseconds are both 0");

			return true;
		}

		if(milliseconds > 999u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::sleep, milliseconds is greater than 999u");

			return true;
		}

#if defined(_WIN32) || defined(_WIN64)
		if(seconds > (0xFFFFFFFFu - (std::uint32_t)milliseconds) / 1000u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::sleep, seconds is greater than (0xFFFFFFFF - milliseconds) / 1000u");

			return true;
		}

		Sleep((DWORD)seconds * 1000u + (DWORD)milliseconds);
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
		if(seconds > 0u && ::sleep(seconds) > 0)
		{
			report_system_error("CPP_Utils::sleep", "sleep", (std::int64_t)errno);

			return true;
		}

		if(milliseconds > 0u && usleep((useconds_t)(milliseconds * 1000u)) == -1)
		{
			report_system_error("CPP_Utils::sleep", "usleep", (std::int64_t)errno);

			return true;
		}
#endif

		return false;
	}

	/* C++-Utils function to read a single character from the standard input without waiting for enter: */
	bool CPP_Utils::scan_character(std::int32_t *const character_output)
	{
		if(!character_output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_character, the character_output is a null pointer");

			return true;
		}

		else
		{
#if defined(_WIN32) || defined(_WIN64)
			*character_output = _getch();
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
			struct termios old_terminal;

			if(tcgetattr(STDIN_FILENO, &old_terminal) == -1)
			{
				report_system_error("CPP_Utils::scan_character", "tcgetattr", (std::int64_t)errno);

				return true;
			}

			else
			{
				struct termios new_terminal = old_terminal;

				new_terminal.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
				new_terminal.c_cc[VMIN] = 1;
				new_terminal.c_cc[VTIME] = 0;

				if(tcsetattr(STDIN_FILENO, TCSANOW, &new_terminal) == -1)
				{
					report_system_error("CPP_Utils::scan_character", "tcsetattr", (std::int64_t)errno);

					return true;
				}

				else
				{
					char keyword;
					const ssize_t result = read(STDIN_FILENO, (void *)&keyword, 1u);

					if(!result)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_character, function read failed, EOF");

						if(tcsetattr(STDIN_FILENO, TCSANOW, &old_terminal) == -1)
						{
							report_system_error("CPP_Utils::scan_character", "tcsetattr", (std::int64_t)errno);
						}

						return true;
					}

					else if(result < 0)
					{
						const int read_error = errno;

						report_system_error("CPP_Utils::scan_character", "read", (std::int64_t)read_error);

						if(tcsetattr(STDIN_FILENO, TCSANOW, &old_terminal) == -1)
						{
							report_system_error("CPP_Utils::scan_character", "tcsetattr", (std::int64_t)errno);
						}

						return true;
					}

					else
					{
						if(tcsetattr(STDIN_FILENO, TCSANOW, &old_terminal) == -1)
						{
							report_system_error("CPP_Utils::scan_character", "tcsetattr", (std::int64_t)errno);

							return true;
						}

						*character_output = (std::int32_t)keyword;
					}
				}
			}
#endif
		}

		return false;
	}

	bool CPP_Utils::scan_password(char *const output, const std::size_t size, const bool print_asterisks)
	{
		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::scan_password, the output is a null pointer");

			return true;
		}

		if(size <= 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::scan_password, the size is too small");

			return true;
		}

		std::size_t length = 0u;

		while(1)
		{
			std::int32_t character = 0;

			if(scan_character(&character))
			{
				CPP_Utils cpp_utils;

				cpp_utils.memory_clear(output, size);

				return true;
			}

			if(character == '\n' || character == '\r')
			{
				output[length] = '\0';

				if(print_asterisks)
				{
					std::fputc('\n', stdout);
				}

				return false;
			}

			else if(character == 8 || character == 127)
			{
				if(length > 0u)
				{
					length--;
					output[length] = '\0';

					if(print_asterisks)
					{
						std::fputs("\b \b", stdout);
						std::fflush(stdout);
					}
				}
			}

#if defined(_WIN32) || defined(_WIN64)
			else if(character == 0 || character == 224)
			{
				std::int32_t extended_key = 0;

				if(scan_character(&extended_key))
				{
					CPP_Utils cpp_utils;

					cpp_utils.memory_clear(output, size);

					return true;
				}
			}
#endif
			else if(character >= 32 && character <= 126)
			{
				if(length + 1u >= size)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::scan_password, the passphrase is too long");

					CPP_Utils cpp_utils;

					cpp_utils.memory_clear(output, size);

					return true;
				}

				output[length++] = (char)character;

				if(print_asterisks)
				{
					std::fputc('*', stdout);
					std::fflush(stdout);
				}
			}
		}
	}

	char *CPP_Utils::read_file(const char *const path)
	{
		if(!path)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, the path is a null pointer");

			return nullptr;
		}

		else
		{
			std::FILE *const file = std::fopen(path, "rb");

			if(!file)
			{
				report_system_error("CPP_Utils::read_file", "fopen", (std::int64_t)errno);

				return nullptr;
			}

			else
			{
				if(std::fseek(file, 0L, SEEK_END))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, function fseek failed");

					if(std::fclose(file) == EOF)
					{
						report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);
					}

					return nullptr;
				}

				else
				{
					const long int size = std::ftell(file);

					if(size < 0L)
					{
						report_system_error("CPP_Utils::read_file", "ftell", (std::int64_t)errno);

						if(std::fclose(file) == EOF)
						{
							report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);
						}

						return nullptr;
					}

					else if(size == LONG_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, the file is too big");

						if(std::fclose(file) == EOF)
						{
							report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);
						}

						return nullptr;
					}

					else
					{
						const std::size_t file_size = (std::size_t)size;
						char *const buffer = (char *)std::malloc(file_size + 1u);

						if(!buffer)
						{
							CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, function std::malloc failed");

							if(std::fclose(file) == EOF)
							{
								report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);
							}

							return nullptr;
						}

						else
						{
							if(std::fseek(file, 0L, SEEK_SET))
							{
								CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, function fseek failed");

								std::free(buffer);

								if(std::fclose(file) == EOF)
								{
									report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);
								}

								return nullptr;
							}

							std::clearerr(file);

							if(std::fread((void *)buffer, 1u, file_size, file) != file_size)
							{
								CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, function fread failed");

								std::free(buffer);

								if(std::fclose(file) == EOF)
								{
									report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);
								}

								return nullptr;
							}

							buffer[file_size] = '\0';

							if(std::fclose(file) == EOF)
							{
								report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);

								std::free(buffer);

								return nullptr;
							}
						}

						return buffer;
					}
				}
			}
		}
	}

	/* C++-Utils function to write a prefix and a typed value into a newly allocated string: */
	char *CPP_Utils::string_write
	(
		const char *const prefix,
		const void *const value,
		const std::size_t element_size,
		const std::uint8_t type,
		const std::uint8_t float_precision,
		const std::uint8_t float_rounding_mode
	)
	{
		if(!prefix)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the prefix is a null pointer");

			return nullptr;
		}

		if(!value)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the value is a null pointer");

			return nullptr;
		}

		if(element_size == 0u || element_size > 8u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the element_size == 0u || element_size > 8u");

			return nullptr;
		}

		else if(type == TYPE_UNSIGNED_INTEGER)
		{
			if(element_size == 1u || element_size == 2u || element_size == 4u || element_size == 8u)
			{
				std::uint64_t type_value = 0u;
				std::uint64_t number_value;
				std::size_t number_size = 1u;

				if(element_size == 1u)
				{
					std::uint8_t exact_value = 0u;

					std::memcpy(&exact_value, value, sizeof(exact_value));
					type_value = exact_value;
				}

				else if(element_size == 2u)
				{
					std::uint16_t exact_value = 0u;

					std::memcpy(&exact_value, value, sizeof(exact_value));
					type_value = exact_value;
				}

				else if(element_size == 4u)
				{
					std::uint32_t exact_value = 0u;

					std::memcpy(&exact_value, value, sizeof(exact_value));
					type_value = exact_value;
				}

				else
				{
					std::memcpy(&type_value, value, sizeof(type_value));
				}

				number_value = type_value;

				while(number_value >= 10u)
				{
					number_value /= 10u;
					number_size++;
				}

				char *const output = (char *)std::malloc(std::strlen(prefix) + number_size + 1u);

				if(!output)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, function std::malloc failed");

					return nullptr;
				}

				std::sprintf(output, "%s%llu", prefix, (unsigned long long int)type_value);

				return output;
			}

			else
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the element_size is invalid");

				return nullptr;
			}
		}

		else if(type == TYPE_SIGNED_INTEGER)
		{
			if(element_size == 1u || element_size == 2u || element_size == 4u || element_size == 8u)
			{
				std::int64_t type_value = 0;
				std::uint64_t number_value;
				std::size_t number_size;

				if(element_size == 1u)
				{
					std::int8_t exact_value = 0;

					std::memcpy(&exact_value, value, sizeof(exact_value));
					type_value = exact_value;
				}

				else if(element_size == 2u)
				{
					std::int16_t exact_value = 0;

					std::memcpy(&exact_value, value, sizeof(exact_value));
					type_value = exact_value;
				}

				else if(element_size == 4u)
				{
					std::int32_t exact_value = 0;

					std::memcpy(&exact_value, value, sizeof(exact_value));
					type_value = exact_value;
				}

				else
				{
					std::memcpy(&type_value, value, sizeof(type_value));
				}

				number_value = (type_value < 0) ? (0ull - (std::uint64_t)type_value) : (std::uint64_t)type_value;
				number_size = (type_value < 0) ? 2u : 1u;

				while(number_value >= 10u)
				{
					number_value /= 10u;
					number_size++;
				}

				char *const output = (char *)std::malloc(std::strlen(prefix) + number_size + 1u);

				if(!output)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, function std::malloc failed");

					return nullptr;
				}

				std::sprintf(output, "%s%lld", prefix, (long long int)type_value);

				return output;
			}

			else
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the element_size is invalid");

				return nullptr;
			}
		}

		else if(type == TYPE_FLOAT)
		{
			if(element_size == 4u || element_size == 8u)
			{
				const double type_value = (element_size == 4u) ? (double)*(const float *)value : *(const double *)value;
				double adjusted_value = type_value;
				std::size_t integer_size = 1u;
				std::size_t dot_size = 1u;
				std::uint64_t temporary_value;

				if(float_precision > 15u)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the float_precision is higher than 15u");

					return nullptr;
				}

				if(float_rounding_mode > FLOAT_ROUNDING_MODE_FLOOR)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the float_rounding_mode is invalid");

					return nullptr;
				}

				if(float_rounding_mode == FLOAT_ROUNDING_MODE_NONE)
				{
					adjusted_value = type_value;
				}

				else if(float_rounding_mode == FLOAT_ROUNDING_MODE_TOWARD_ZERO)
				{
					const double scale = std::pow(10.0, (double)float_precision);

					adjusted_value = (type_value < 0.0) ? std::ceil(type_value * scale) / scale : std::floor(type_value * scale) / scale;
				}

				else if(float_rounding_mode == FLOAT_ROUNDING_MODE_CEIL)
				{
					const double scale = std::pow(10.0, (double)float_precision);

					adjusted_value = std::ceil(type_value * scale) / scale;
				}

				else if(float_rounding_mode == FLOAT_ROUNDING_MODE_FLOOR)
				{
					const double scale = std::pow(10.0, (double)float_precision);

					adjusted_value = std::floor(type_value * scale) / scale;
				}

				if(float_precision == 0u)
				{
					dot_size = 0u;
				}

				if(std::signbit(type_value))
				{
					integer_size++;
				}

				const double absolute_value = (adjusted_value < 0.0) ? -adjusted_value : adjusted_value;

				if(!(absolute_value < 18446744073709551616.0))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the float value is too big");

					return nullptr;
				}

				temporary_value = (std::uint64_t)absolute_value;

				while(temporary_value >= 10u)
				{
					temporary_value /= 10u;
					integer_size++;
				}

				char *const output = (char *)std::malloc(std::strlen(prefix) + integer_size + dot_size + (std::size_t)float_precision + 1u);

				if(!output)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, function std::malloc failed");

					return nullptr;
				}

				std::sprintf(output, "%s%.*f", prefix, (signed int)float_precision, adjusted_value);

				return output;
			}

			else
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the element_size is invalid");

				return nullptr;
			}
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the type is invalid");

			return nullptr;
		}
	}
}
