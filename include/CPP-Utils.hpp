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

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* C++-Utils main class: */
	class CPP_UTILS_API CPP_Utils
	{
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
