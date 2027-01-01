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
#include <string>
#include <system_error>
#if defined(_WIN32) || defined(_WIN64)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <direct.h>
#include <conio.h>
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
#include <signal.h>
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#endif

namespace CPP_Utils
{

	static bool path_exists_with_symlinks
	(
		const std::filesystem::path &path,
		std::error_code &error
	)
	{
		const std::filesystem::file_status status = std::filesystem::symlink_status(path, error);

#if defined(_WIN32) || defined(_WIN64)
		if(error.value() == 2 || error.value() == 3)
#else
		if(error.value() == ENOENT || error.value() == ENOTDIR)
#endif
		{
			error.clear();

			return false;
		}

		return std::filesystem::exists(status);
	}

	static bool path_is_within
	(
		const std::filesystem::path &candidate,
		const std::filesystem::path &base
	)
	{
		std::error_code error;
		const std::filesystem::path canonical_base = std::filesystem::weakly_canonical(base, error);

		if(error)
		{
			return true;
		}

		const std::filesystem::path canonical_candidate = std::filesystem::weakly_canonical(candidate, error);

		if(error)
		{
			return true;
		}

		std::filesystem::path::const_iterator base_iterator = canonical_base.begin();
		std::filesystem::path::const_iterator candidate_iterator = canonical_candidate.begin();

		while(base_iterator != canonical_base.end())
		{
			if(candidate_iterator == canonical_candidate.end() || *candidate_iterator != *base_iterator)
			{
				return false;
			}

			++base_iterator;
			++candidate_iterator;
		}

		return true;
	}

	static bool append_password_character
	(
		char *const output,
		const std::size_t size,
		std::size_t *const length,
		const std::int32_t character,
		const bool print_asterisks
	)
	{
		if(character == '\n' || character == '\r')
		{
			return false;
		}

		if(character == 8 || character == 127)
		{
			if(*length > 0u)
			{
				(*length)--;
				CPP_Utils::memory_clear(output + *length, size - *length);
				output[*length] = '\0';

				if(print_asterisks)
				{
					std::fputs("\b \b", stdout);
					std::fflush(stdout);
				}
			}

			return false;
		}

		if(character >= 32 && character <= 255)
		{
			if(*length + 1u >= size)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_password, the passphrase is too long");

				return true;
			}

			output[(*length)++] = (char)character;

			if(print_asterisks)
			{
				std::fputc('*', stdout);
				std::fflush(stdout);
			}
		}

		return false;
	}

