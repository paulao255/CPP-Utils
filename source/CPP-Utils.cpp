#ifndef CPP_UTILS_COMPILE
#include "../include/CPP-Utils.hpp"
#else
#include "CPP-Utils.hpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

	const std::uint8_t CPP_Utils::MACHINE_BITS =
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || defined(__powerpc64__) || defined(__ppc64__)
		64u
#elif defined(_WIN32) || defined(__i386__) || defined(__arm__) || defined(ESP_PLATFORM) || defined(__386__)
		32u
#else
#error "Unknown architecture"
#endif
	;

	const std::uint64_t CPP_Utils::VERSION_FULL = 2026122803ull;
	const std::uint64_t CPP_Utils::VERSION_YEAR = 2026ull;
	const std::uint64_t CPP_Utils::VERSION_MONTH = 12ull;
	const std::uint64_t CPP_Utils::VERSION_DAY = 28ull;
	const std::uint64_t CPP_Utils::VERSION_REVISION = 3ull;

	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_UNKNOWN = 0u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_WINDOWS = 1u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_NO_GRAPHICS = 2u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_X11 = 3u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_WAYLAND = 4u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_LINUX_WAYLAND_AND_XWAYLAND = 5u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_MACOS = 6u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_ANDROID = 7u;
	const std::uint16_t CPP_Utils::OPERATIONAL_SYSTEM_IOS = 8u;

	/************************/
	/* C++-Utils functions: */
	/************************/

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
}
