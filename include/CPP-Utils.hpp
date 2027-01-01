/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_CPP_UTILS_HPP
#define CPP_UTILS_CPP_UTILS_HPP

/************************************************/
/* Import Error-Utils for macros and error API: */
/************************************************/

#include "Error-Utils.hpp"

/**************************/
/* Library importations:  */
/**************************/

#include <cstddef>
#include <ctime>
#include <filesystem>
#if defined(_WIN32) || defined(_WIN64)
#include <mutex>
#endif

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* C++-Utils main class: */
	class CPP_UTILS_API CPP_Utils
	{
	private:
		/************************/
		/* C++-Utils functions: */
		/************************/

#if defined(_WIN32) || defined(_WIN64)
		/* C++-Utils flag that indicates whether the Windows console was already initialized (guarded by console_mutex). */
		static bool is_console_initialized;

		/* C++-Utils mutex that synchronizes the one-time Windows console initialization. */
		static std::mutex console_mutex;
#endif

		/* C++-Utils flag that indicates whether this object initialized successfully. */
		bool initialization_succeeded;

		/* C++-Utils function to report a system call error with its numeric error code. */
		static void report_system_error
		(
			const char *const function_name,
			const char *const call_name,
			const std::int64_t error_code
		);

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

		/* C++-Utils float rounding mode constant to not apply rounding. */
		static const std::uint8_t FLOAT_ROUNDING_MODE_NONE;

		/* C++-Utils float rounding mode constant to round toward zero. */
		static const std::uint8_t FLOAT_ROUNDING_MODE_TOWARD_ZERO;

		/* C++-Utils float rounding mode constant to round up (ceil). */
		static const std::uint8_t FLOAT_ROUNDING_MODE_CEIL;

		/* C++-Utils float rounding mode constant to round down (floor). */
		static const std::uint8_t FLOAT_ROUNDING_MODE_FLOOR;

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

		/* C++-Utils constructor that initializes the Windows console and stores the result. */
		CPP_Utils();

		/* C++-Utils function to check whether the constructor initialized successfully. */
		bool is_initialized() const noexcept;

		/* C++-Utils function to clear a pointer with zeros (clear memory). */
		static void memory_clear(void *const pointer, std::size_t size);

		/* C++-Utils function to allocate/reallocate memory for a void* variable (pass the address of the variable, &ptr). */
		static bool memory_allocate(void **const pointer, std::size_t size);

		/* C++-Utils function to free memory for a void* variable and set it to nullptr (pass the address of the variable, &ptr). */
		static void memory_free(void **const pointer);

		/* C++-Utils function to create a file in the path variable, with the content of content variable. */
		static bool file_create(const std::filesystem::path &path, const char *const content);

		/* C++-Utils function to recursively create all directories in path. */
		static bool directory_create(const std::filesystem::path &path);

		/* C++-Utils function to move or rename a file or directory (recursive for directories). */
		static bool path_move(const std::filesystem::path &source, const std::filesystem::path &destination);

		/* C++-Utils function to delete a file or an entire directory recursively. */
		static bool path_remove(const std::filesystem::path &path);

		/* C++-Utils function to copy a file or an entire directory recursively, overwriting existing files. */
		static bool path_copy(const std::filesystem::path &source, const std::filesystem::path &destination);

		/* C++-Utils function to check whether a file or directory exists at path, writing the result into exists. */
		static bool get_path_exists(const std::filesystem::path &path, bool *const exists);

		/* C++-Utils function to get the current time in standard struct tm format (tm_year since 1900, tm_mon 0-11) on the time_struct pointer. */
		static bool get_current_time(struct std::tm *const time_struct);

		/* C++-Utils function to clear the standard output. */
		static void clear_standard_output();

		/* C++-Utils function to clear the standard input; input functions read fd 0 / console directly and must not be mixed with stdio input on the same stream. */
		static void clear_standard_input();

		/* C++-Utils function to read characters until the enter key. */
		static bool scan_enter();

		/* C++-Utils function to get the current operational system returning it to the caller. */
		static std::uint16_t get_operational_system();

		/* C++-Utils function to validate a date (year, month and day), optionally allowing future dates. */
		static bool validate_date(const std::int64_t year, const std::uint8_t month, const std::uint8_t day, const bool is_future_date_valid);

		/* C++-Utils function to open an URL in the default system browser. */
		static bool url_open(const char *const url);

		/* C++-Utils function to sleep for the given seconds and milliseconds. */
		static bool sleep(const std::uint32_t seconds, const std::uint16_t milliseconds);

		/* C++-Utils function to read a single character from the standard input without waiting for enter. */
		static bool scan_character(std::int32_t *const character_output);

		/* C++-Utils function to read a password from standard input without echo, optionally masking with asterisks; on POSIX raw mode stays enabled for the whole entry and terminal settings are restored on exit or on SIGINT/SIGTERM/SIGHUP/SIGTSTP. */
		static bool scan_password(char *const output, const std::size_t size, const bool print_asterisks);

		/* C++-Utils function to read the entire contents of a file and return a null-terminated allocated buffer. */
		static char *read_file(const char *const path);

		/* C++-Utils function to write a prefix and a typed value (character, string, signed/unsigned integer or float) into a newly allocated string. */
		static char *string_write
		(
			const char *const prefix,
			const void *const value,
			const std::size_t element_size,
			const std::uint8_t type,
			const std::uint8_t float_precision,
			const std::uint8_t float_rounding_mode
		);

		/**********************************/
		/* C++-Utils memory handle class: */
		/**********************************/

		class CPP_UTILS_API memory_handle
		{
		private:
			/* C++-Utils memory handle pointer to the allocated memory. */
			void *pointer;

			/* C++-Utils memory handle size allocated in pointer. */
			std::size_t size;

		public:
			/* C++-Utils memory handle constructor that allocates initial_size bytes. */
			explicit memory_handle(std::size_t initial_size);

			/* C++-Utils memory handle destructor that frees the allocated memory. */
			~memory_handle();

			/* Disable copy constructor to prevent double-free. */
			memory_handle(const memory_handle &) = delete;

			/* Disable copy assignment operator to prevent double-free. */
			memory_handle &operator=(const memory_handle &) = delete;

			/* Move constructor (transfers memory ownership). */
			memory_handle(memory_handle &&other) noexcept;

			/* Move assignment operator (transfers memory ownership). */
			memory_handle &operator=(memory_handle &&other) noexcept;

			/**************************************/
			/* C++-Utils memory handle functions: */
			/**************************************/

			/* C++-Utils memory handle function to reallocate the pointer to a new size. */
			bool reallocate(std::size_t new_size);

			/* C++-Utils memory handle function to return the pointer allocated. */
			void *get_pointer() const noexcept;

			/* C++-Utils memory handle function to return the size in bytes allocated. */
			std::size_t get_size() const noexcept;
		};
	};
}

#endif