#if defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
	static void report_terminal_system_error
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

		char *const prefix = (char *)std::malloc(prefix_size + 1u);

		if(!prefix)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::report_terminal_system_error, function std::malloc failed");

			return;
		}

		std::sprintf(prefix, "Error in function %s, function %s failed, error code: ", function_name, call_name);

		char *const error_string = CPP_Utils::string_write
		(
			prefix,
			&error_code,
			sizeof(error_code),
			CPP_Utils::TYPE_SIGNED_INTEGER,
			0u,
			CPP_Utils::FLOAT_ROUNDING_MODE_NONE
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
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::report_terminal_system_error, the error string size is invalid");
		}

		std::free(error_string);

		return;
	}

	static struct termios terminal_saved_settings;
	static struct termios terminal_raw_settings;
	static struct sigaction terminal_old_handlers[5];
	static volatile sig_atomic_t terminal_settings_valid = 0;
	static volatile sig_atomic_t terminal_active = 0;

	static void terminal_signal_handler(const int signal_number)
	{
		int slot = -1;

		if(signal_number == SIGINT)
		{
			slot = 0;
		}

		else if(signal_number == SIGTERM)
		{
			slot = 1;
		}

		else if(signal_number == SIGHUP)
		{
			slot = 2;
		}

		else if(signal_number == SIGTSTP)
		{
			slot = 3;
		}

		else if(signal_number == SIGCONT)
		{
			slot = 4;
		}

		if(slot < 0)
		{
			return;
		}

		const struct sigaction previous = terminal_old_handlers[slot];

		if(previous.sa_handler == SIG_IGN)
		{
			if(terminal_active && terminal_settings_valid)
			{
				tcsetattr(STDIN_FILENO, TCSANOW, &terminal_raw_settings);
			}

			return;
		}

		if(slot == 4)
		{
			if(terminal_active && terminal_settings_valid)
			{
				tcsetattr(STDIN_FILENO, TCSANOW, &terminal_raw_settings);
			}
		}

		else if(terminal_settings_valid)
		{
			tcsetattr(STDIN_FILENO, TCSANOW, &terminal_saved_settings);
		}

		sigaction(signal_number, &previous, nullptr);
		raise(signal_number);

		return;
	}

	struct terminal_guard
	{
		bool active;

		terminal_guard() : active(false)
		{
		}

		~terminal_guard()
		{
			restore();

			return;
		}

		terminal_guard(const terminal_guard &) = delete;
		terminal_guard &operator=(const terminal_guard &) = delete;

		bool enter()
		{
			const int signals[5] = { SIGINT, SIGTERM, SIGHUP, SIGTSTP, SIGCONT };

			if(terminal_active)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::terminal_guard::enter, the terminal is already in raw mode");

				return true;
			}

			errno = 0;

			if(tcgetattr(STDIN_FILENO, &terminal_saved_settings) == -1)
			{
				report_terminal_system_error("CPP_Utils::terminal_guard::enter", "tcgetattr", (std::int64_t)errno);

				return true;
			}

			terminal_raw_settings = terminal_saved_settings;
			terminal_raw_settings.c_lflag &= (tcflag_t) ~(ICANON | ECHO | ECHOE | ECHOK | ECHONL | ISIG | IEXTEN);
			terminal_raw_settings.c_iflag &= (tcflag_t) ~(IXON | ICRNL);
			terminal_raw_settings.c_cc[VMIN] = 1;
			terminal_raw_settings.c_cc[VTIME] = 0;

			errno = 0;

			if(tcsetattr(STDIN_FILENO, TCSANOW, &terminal_raw_settings) == -1)
			{
				report_terminal_system_error("CPP_Utils::terminal_guard::enter", "tcsetattr", (std::int64_t)errno);

				return true;
			}

			terminal_settings_valid = 1;
			terminal_active = 1;

			for(int slot = 0; slot < 5; slot++)
			{
				struct sigaction action;

				std::memset(&action, 0, sizeof(action));
				action.sa_handler = terminal_signal_handler;
				sigemptyset(&action.sa_mask);
				action.sa_flags = 0;

				errno = 0;

				if(sigaction(signals[slot], &action, &terminal_old_handlers[slot]) == -1)
				{
					const std::int64_t error_code = (std::int64_t)errno;

					for(int installed = 0; installed < slot; installed++)
					{
						sigaction(signals[installed], &terminal_old_handlers[installed], nullptr);
					}

					terminal_settings_valid = 0;
					terminal_active = 0;
					tcsetattr(STDIN_FILENO, TCSANOW, &terminal_saved_settings);
					report_terminal_system_error("CPP_Utils::terminal_guard::enter", "sigaction", error_code);

					return true;
				}
			}

			active = true;

			return false;
		}

		void restore()
		{
			if(!active)
			{
				return;
			}

			const int signals[5] = { SIGINT, SIGTERM, SIGHUP, SIGTSTP, SIGCONT };

			terminal_settings_valid = 0;
			terminal_active = 0;

			for(int slot = 0; slot < 5; slot++)
			{
				sigaction(signals[slot], &terminal_old_handlers[slot], nullptr);
			}

			errno = 0;

			if(tcsetattr(STDIN_FILENO, TCSANOW, &terminal_saved_settings) == -1)
			{
				try
				{
					report_terminal_system_error("CPP_Utils::terminal_guard::restore", "tcsetattr", (std::int64_t)errno);
				}

				catch(...)
				{
				}
			}

			active = false;

			return;
		}
	};
#endif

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

	const std::uint64_t CPP_Utils::VERSION_FULL = 2027010101ull;
	const std::uint64_t CPP_Utils::VERSION_YEAR = 2027ull;
	const std::uint64_t CPP_Utils::VERSION_MONTH = 1ull;
	const std::uint64_t CPP_Utils::VERSION_DAY = 1ull;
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
	
	bool CPP_Utils::is_console_initialized = false;

	std::mutex CPP_Utils::console_mutex;
