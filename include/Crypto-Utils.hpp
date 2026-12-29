/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_CRYPTO_UTILS_HPP
#define CPP_UTILS_CRYPTO_UTILS_HPP

/************************************************/
/* Import Error-Utils for macros and error API: */
/************************************************/

#include "Error-Utils.hpp"

/**************************/
/* Library importations:  */
/**************************/

#include <cstddef>
#include <cstdint>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Crypto-Utils main class: */
	class CPP_UTILS_API Crypto_Utils
	{
	private:
		/* Crypto-Utils function to report a system call error with its numeric error code. */
		static void report_system_error
		(
			const char *const function_name,
			const char *const call_name,
			const std::int64_t error_code
		);

	public:
		/*************************/
		/* Crypto-Utils functions: */
		/*************************/

		/* Crypto-Utils function to fill a buffer with cryptographically secure random bytes using RAND_priv_bytes. */
		static bool random_bytes(std::uint8_t *const buffer, const std::size_t size);

		/* Crypto-Utils function to generate a random 64-bit signed integer in the inclusive interval [minimum, maximum]. */
		static bool random_integer
		(
			const std::int64_t minimum,
			const std::int64_t maximum,
			std::int64_t *const output
		);
	};
}

#endif
