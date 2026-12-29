#ifndef CPP_UTILS_COMPILE
#include "../include/Crypto-Utils.hpp"
#include "../include/CPP-Utils.hpp"
#else
#include "Crypto-Utils.hpp"
#include "CPP-Utils.hpp"
#endif
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <openssl/err.h>
#include <openssl/rand.h>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/*************************/
	/* Crypto-Utils functions: */
	/*************************/

	/* Crypto-Utils function to report a system call error with its numeric error code: */
	void Crypto_Utils::report_system_error
	(
		const char *const function_name,
		const char *const call_name,
		const std::int64_t error_code
	)
	{
		const char *const safe_function_name = function_name ? function_name : "CPP_Utils::Crypto_Utils::report_system_error";
		const char *const safe_call_name = call_name ? call_name : "Unknown call";
		const std::size_t prefix_size =
			std::strlen("Error in function ") + std::strlen(safe_function_name) +
			std::strlen(", function ") + std::strlen(safe_call_name) +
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
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::report_system_error, function std::malloc failed");

			return;
		}

		std::sprintf(prefix, "Error in function %s, function %s failed, error code: ", safe_function_name, safe_call_name);

		CPP_Utils cpp_utils;

		char *const error_string = cpp_utils.string_write
		(
			prefix,
			&error_code,
			sizeof(error_code),
			::CPP_Utils::CPP_Utils::TYPE_SIGNED_INTEGER,
			0u,
			::CPP_Utils::CPP_Utils::FLOAT_ROUNDING_MODE_NONE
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
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::report_system_error, the error string size is invalid");
		}

		std::free(error_string);

		return;
	}

	/* Crypto-Utils function to fill a buffer with cryptographically secure random bytes using RAND_priv_bytes: */
	bool Crypto_Utils::random_bytes(std::uint8_t *const buffer, const std::size_t size)
	{
		if(!buffer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::random_bytes, the buffer is a null pointer");

			return true;
		}

		if(size == 0u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::random_bytes, the size is zero");

			return true;
		}

		if(size > static_cast<std::size_t>(INT_MAX))
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::random_bytes, the size is greater than INT_MAX");

			return true;
		}

		else
		{
			ERR_clear_error();

			if(RAND_priv_bytes(buffer, static_cast<int>(size)) != 1)
			{
				const unsigned long error_code = ERR_get_error();
				const std::int64_t reported_code = (error_code != 0ul) ? (std::int64_t)error_code : -1;

				report_system_error("CPP_Utils::Crypto_Utils::random_bytes", "RAND_priv_bytes", reported_code);

				return true;
			}
		}

		return false;
	}

	/* Crypto-Utils function to generate a random 64-bit signed integer in the inclusive interval [minimum, maximum]: */
	bool Crypto_Utils::random_integer
	(
		const std::int64_t minimum,
		const std::int64_t maximum,
		std::int64_t *const output
	)
	{
		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::random_integer, the output is a null pointer");

			return true;
		}

		if(minimum > maximum)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::random_integer, the minimum is greater than the maximum");

			return true;
		}

		else
		{
			const std::uint64_t offset = (std::uint64_t)maximum - (std::uint64_t)minimum;

			while(1)
			{
				std::uint8_t bytes[8] = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
				std::uint64_t value = 0u;
				std::size_t index = 0u;

				if(random_bytes(bytes, sizeof(bytes)))
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::random_integer, function random_bytes failed");

					return true;
				}

				for(index = 0u; index < sizeof(bytes); index++)
				{
					value = (value << 8) | (std::uint64_t)bytes[index];
				}

				if(offset == UINT64_MAX)
				{
					*output = (std::int64_t)value;

					return false;
				}

				else
				{
					const std::uint64_t range = offset + 1u;
					const std::uint64_t limit = UINT64_MAX - (UINT64_MAX % range);

					if(value < limit)
					{
						*output = (std::int64_t)((std::uint64_t)minimum + (value % range));

						return false;
					}
				}
			}
		}
	}
}