#endif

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

	CPP_Utils::CPP_Utils() : initialization_succeeded(false)
	{
#if defined(_WIN32) || defined(_WIN64)
		const char *failed_call = nullptr;
		std::int64_t error_code = 0;

		{
			std::lock_guard<std::mutex> lock(console_mutex);

			if(!is_console_initialized)
			{
				HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);

				if(hOut != INVALID_HANDLE_VALUE && hOut)
				{
					DWORD mode = 0u;

					if(GetConsoleMode(hOut, &mode))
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
					}
				}

				is_console_initialized = true;
			}
		}

		if(failed_call)
		{
			report_system_error("CPP_Utils::CPP_Utils", failed_call, error_code);
		}
#endif

		initialization_succeeded = true;
	}

	bool CPP_Utils::is_initialized() const noexcept
	{
		return initialization_succeeded;
	}

	bool CPP_Utils::file_create(const std::filesystem::path &path, const char *const content)
	{
		if(path.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::file_create, the path is empty");

			return true;
		}

		if(path.string().find('\0') != std::string::npos)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::file_create, the path contains a null character");

			return true;
		}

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

		#if defined(_WIN32) || defined(_WIN64)
		std::FILE *file = std::fopen(path.c_str(), L"w");
#else
		std::FILE *file = std::fopen(path.c_str(), "w");
#endif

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

		if(path_is_within(destination, source))
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_move, the destination is inside the source");

			return true;
		}

		std::error_code error;
		const bool source_exists = path_exists_with_symlinks(source, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_move", "std::filesystem::symlink_status", (std::int64_t)error.value());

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
			bool cross_device = false;

#if defined(_WIN32) || defined(_WIN64)
			cross_device = (error.value() == ERROR_NOT_SAME_DEVICE);
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
			cross_device = (error.value() == EXDEV);
#endif

			if(cross_device)
			{
				if(path_copy(source, destination))
				{
					return true;
				}

				if(path_remove(source))
				{
					return true;
				}
			}

			else
			{
				report_system_error("CPP_Utils::CPP_Utils::path_move", "std::filesystem::rename", (std::int64_t)error.value());

				return true;
			}
		}

		const bool destination_exists = path_exists_with_symlinks(destination, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_move", "std::filesystem::symlink_status", (std::int64_t)error.value());

			return true;
		}

		if(!destination_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_move, the destination path does not exist after moving");

			return true;
		}

		return false;
	}

	bool CPP_Utils::path_remove(const std::filesystem::path &path)
	{
		if(path.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_remove, the path is empty");

			return true;
		}

		std::error_code error;
		const bool exists = path_exists_with_symlinks(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_remove", "std::filesystem::symlink_status", (std::int64_t)error.value());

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

		const bool still_exists = path_exists_with_symlinks(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_remove", "std::filesystem::symlink_status", (std::int64_t)error.value());

			return true;
		}

		if(still_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_remove, the path still exists after removal");

			return true;
		}

		return false;
	}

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

		if(path_is_within(destination, source))
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_copy, the destination is inside the source");

			return true;
		}

		std::error_code error;
		const bool source_exists = path_exists_with_symlinks(source, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_copy", "std::filesystem::symlink_status", (std::int64_t)error.value());

			return true;
		}

		if(!source_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_copy, the source path does not exist");

			return true;
		}

		const std::filesystem::copy_options options =
			std::filesystem::copy_options::recursive |
			std::filesystem::copy_options::overwrite_existing |
			std::filesystem::copy_options::copy_symlinks;

		std::filesystem::copy(source, destination, options, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_copy", "std::filesystem::copy", (std::int64_t)error.value());

			return true;
		}

		const bool destination_exists = path_exists_with_symlinks(destination, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::path_copy", "std::filesystem::symlink_status", (std::int64_t)error.value());

			return true;
		}

		if(!destination_exists)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::CPP_Utils::path_copy, the destination path does not exist after copying");

			return true;
		}

		return false;
	}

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
		const bool path_exists = path_exists_with_symlinks(path, error);

		if(error)
		{
			report_system_error("CPP_Utils::CPP_Utils::get_path_exists", "std::filesystem::symlink_status", (std::int64_t)error.value());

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

	std::size_t CPP_Utils::memory_handle::get_size() const noexcept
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
#if defined(_WIN32) || defined(_WIN64)
		while(_kbhit())
		{
			const signed int characters = _getch();

			if(characters == EOF || characters == '\r' || characters == '\n')
			{
				return;
			}
		}
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
		char keyword;
		ssize_t result = read(STDIN_FILENO, &keyword, 1u);

		while(result > 0 && keyword != '\n')
		{
			result = read(STDIN_FILENO, &keyword, 1u);
		}
#endif

		return;
	}

	bool CPP_Utils::scan_enter()
	{
#if defined(_WIN32) || defined(_WIN64)
		signed int characters = _getch();

		while(characters != '\r' && characters != '\n' && characters != EOF)
		{
			characters = _getch();
		}

		if(characters == EOF)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_enter, function _getch failed, EOF");

			return true;
		}
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
		char keyword;
		ssize_t result = read(STDIN_FILENO, &keyword, 1u);
		bool found_newline = false;

		while(result > 0 && !found_newline)
		{
			found_newline = (keyword == '\n');

			if(!found_newline)
			{
				result = read(STDIN_FILENO, &keyword, 1u);
			}
		}

		if(result <= 0)
		{
			if(result < 0)
			{
				report_system_error("CPP_Utils::scan_enter", "read", (std::int64_t)errno);
			}

			else
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_enter, function read failed, EOF");
			}

			return true;
		}
#endif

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
#elif defined(TARGET_OS_OSX) && TARGET_OS_OSX
		return OPERATIONAL_SYSTEM_MACOS;
#elif defined(TARGET_OS_IOS) && TARGET_OS_IOS
		return OPERATIONAL_SYSTEM_IOS;
#else
		return OPERATIONAL_SYSTEM_UNKNOWN;
#endif
	}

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

				const std::int64_t current_year = (std::int64_t)current_date.tm_year + 1900;
				const std::uint8_t current_month = (std::uint8_t)(current_date.tm_mon + 1);

				if(year > current_year ||
					(year == current_year && month > current_month) ||
					(year == current_year && month == current_month && day > current_date.tm_mday))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::validate_date, date is greater than current date");

					return true;
				}
			}
		}

		return false;
	}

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
			int status_pipe[2] = { -1, -1 };

			if(pipe(status_pipe) == -1)
			{
				report_system_error("CPP_Utils::url_open", "pipe", (std::int64_t)errno);

				return true;
			}

			if(fcntl(status_pipe[1], F_SETFD, FD_CLOEXEC) == -1)
			{
				const std::int64_t error_code = (std::int64_t)errno;

				close(status_pipe[0]);
				close(status_pipe[1]);
				report_system_error("CPP_Utils::url_open", "fcntl", error_code);

				return true;
			}

			errno = 0;
			const pid_t pid = fork();

			if(pid == -1)
			{
				const std::int64_t error_code = (std::int64_t)errno;

				close(status_pipe[0]);
				close(status_pipe[1]);
				report_system_error("CPP_Utils::url_open", "fork", error_code);

				return true;
			}

			if(!pid)
			{
				const char *arguments[3];

				arguments[1] = url;
				arguments[2] = nullptr;

#if defined(__linux__) || defined(__ANDROID__)
				arguments[0] = "xdg-open";
#else
				arguments[0] = "open";
#endif
				close(status_pipe[0]);
				execvp(arguments[0], (char *const *)arguments);

				const int launch_error = errno;
				std::size_t written = 0u;
				bool write_failed = false;

				while(written < sizeof(launch_error) && !write_failed)
				{
					const ssize_t result = write(status_pipe[1], (const char *)&launch_error + written, sizeof(launch_error) - written);

					if(result > 0)
					{
						written += (std::size_t)result;
					}

					else if(result < 0 && errno == EINTR)
					{
						errno = 0;
					}

					else
					{
						write_failed = true;
					}
				}

				close(status_pipe[1]);
				_exit(1);
			}

			close(status_pipe[1]);
			int launch_error = 0;
			std::size_t read_size = 0u;
			bool read_failed = false;
			bool eof_found = false;

			while(read_size < sizeof(launch_error) && !read_failed && !eof_found)
			{
				const ssize_t result = read(status_pipe[0], (char *)&launch_error + read_size, sizeof(launch_error) - read_size);

				if(result > 0)
				{
					read_size += (std::size_t)result;
				}

				else if(result == 0)
				{
					eof_found = true;
				}

				else if(errno == EINTR)
				{
					errno = 0;
				}

				else
				{
					read_failed = true;
				}
			}

			const std::int64_t read_error = (std::int64_t)errno;

			close(status_pipe[0]);

			if(read_failed)
			{
				report_system_error("CPP_Utils::url_open", "read", read_error);

				return true;
			}

			if(read_size > 0u)
			{
				int status = 0;
				pid_t waited = -1;
				bool wait_failed = false;

				while(waited != pid && !wait_failed)
				{
					waited = waitpid(pid, &status, 0);

					if(waited != pid && errno != EINTR)
					{
						wait_failed = true;
					}
				}

				report_system_error("CPP_Utils::url_open", "execvp", (std::int64_t)launch_error);

				return true;
			}
#endif
		}

		return false;
	}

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
		struct timespec requested;
		struct timespec remaining;

		requested.tv_sec = (time_t)seconds;
		requested.tv_nsec = (long)milliseconds * 1000000L;
		remaining = requested;

		while(1)
		{
			errno = 0;

			if(nanosleep(&remaining, &remaining) == 0)
			{
				return false;
			}

			if(errno != EINTR)
			{
				report_system_error("CPP_Utils::sleep", "nanosleep", (std::int64_t)errno);

				return true;
			}
		}
#endif

		return false;
	}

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
			const signed int keyword = _getch();

			if(keyword == EOF)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_character, function _getch failed, EOF");

				return true;
			}

			*character_output = keyword;
#elif defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
			if(terminal_active)
			{
				unsigned char keyword = 0u;
				errno = 0;
				const ssize_t result = read(STDIN_FILENO, (void *)&keyword, 1u);

				if(result <= 0)
				{
					const std::int64_t error_code = (std::int64_t)errno;

					if(result == 0)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_character, function read failed, EOF");
					}

					else
					{
						report_system_error("CPP_Utils::scan_character", "read", error_code);
					}

					return true;
				}

				*character_output = (std::int32_t)keyword;

				return false;
			}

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
					unsigned char keyword;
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
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_password, the output is a null pointer");

			return true;
		}

		if(size <= 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_password, the size is too small");

			return true;
		}

		std::size_t length = 0u;

#if defined(__linux__) || defined(__ANDROID__) || defined(__APPLE__)
		terminal_guard guard;

		if(guard.enter())
		{
			CPP_Utils::memory_clear(output, size);

			return true;
		}

		while(1)
		{
			unsigned char keyword = 0u;
			errno = 0;
			const ssize_t result = read(STDIN_FILENO, (void *)&keyword, 1u);

			if(result <= 0)
			{
				const std::int64_t error_code = (std::int64_t)errno;

				guard.restore();
				CPP_Utils::memory_clear(output, size);

				if(result == 0)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::scan_password, function read failed, EOF");
				}

				else
				{
					report_system_error("CPP_Utils::scan_password", "read", error_code);
				}

				return true;
			}

			const std::int32_t character = (std::int32_t)keyword;

			if(append_password_character(output, size, &length, character, print_asterisks))
			{
				guard.restore();
				CPP_Utils::memory_clear(output, size);

				return true;
			}

			if(character == '\n' || character == '\r')
			{
				CPP_Utils::memory_clear(output + length, size - length);
				output[length] = '\0';
				guard.restore();

				std::fputc('\n', stdout);
				std::fflush(stdout);

				return false;
			}
		}
#else
		while(1)
		{
			std::int32_t character = 0;

			if(scan_character(&character))
			{
				CPP_Utils::memory_clear(output, size);

				return true;
			}

			if(character == 0 || character == 224)
			{
				std::int32_t extended_key = 0;

				if(scan_character(&extended_key))
				{
					CPP_Utils::memory_clear(output, size);

					return true;
				}
			}

			else
			{
				if(append_password_character(output, size, &length, character, print_asterisks))
				{
					CPP_Utils::memory_clear(output, size);

					return true;
				}

				if(character == '\n' || character == '\r')
				{
					CPP_Utils::memory_clear(output + length, size - length);
					output[length] = '\0';

					std::fputc('\n', stdout);
					std::fflush(stdout);

					return false;
				}
			}
		}
#endif
	}

	char *CPP_Utils::read_file(const char *const path)
	{
		if(!path)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, the path is a null pointer");

			return nullptr;
		}

		errno = 0;
		std::FILE *const file = std::fopen(path, "rb");

		if(!file)
		{
			report_system_error("CPP_Utils::read_file", "fopen", (std::int64_t)errno);

			return nullptr;
		}

		std::size_t capacity = 4096u;
		std::size_t size = 0u;
		char *buffer = (char *)std::malloc(capacity);

		if(!buffer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, function std::malloc failed");

			if(std::fclose(file) == EOF)
			{
				report_system_error("CPP_Utils::read_file", "fclose", (std::int64_t)errno);
			}

			return nullptr;
		}

		bool failed = false;
		bool eof_found = false;

		std::clearerr(file);

		while(!failed && !eof_found)
		{
			if(size == capacity)
			{
				if(capacity > (static_cast<std::size_t>(-1) - 1u) / 2u)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, the file is too big");

					failed = true;
				}

				else
				{
					char *const resized = (char *)std::realloc(buffer, capacity * 2u);

					if(!resized)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::read_file, function std::realloc failed");

						failed = true;
					}

					else
					{
						buffer = resized;
						capacity *= 2u;
					}
				}
			}

			if(!failed)
			{
				const std::size_t requested = capacity - size;
				errno = 0;
				const std::size_t bytes_read = std::fread(buffer + size, 1u, requested, file);

				size += bytes_read;

				if(std::ferror(file))
				{
					report_system_error("CPP_Utils::read_file", "std::fread", (std::int64_t)errno);

					failed = true;
				}

				else if(bytes_read < requested)
				{
					eof_found = true;
				}
			}
		}

		errno = 0;

		if(std::fclose(file) == EOF)
		{
			report_system_error("CPP_Utils::read_file", "std::fclose", (std::int64_t)errno);

			failed = true;
		}

		if(failed)
		{
			std::free(buffer);

			return nullptr;
		}

		buffer[size] = '\0';

		return buffer;
	}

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

		else if(type == TYPE_CHARACTER)
		{
			if(element_size != 1u)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the element_size is invalid");

				return nullptr;
			}

			char character = '\0';
			std::memcpy(&character, value, sizeof(character));
			char *const output = (char *)std::malloc(std::strlen(prefix) + 2u);

			if(!output)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, function std::malloc failed");

				return nullptr;
			}

			std::sprintf(output, "%s%c", prefix, character);

			return output;
		}

		else if(type == TYPE_STRING || type == TYPE_CHARACTER_POINTER)
		{
			if(element_size != sizeof(char *))
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the element_size is invalid");

				return nullptr;
			}

			const char *string_value = nullptr;
			std::memcpy(&string_value, value, sizeof(string_value));

			if(!string_value)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the string value is a null pointer");

				return nullptr;
			}

			char *const output = (char *)std::malloc(std::strlen(prefix) + std::strlen(string_value) + 1u);

			if(!output)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, function std::malloc failed");

				return nullptr;
			}

			std::sprintf(output, "%s%s", prefix, string_value);

			return output;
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
				double type_value = 0.0;
				double adjusted_value = 0.0;

				if(float_precision > PRECISION_MAXIMUM_RECOMMENDED)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the float_precision is higher than PRECISION_MAXIMUM_RECOMMENDED");

					return nullptr;
				}

				if(float_rounding_mode > FLOAT_ROUNDING_MODE_FLOOR)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the float_rounding_mode is invalid");

					return nullptr;
				}

				if(element_size == 4u)
				{
					float exact_value = 0.0f;

					std::memcpy(&exact_value, value, sizeof(exact_value));
					type_value = (double)exact_value;
				}

				else
				{
					std::memcpy(&type_value, value, sizeof(type_value));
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

				const double absolute_value = (adjusted_value < 0.0) ? -adjusted_value : adjusted_value;

				if(!(absolute_value < 18446744073709551616.0))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, the float value is too big");

					return nullptr;
				}

				const int required_size = std::snprintf(nullptr, 0u, "%s%.*f", prefix, (signed int)float_precision, adjusted_value);

				if(required_size < 0)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, function std::snprintf failed");

					return nullptr;
				}

				char *const output = (char *)std::malloc((std::size_t)required_size + 1u);

				if(!output)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::string_write, function std::malloc failed");

					return nullptr;
				}

				std::snprintf(output, (std::size_t)required_size + 1u, "%s%.*f", prefix, (signed int)float_precision, adjusted_value);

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
