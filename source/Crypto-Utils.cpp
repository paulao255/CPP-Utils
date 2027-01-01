#if defined(__linux__) && !defined(_FILE_OFFSET_BITS)
#define _FILE_OFFSET_BITS 64
#endif
#ifndef CPP_UTILS_COMPILE
#include "../include/Crypto-Utils.hpp"
#include "../include/CPP-Utils.hpp"
#else
#include "Crypto-Utils.hpp"
#include "CPP-Utils.hpp"
#endif
#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <openssl/params.h>
#include <openssl/rand.h>
#if defined(_WIN32) || defined(_WIN64)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef O_NOFOLLOW
#define O_NOFOLLOW 0
#endif
#endif

namespace CPP_Utils
{
	static std::FILE *open_file_native
	(
		const std::filesystem::path &path,
		const char *const mode
	)
	{
#if defined(_WIN32) || defined(_WIN64)
		wchar_t wide_mode[8] = {};
		std::size_t index = 0u;

		while(mode[index] && index < 7u)
		{
			wide_mode[index] = (wchar_t)mode[index];
			index++;
		}

		return std::fopen(path.native().c_str(), wide_mode);
#else
		return std::fopen(path.c_str(), mode);
#endif
	}

	static std::FILE *open_exclusive_temporary_file
	(
		const std::filesystem::path &path,
		std::int64_t *const error_code
	)
	{
#if defined(_WIN32) || defined(_WIN64)
		HANDLE handle = CreateFileW
		(
			path.native().c_str(),
			GENERIC_READ | GENERIC_WRITE,
			0u,
			nullptr,
			CREATE_NEW,
			FILE_ATTRIBUTE_NORMAL,
			nullptr
		);

		if(handle == INVALID_HANDLE_VALUE)
		{
			*error_code = (std::int64_t)GetLastError();

			return nullptr;
		}

		const int descriptor = _open_osfhandle((intptr_t)handle, _O_RDWR | _O_BINARY);

		if(descriptor == -1)
		{
			const std::int64_t last_error = (std::int64_t)errno;

			CloseHandle(handle);
			*error_code = last_error;

			return nullptr;
		}

		std::FILE *file = _fdopen(descriptor, "w+b");

		if(!file)
		{
			const std::int64_t last_error = (std::int64_t)errno;

			_close(descriptor);
			*error_code = last_error;

			return nullptr;
		}

		if(_chmod(path.native().c_str(), _S_IREAD | _S_IWRITE) != 0)
		{
			const std::int64_t last_error = (std::int64_t)errno;

			std::fclose(file);
			*error_code = last_error;

			return nullptr;
		}

		return file;
#else
		errno = 0;
		const int descriptor = open(path.c_str(), O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW, S_IRUSR | S_IWUSR);

		if(descriptor == -1)
		{
			*error_code = (std::int64_t)errno;

			return nullptr;
		}

		if(fchmod(descriptor, S_IRUSR | S_IWUSR) == -1)
		{
			const std::int64_t last_error = (std::int64_t)errno;

			close(descriptor);
			*error_code = last_error;

			return nullptr;
		}

		std::FILE *file = fdopen(descriptor, "w+b");

		if(!file)
		{
			const std::int64_t last_error = (std::int64_t)errno;

			close(descriptor);
			*error_code = last_error;

			return nullptr;
		}

		return file;
#endif
	}

	struct file_guard
	{
		std::FILE *file;

		file_guard() : file(nullptr)
		{
		}

		~file_guard()
		{
			if(file)
			{
				std::fclose(file);
			}

			return;
		}

		file_guard(const file_guard &) = delete;
		file_guard &operator=(const file_guard &) = delete;
	};

	struct temporary_path_guard
	{
		std::string path;
		bool armed;

		temporary_path_guard() : path(), armed(false)
		{
		}

		~temporary_path_guard()
		{
			if(armed)
			{
				std::error_code cleanup_error;
				std::filesystem::remove(path, cleanup_error);
			}

			return;
		}

		temporary_path_guard(const temporary_path_guard &) = delete;
		temporary_path_guard &operator=(const temporary_path_guard &) = delete;
	};

	std::mutex Crypto_Utils::global_mutex;

	Crypto_Utils::Crypto_Utils()
		: cipher_algorithm(nullptr),
		  cipher_context(nullptr),
		  kdf(nullptr),
		  kdf_context(nullptr),
		  hkdf(nullptr),
		  hkdf_context(nullptr),
		  initialization_succeeded(false)
	{
		const char *failed_call = nullptr;
		std::int64_t reported_code = -1;

		{
			std::lock_guard<std::mutex> lock(global_mutex);

			ERR_clear_error();

			if(OPENSSL_init_crypto(OPENSSL_INIT_LOAD_CONFIG | OPENSSL_INIT_ADD_ALL_CIPHERS | OPENSSL_INIT_ADD_ALL_DIGESTS, nullptr) != 1)
			{
				failed_call = "OPENSSL_init_crypto";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else
			{
				cipher_algorithm = EVP_CIPHER_fetch(nullptr, "AES-256-GCM-SIV", nullptr);

				if(!cipher_algorithm)
				{
					failed_call = "EVP_CIPHER_fetch(AES-256-GCM-SIV)";
					reported_code = (std::int64_t)ERR_get_error();
				}
			}

			if(!failed_call)
			{
				cipher_context = EVP_CIPHER_CTX_new();

				if(!cipher_context)
				{
					failed_call = "EVP_CIPHER_CTX_new";
					reported_code = (std::int64_t)ERR_get_error();
				}
			}

			if(!failed_call)
			{
				kdf = EVP_KDF_fetch(nullptr, "ARGON2ID", nullptr);

				if(!kdf)
				{
					failed_call = "EVP_KDF_fetch(ARGON2ID)";
					reported_code = (std::int64_t)ERR_get_error();
				}
			}

			if(!failed_call)
			{
				kdf_context = EVP_KDF_CTX_new(kdf);

				if(!kdf_context)
				{
					failed_call = "EVP_KDF_CTX_new(ARGON2ID)";
					reported_code = (std::int64_t)ERR_get_error();
				}
			}

			if(!failed_call)
			{
				hkdf = EVP_KDF_fetch(nullptr, "HKDF", nullptr);

				if(!hkdf)
				{
					failed_call = "EVP_KDF_fetch(HKDF)";
					reported_code = (std::int64_t)ERR_get_error();
				}
			}

			if(!failed_call)
			{
				hkdf_context = EVP_KDF_CTX_new(hkdf);

				if(!hkdf_context)
				{
					failed_call = "EVP_KDF_CTX_new(HKDF)";
					reported_code = (std::int64_t)ERR_get_error();
				}
			}

			while(ERR_get_error() != 0ul)
			{
			}

			ERR_clear_error();
		}

		if(failed_call)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", failed_call, reported_code);

			return;
		}

		initialization_succeeded = true;

		return;
	}

	Crypto_Utils::~Crypto_Utils()
	{
		if(hkdf_context)
		{
			EVP_KDF_CTX_free(hkdf_context);
			hkdf_context = nullptr;
		}

		if(hkdf)
		{
			EVP_KDF_free(hkdf);
			hkdf = nullptr;
		}

		if(kdf_context)
		{
			EVP_KDF_CTX_free(kdf_context);
			kdf_context = nullptr;
		}

		if(kdf)
		{
			EVP_KDF_free(kdf);
			kdf = nullptr;
		}

		if(cipher_context)
		{
			EVP_CIPHER_CTX_free(cipher_context);
			cipher_context = nullptr;
		}

		if(cipher_algorithm)
		{
			EVP_CIPHER_free(cipher_algorithm);
			cipher_algorithm = nullptr;
		}

		initialization_succeeded = false;

		return;
	}

	bool Crypto_Utils::is_initialized() const noexcept
	{
		if(!cipher_algorithm || !cipher_context || !kdf || !kdf_context || !hkdf || !hkdf_context || !initialization_succeeded)
		{
			return false;
		}

		return true;
	}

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
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::report_system_error, the error string size is invalid");
		}

		std::free(error_string);

		return;
	}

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
			std::int64_t reported_code = -1;
			bool failed = false;

			{
				std::lock_guard<std::mutex> lock(global_mutex);

				ERR_clear_error();

				if(RAND_priv_bytes(buffer, static_cast<int>(size)) != 1)
				{
					const unsigned long error_code = ERR_get_error();

					reported_code = (error_code != 0ul) ? (std::int64_t)error_code : -1;
					failed = true;
				}

				while(ERR_get_error() != 0ul)
				{
				}
			}

			if(failed)
			{
				report_system_error("CPP_Utils::Crypto_Utils::random_bytes", "RAND_priv_bytes", reported_code);

				return true;
			}
		}

		return false;
	}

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

	void Crypto_Utils::write_u32_le(std::uint8_t *const output, const std::uint32_t value)
	{
		output[0] = (std::uint8_t)(value & 0xFFu);
		output[1] = (std::uint8_t)((value >> 8) & 0xFFu);
		output[2] = (std::uint8_t)((value >> 16) & 0xFFu);
		output[3] = (std::uint8_t)((value >> 24) & 0xFFu);

		return;
	}

	std::uint32_t Crypto_Utils::read_u32_le(const std::uint8_t *const input)
	{
		return (std::uint32_t)input[0] |
			((std::uint32_t)input[1] << 8) |
			((std::uint32_t)input[2] << 16) |
			((std::uint32_t)input[3] << 24);
	}

	void Crypto_Utils::write_u64_le(std::uint8_t *const output, const std::uint64_t value)
	{
		for(std::size_t index = 0u; index < 8u; index++)
		{
			output[index] = (std::uint8_t)((value >> (index * 8u)) & 0xFFu);
		}

		return;
	}

	std::uint64_t Crypto_Utils::read_u64_le(const std::uint8_t *const input)
	{
		std::uint64_t value = 0u;

		for(std::size_t index = 0u; index < 8u; index++)
		{
			value |= ((std::uint64_t)input[index] << (index * 8u));
		}

		return value;
	}

	bool Crypto_Utils::derive_argon2id_key
	(
		const char *const function_name,
		const char *const passphrase,
		const std::uint8_t *const salt,
		const std::uint32_t memcost,
		const std::uint32_t iter,
		const std::uint32_t lanes,
		std::uint8_t *const key
	)
	{
		if(!kdf_context)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::derive_argon2id_key, the KDF context is a null pointer");

			return true;
		}

		std::uint32_t version = ARGON2_VERSION;
		std::uint32_t early_clean = 1u;
		const OSSL_PARAM params[] =
		{
			OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ITER, (std::uint32_t *)&iter),
			OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_MEMCOST, (std::uint32_t *)&memcost),
			OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_LANES, (std::uint32_t *)&lanes),
			OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_VERSION, &version),
			OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_EARLY_CLEAN, &early_clean),
			OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_SALT, (void *)salt, SALT_SIZE),
			OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_PASSWORD, (void *)passphrase, std::strlen(passphrase)),
			OSSL_PARAM_construct_end()
		};

		std::int64_t reported_code = -1;
		bool failed = false;

		{
			std::scoped_lock lock(mutex, global_mutex);

			ERR_clear_error();

			if(EVP_KDF_derive(kdf_context, key, KEY_SIZE, params) != 1)
			{
				const unsigned long error_code = ERR_get_error();

				reported_code = (error_code != 0ul) ? (std::int64_t)error_code : -1;
				failed = true;
			}

			while(ERR_get_error() != 0ul)
			{
			}
		}

		if(failed)
		{
			report_system_error(function_name, "EVP_KDF_derive(ARGON2ID)", reported_code);

			OPENSSL_cleanse(key, KEY_SIZE);

			return true;
		}

		return false;
	}

	bool Crypto_Utils::derive_hkdf_key
	(
		const char *const function_name,
		const std::uint8_t *const master,
		const char *const info,
		std::uint8_t *const output
	)
	{
		if(!hkdf_context)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::derive_hkdf_key, the HKDF context is a null pointer");

			return true;
		}

		if(!info)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::derive_hkdf_key, the info is a null pointer");

			return true;
		}

		std::uint32_t mode = EVP_KDF_HKDF_MODE_EXTRACT_AND_EXPAND;
		const OSSL_PARAM params[] =
		{
			OSSL_PARAM_construct_utf8_string(OSSL_KDF_PARAM_DIGEST, (char *)"SHA256", 0),
			OSSL_PARAM_construct_uint(OSSL_KDF_PARAM_MODE, &mode),
			OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_KEY, (void *)master, KEY_SIZE),
			OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_INFO, (void *)info, std::strlen(info)),
			OSSL_PARAM_construct_end()
		};

		std::int64_t reported_code = -1;
		bool failed = false;

		{
			std::scoped_lock lock(mutex, global_mutex);

			ERR_clear_error();

			if(EVP_KDF_derive(hkdf_context, output, KEY_SIZE, params) != 1)
			{
				const unsigned long error_code = ERR_get_error();

				reported_code = (error_code != 0ul) ? (std::int64_t)error_code : -1;
				failed = true;
			}

			while(ERR_get_error() != 0ul)
			{
			}
		}

		if(failed)
		{
			report_system_error(function_name, "EVP_KDF_derive(HKDF)", reported_code);

			OPENSSL_cleanse(output, KEY_SIZE);

			return true;
		}

		return false;
	}

	bool Crypto_Utils::derive_keys
	(
		const char *const function_name,
		const char *const passphrase,
		const std::uint8_t *const salt,
		std::uint8_t *const file_key,
		std::uint8_t *const header_key
	)
	{
		std::uint8_t master[KEY_SIZE] = {};
		bool failed = false;

		if(derive_argon2id_key(function_name, passphrase, salt, ARGON2_MEMCOST, ARGON2_ITER, ARGON2_LANES, master))
		{
			failed = true;
		}

		else if(derive_hkdf_key(function_name, master, "cppcrypt/file-key", file_key))
		{
			failed = true;
		}

		else if(derive_hkdf_key(function_name, master, "cppcrypt/header-key", header_key))
		{
			failed = true;
		}

		OPENSSL_cleanse(master, sizeof(master));

		return failed;
	}

	bool Crypto_Utils::compute_key_commitment
	(
		const char *const function_name,
		const std::uint8_t *const file_key,
		const std::uint8_t *const salt,
		std::uint8_t *const commitment
	)
	{
		std::uint8_t combined[KEY_SIZE + SALT_SIZE] = {};
		unsigned int digest_size = 0u;
		std::int64_t reported_code = -1;
		bool failed = false;

		std::memcpy(combined, file_key, KEY_SIZE);
		std::memcpy(combined + KEY_SIZE, salt, SALT_SIZE);

		{
			std::lock_guard<std::mutex> lock(global_mutex);

			ERR_clear_error();

			const int result = EVP_Digest(combined, sizeof(combined), commitment, &digest_size, EVP_sha256(), nullptr);

			if(result != 1 || digest_size != COMMITMENT_SIZE)
			{
				const unsigned long error_code = ERR_get_error();

				reported_code = (error_code != 0ul) ? (std::int64_t)error_code : -1;
				failed = true;
			}

			while(ERR_get_error() != 0ul)
			{
			}
		}

		OPENSSL_cleanse(combined, sizeof(combined));

		if(failed)
		{
			report_system_error(function_name, "EVP_Digest(SHA256)", reported_code);

			return true;
		}

		return false;
	}

	void Crypto_Utils::build_header
	(
		std::uint8_t *const header,
		const std::uint8_t *const salt,
		const std::uint8_t *const base_nonce,
		const std::uint64_t original_size,
		const std::uint8_t *const commitment
	)
	{
		std::memcpy(header, MAGIC, MAGIC_SIZE);
		write_u64_le(header + VERSION_OFFSET, FORMAT_VERSION);
		header[KDF_OFFSET] = KDF_ARGON2ID;
		write_u32_le(header + MEMCOST_OFFSET, ARGON2_MEMCOST);
		header[ITER_OFFSET] = (std::uint8_t)ARGON2_ITER;
		header[LANES_OFFSET] = (std::uint8_t)ARGON2_LANES;
		write_u64_le(header + ORIGINAL_SIZE_OFFSET, original_size);
		std::memcpy(header + SALT_OFFSET, salt, SALT_SIZE);
		std::memcpy(header + COMMITMENT_OFFSET, commitment, COMMITMENT_SIZE);
		std::memcpy(header + NONCE_OFFSET, base_nonce, NONCE_SIZE);

		return;
	}

	bool Crypto_Utils::validate_header(const std::uint8_t *const header)
	{
		if(std::memcmp(header, MAGIC, MAGIC_SIZE) != 0)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::validate_header, invalid magic in the encrypted data");

			return true;
		}

		if(read_u64_le(header + VERSION_OFFSET) != FORMAT_VERSION)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::validate_header, unsupported format version");

			return true;
		}

		if(header[KDF_OFFSET] != KDF_ARGON2ID)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::validate_header, unsupported KDF identifier");

			return true;
		}

		if(read_u32_le(header + MEMCOST_OFFSET) != ARGON2_MEMCOST ||
			header[ITER_OFFSET] != ARGON2_ITER ||
			header[LANES_OFFSET] != ARGON2_LANES)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::validate_header, unsupported Argon2id parameters");

			return true;
		}

		return false;
	}

	bool Crypto_Utils::compute_header_mac
	(
		const char *const function_name,
		const std::uint8_t *const header_key,
		const std::uint8_t *const header,
		std::uint8_t *const mac
	)
	{
		const std::uint8_t zero_nonce[NONCE_SIZE] = {};
		std::uint8_t dummy = 0u;
		int length = 0;
		int final_length = 0;
		const char *failed_call = nullptr;
		std::int64_t reported_code = -1;

		{
			std::scoped_lock lock(mutex, global_mutex);

			ERR_clear_error();

			if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
				EVP_EncryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
				EVP_EncryptInit_ex(cipher_context, nullptr, nullptr, header_key, zero_nonce) != 1)
			{
				failed_call = "EVP_EncryptInit_ex(header)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(EVP_EncryptUpdate(cipher_context, nullptr, &length, header, (int)HEADER_SIZE) != 1 ||
				EVP_EncryptFinal_ex(cipher_context, &dummy, &final_length) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_GET_TAG, (int)MAC_SIZE, mac) != 1)
			{
				failed_call = "EVP_EncryptFinal_ex(header)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			while(ERR_get_error() != 0ul)
			{
			}
		}

		if(failed_call)
		{
			report_system_error(function_name, failed_call, reported_code);

			return true;
		}

		return false;
	}

	bool Crypto_Utils::verify_header_mac
	(
		const char *const function_name,
		const std::uint8_t *const header_key,
		const std::uint8_t *const header,
		const std::uint8_t *const mac
	)
	{
		const std::uint8_t zero_nonce[NONCE_SIZE] = {};
		std::uint8_t dummy = 0u;
		int length = 0;
		int final_length = 0;
		const char *failed_call = nullptr;
		std::int64_t reported_code = -1;
		bool authentication_failed = false;

		{
			std::scoped_lock lock(mutex, global_mutex);

			ERR_clear_error();

			if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
				EVP_DecryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
				EVP_DecryptInit_ex(cipher_context, nullptr, nullptr, header_key, zero_nonce) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_TAG, (int)MAC_SIZE, (void *)mac) != 1)
			{
				failed_call = "EVP_DecryptInit_ex(header)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(EVP_DecryptUpdate(cipher_context, nullptr, &length, header, (int)HEADER_SIZE) != 1 ||
				EVP_DecryptFinal_ex(cipher_context, &dummy, &final_length) != 1)
			{
				authentication_failed = true;
			}

			while(ERR_get_error() != 0ul)
			{
			}
		}

		if(failed_call)
		{
			report_system_error(function_name, failed_call, reported_code);

			return true;
		}

		if(authentication_failed)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::verify_header_mac, authentication failed (wrong passphrase or corrupted header)");

			return true;
		}

		return false;
	}

	void Crypto_Utils::make_chunk_nonce
	(
		const std::uint8_t *const base_nonce,
		const std::uint32_t chunk_index,
		std::uint8_t *const nonce
	)
	{
		std::uint8_t counter[8] = {};

		write_u64_le(counter, (std::uint64_t)chunk_index);

		for(std::size_t index = 0u; index < 4u; index++)
		{
			nonce[index] = base_nonce[index];
		}

		for(std::size_t index = 4u; index < NONCE_SIZE; index++)
		{
			nonce[index] = (std::uint8_t)(base_nonce[index] ^ counter[index - 4u]);
		}

		return;
	}

	void Crypto_Utils::build_chunk_aad
	(
		const std::uint8_t *const header,
		const std::uint8_t *const header_mac,
		const std::uint32_t chunk_index,
		const std::uint32_t record_size,
		const std::uint8_t is_eof,
		std::uint8_t *const aad
	)
	{
		std::memcpy(aad, header, HEADER_SIZE);
		std::memcpy(aad + HEADER_SIZE, header_mac, MAC_SIZE);
		write_u32_le(aad + HEADER_WITH_MAC_SIZE, chunk_index);
		write_u32_le(aad + HEADER_WITH_MAC_SIZE + 4u, record_size);
		aad[AAD_SIZE - 1u] = is_eof ? 1u : 0u;

		return;
	}

	bool Crypto_Utils::encrypt_chunk
	(
		const char *const function_name,
		const std::uint8_t *const file_key,
		const std::uint8_t *const nonce,
		const std::uint8_t *const aad,
		const std::uint8_t *const plain,
		const std::size_t plain_size,
		std::uint8_t *const output
	)
	{
		int length = 0;
		int final_length = 0;
		const char *failed_call = nullptr;
		std::int64_t reported_code = -1;

		{
			std::scoped_lock lock(mutex, global_mutex);

			ERR_clear_error();

			if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
				EVP_EncryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
				EVP_EncryptInit_ex(cipher_context, nullptr, nullptr, file_key, nonce) != 1)
			{
				failed_call = "EVP_EncryptInit_ex(chunk)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(EVP_EncryptUpdate(cipher_context, nullptr, &length, aad, (int)AAD_SIZE) != 1)
			{
				failed_call = "EVP_EncryptUpdate(AAD)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(plain_size > 0u && EVP_EncryptUpdate(cipher_context, output, &length, plain, (int)plain_size) != 1)
			{
				failed_call = "EVP_EncryptUpdate(chunk)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(EVP_EncryptFinal_ex(cipher_context, output + plain_size, &final_length) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_GET_TAG, (int)TAG_SIZE, output + plain_size) != 1)
			{
				failed_call = "EVP_EncryptFinal_ex(chunk)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			while(ERR_get_error() != 0ul)
			{
			}
		}

		if(failed_call)
		{
			report_system_error(function_name, failed_call, reported_code);

			return true;
		}

		return false;
	}

	bool Crypto_Utils::decrypt_chunk
	(
		const char *const function_name,
		const std::uint8_t *const file_key,
		const std::uint8_t *const nonce,
		const std::uint8_t *const aad,
		const std::uint8_t *const cipher,
		const std::size_t cipher_size,
		std::uint8_t *const output
	)
	{
		const std::size_t plaintext_size = cipher_size - TAG_SIZE;
		std::uint8_t dummy = 0u;
		int length = 0;
		int final_length = 0;
		const char *failed_call = nullptr;
		std::int64_t reported_code = -1;
		bool authentication_failed = false;

		{
			std::scoped_lock lock(mutex, global_mutex);

			ERR_clear_error();

			if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
				EVP_DecryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
				EVP_DecryptInit_ex(cipher_context, nullptr, nullptr, file_key, nonce) != 1 ||
				EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_TAG, (int)TAG_SIZE, (void *)(cipher + plaintext_size)) != 1)
			{
				failed_call = "EVP_DecryptInit_ex(chunk)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(EVP_DecryptUpdate(cipher_context, nullptr, &length, aad, (int)AAD_SIZE) != 1)
			{
				failed_call = "EVP_DecryptUpdate(AAD)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(plaintext_size > 0u && EVP_DecryptUpdate(cipher_context, output, &length, cipher, (int)plaintext_size) != 1)
			{
				failed_call = "EVP_DecryptUpdate(chunk)";
				reported_code = (std::int64_t)ERR_get_error();
			}

			else if(EVP_DecryptFinal_ex(cipher_context, output ? (output + plaintext_size) : &dummy, &final_length) != 1)
			{
				authentication_failed = true;
			}

			while(ERR_get_error() != 0ul)
			{
			}
		}

		if(failed_call)
		{
			report_system_error(function_name, failed_call, reported_code);

			return true;
		}

		if(authentication_failed)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_chunk, authentication failed (wrong passphrase or corrupted data)");

			return true;
		}

		return false;
	}

	std::string Crypto_Utils::make_temporary_path(const char *const path)
	{
		std::uint8_t random_suffix[8] = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
		std::string temporary_path = path;
		static const char hex_digits[] = "0123456789abcdef";

		if(random_bytes(random_suffix, sizeof(random_suffix)))
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::make_temporary_path, function random_bytes failed");

			return std::string();
		}

		temporary_path += ".cppcrypt.";

		for(std::size_t index = 0u; index < sizeof(random_suffix); index++)
		{
			temporary_path += hex_digits[(random_suffix[index] >> 4) & 0x0Fu];
			temporary_path += hex_digits[random_suffix[index] & 0x0Fu];
		}

		return temporary_path;
	}

	bool Crypto_Utils::finalize_temporary_file
	(
		const char *const function_name,
		const std::string &temporary_path,
		const char *const target_path
	)
	{
		const std::filesystem::path target(target_path);
		std::error_code status_error;
		const std::filesystem::file_status target_status = std::filesystem::symlink_status(target, status_error);
		std::filesystem::perms original_permissions = std::filesystem::perms::owner_read | std::filesystem::perms::owner_write;
		bool has_original_permissions = false;

		if(!status_error && std::filesystem::exists(target_status))
		{
			original_permissions = target_status.permissions();
			has_original_permissions = true;
		}

		std::int64_t replace_error = 0;

#if defined(_WIN32) || defined(_WIN64)
		if(!MoveFileExW(std::filesystem::path(temporary_path).native().c_str(), target.native().c_str(), MOVEFILE_REPLACE_EXISTING))
		{
			replace_error = (std::int64_t)GetLastError();
		}
#else
		std::error_code rename_error;
		std::filesystem::rename(temporary_path, target, rename_error);

		if(rename_error)
		{
			replace_error = (std::int64_t)rename_error.value();
		}
#endif

		if(replace_error)
		{
			report_system_error(function_name, "atomic replace", replace_error);

			std::error_code cleanup_error;
			std::filesystem::remove(temporary_path, cleanup_error);

			return true;
		}

		if(has_original_permissions)
		{
			std::error_code permission_error;
			std::filesystem::permissions(target, original_permissions, std::filesystem::perm_options::replace, permission_error);

			if(permission_error)
			{
				report_system_error(function_name, "std::filesystem::permissions", (std::int64_t)permission_error.value());
			}
		}

		return false;
	}

	bool Crypto_Utils::encrypt_file(const char *const file, const char *const passphrase)
	{
		constexpr const char *function_name = "CPP_Utils::Crypto_Utils::encrypt_file";

		if(!is_initialized())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, Crypto_Utils is not initialized");

			return true;
		}

		if(!file)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, the file is a null pointer");

			return true;
		}

		if(!passphrase)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, the passphrase is a null pointer");

			return true;
		}

		if(passphrase[0] == '\0')
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, the passphrase is an empty string");

			return true;
		}

		const std::filesystem::path input_path(file);

		if(input_path.extension() == EXTENSION)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, the file is already encrypted (.cppcrypt)");

			return true;
		}

		errno = 0;
		file_guard input_guard;

		input_guard.file = open_file_native(input_path, "rb");

		if(!input_guard.file)
		{
			report_system_error(function_name, "std::fopen(input)", (std::int64_t)errno);

			return true;
		}

		errno = 0;
#if defined(_WIN32) || defined(_WIN64)
		const int seek_end_result = _fseeki64(input_guard.file, 0LL, SEEK_END);
#else
		const int seek_end_result = fseeko(input_guard.file, 0, SEEK_END);
#endif

		if(seek_end_result != 0)
		{
			report_system_error(function_name, "fseeko(input)", (std::int64_t)errno);

			return true;
		}

#if defined(_WIN32) || defined(_WIN64)
		const std::int64_t file_end = _ftelli64(input_guard.file);
#else
		const std::int64_t file_end = (std::int64_t)ftello(input_guard.file);
#endif

		if(file_end < 0)
		{
			report_system_error(function_name, "ftello(input)", (std::int64_t)errno);

			return true;
		}

		errno = 0;
#if defined(_WIN32) || defined(_WIN64)
		const int seek_set_result = _fseeki64(input_guard.file, 0LL, SEEK_SET);
#else
		const int seek_set_result = fseeko(input_guard.file, 0, SEEK_SET);
#endif

		if(seek_set_result != 0)
		{
			report_system_error(function_name, "fseeko(input)", (std::int64_t)errno);

			return true;
		}

		const std::uint64_t original_size = (std::uint64_t)file_end;
		const std::string output_path = input_path.string() + EXTENSION;
		std::uint8_t salt[SALT_SIZE] = {};
		std::uint8_t base_nonce[NONCE_SIZE] = {};
		std::uint8_t header[HEADER_SIZE] = {};
		std::uint8_t header_mac[MAC_SIZE] = {};
		std::uint8_t commitment[COMMITMENT_SIZE] = {};
		std::uint8_t file_key[KEY_SIZE] = {};
		std::uint8_t header_key[KEY_SIZE] = {};

		if(random_bytes(salt, sizeof(salt)) || random_bytes(base_nonce, sizeof(base_nonce)))
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, function random_bytes failed");


			return true;
		}

		if(derive_keys(function_name, passphrase, salt, file_key, header_key) ||
			compute_key_commitment(function_name, file_key, salt, commitment))
		{
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		build_header(header, salt, base_nonce, original_size, commitment);

		if(compute_header_mac(function_name, header_key, header, header_mac))
		{
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		const std::string temporary_path = make_temporary_path(output_path.c_str());

		if(temporary_path.empty())
		{
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		temporary_path_guard temp_guard;

		temp_guard.path = temporary_path;
		temp_guard.armed = true;

		std::int64_t open_error = 0;
		file_guard output_guard;

		output_guard.file = open_exclusive_temporary_file(std::filesystem::path(temporary_path), &open_error);

		if(!output_guard.file)
		{
			report_system_error(function_name, "open(output)", open_error);

			temp_guard.armed = false;
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		std::uint8_t plain[CHUNK_SIZE] = {};
		std::uint8_t cipher[CHUNK_SIZE + TAG_SIZE] = {};
		std::uint32_t chunk_index = 0u;
		std::uint64_t remaining = original_size;
		bool failed = false;

		if(std::fwrite(header, 1u, HEADER_SIZE, output_guard.file) != HEADER_SIZE ||
			std::fwrite(header_mac, 1u, MAC_SIZE, output_guard.file) != MAC_SIZE)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, function std::fwrite failed for header");

			failed = true;
		}

		while(!failed && remaining > 0u)
		{
			const std::size_t to_read = (std::size_t)std::min<std::uint64_t>(CHUNK_SIZE, remaining);
			errno = 0;
			const std::size_t read_bytes = std::fread(plain, 1u, to_read, input_guard.file);

			if(std::ferror(input_guard.file))
			{
				report_system_error(function_name, "std::fread", (std::int64_t)errno);

				failed = true;
			}

			else if(read_bytes != to_read)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, the input file changed while reading");

				failed = true;
			}

			else if(chunk_index == MAX_CHUNKS)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, too many chunks in the input file");

				failed = true;
			}

			else
			{
				std::uint8_t nonce[NONCE_SIZE] = {};
				std::uint8_t aad[AAD_SIZE] = {};
				std::uint8_t prefix[RECORD_PREFIX_SIZE] = {};

				write_u32_le(prefix, (std::uint32_t)read_bytes);
				make_chunk_nonce(base_nonce, chunk_index, nonce);
				build_chunk_aad(header, header_mac, chunk_index, (std::uint32_t)read_bytes, 0u, aad);

				if(encrypt_chunk(function_name, file_key, nonce, aad, plain, read_bytes, cipher))
				{
					failed = true;
				}

				else if(std::fwrite(prefix, 1u, RECORD_PREFIX_SIZE, output_guard.file) != RECORD_PREFIX_SIZE ||
					std::fwrite(cipher, 1u, read_bytes + TAG_SIZE, output_guard.file) != read_bytes + TAG_SIZE)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, function std::fwrite failed for chunk");

					failed = true;
				}

				else
				{
					chunk_index++;
					remaining -= read_bytes;
					OPENSSL_cleanse(plain, read_bytes);
				}
			}
		}

		if(!failed)
		{
			std::uint8_t nonce[NONCE_SIZE] = {};
			std::uint8_t aad[AAD_SIZE] = {};
			std::uint8_t eof_tag[TAG_SIZE] = {};
			std::uint8_t prefix[RECORD_PREFIX_SIZE] = {0u, 0u, 0u, 0u};

			make_chunk_nonce(base_nonce, chunk_index, nonce);
			build_chunk_aad(header, header_mac, chunk_index, 0u, 1u, aad);

			if(encrypt_chunk(function_name, file_key, nonce, aad, nullptr, 0u, eof_tag))
			{
				failed = true;
			}

			else if(std::fwrite(prefix, 1u, RECORD_PREFIX_SIZE, output_guard.file) != RECORD_PREFIX_SIZE ||
				std::fwrite(eof_tag, 1u, TAG_SIZE, output_guard.file) != TAG_SIZE)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, function std::fwrite failed for EOF tag");

				failed = true;
			}

			OPENSSL_cleanse(eof_tag, sizeof(eof_tag));
		}

		errno = 0;

		if(std::fclose(input_guard.file) == EOF)
		{
			report_system_error(function_name, "std::fclose(input)", (std::int64_t)errno);

			failed = true;
		}

		input_guard.file = nullptr;

		errno = 0;

		if(std::fclose(output_guard.file) == EOF)
		{
			report_system_error(function_name, "std::fclose(output)", (std::int64_t)errno);

			failed = true;
		}

		output_guard.file = nullptr;

		OPENSSL_cleanse(salt, sizeof(salt));
		OPENSSL_cleanse(base_nonce, sizeof(base_nonce));
		OPENSSL_cleanse(file_key, sizeof(file_key));
		OPENSSL_cleanse(header_key, sizeof(header_key));
		OPENSSL_cleanse(plain, sizeof(plain));
		OPENSSL_cleanse(cipher, sizeof(cipher));

		if(failed)
		{
			return true;
		}

		temp_guard.armed = false;

		return finalize_temporary_file(function_name, temporary_path, output_path.c_str());
	}

	bool Crypto_Utils::decrypt_file(const char *const file, const char *const passphrase)
	{
		constexpr const char *function_name = "CPP_Utils::Crypto_Utils::decrypt_file";

		if(!is_initialized())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, Crypto_Utils is not initialized");

			return true;
		}

		if(!file)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, the file is a null pointer");

			return true;
		}

		const std::filesystem::path input_path(file);

		if(input_path.extension() != EXTENSION)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, the file extension is not .cppcrypt");

			return true;
		}

		if(!passphrase)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, the passphrase is a null pointer");

			return true;
		}

		if(passphrase[0] == '\0')
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, the passphrase is an empty string");

			return true;
		}

		const std::string input_string = input_path.string();

		if(input_string.size() < EXTENSION_SIZE)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, the file path is too short");

			return true;
		}

		const std::string output_path = input_string.substr(0u, input_string.size() - EXTENSION_SIZE);

		if(output_path.empty())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, the output path is empty");

			return true;
		}

		errno = 0;
		file_guard input_guard;

		input_guard.file = open_file_native(input_path, "rb");

		if(!input_guard.file)
		{
			report_system_error(function_name, "std::fopen(input)", (std::int64_t)errno);

			return true;
		}

		std::uint8_t header[HEADER_SIZE] = {};
		std::uint8_t header_mac[MAC_SIZE] = {};
		std::uint8_t commitment[COMMITMENT_SIZE] = {};
		std::uint8_t file_key[KEY_SIZE] = {};
		std::uint8_t header_key[KEY_SIZE] = {};
		bool failed = false;

		if(std::fread(header, 1u, HEADER_SIZE, input_guard.file) != HEADER_SIZE ||
			std::fread(header_mac, 1u, MAC_SIZE, input_guard.file) != MAC_SIZE)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, the encrypted file is smaller than the header");

			failed = true;
		}

		else if(validate_header(header))
		{
			failed = true;
		}

		else if(derive_keys(function_name, passphrase, header + SALT_OFFSET, file_key, header_key))
		{
			failed = true;
		}

		else if(compute_key_commitment(function_name, file_key, header + SALT_OFFSET, commitment))
		{
			failed = true;
		}

		else if(CRYPTO_memcmp(commitment, header + COMMITMENT_OFFSET, COMMITMENT_SIZE) != 0)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, key commitment verification failed (wrong passphrase)");

			failed = true;
		}

		else if(verify_header_mac(function_name, header_key, header, header_mac))
		{
			failed = true;
		}

		if(failed)
		{
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		const std::string temporary_path = make_temporary_path(output_path.c_str());

		if(temporary_path.empty())
		{
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		temporary_path_guard temp_guard;

		temp_guard.path = temporary_path;
		temp_guard.armed = true;

		std::int64_t open_error = 0;
		file_guard output_guard;

		output_guard.file = open_exclusive_temporary_file(std::filesystem::path(temporary_path), &open_error);

		if(!output_guard.file)
		{
			report_system_error(function_name, "open(output)", open_error);

			temp_guard.armed = false;
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		const std::uint64_t original_size = read_u64_le(header + ORIGINAL_SIZE_OFFSET);
		std::uint64_t plaintext_total = 0u;
		std::uint8_t cipher[CHUNK_SIZE + TAG_SIZE] = {};
		std::uint8_t plain[CHUNK_SIZE] = {};
		std::uint32_t chunk_index = 0u;
		bool eof_found = false;

		while(!failed && !eof_found)
		{
			std::uint8_t prefix[RECORD_PREFIX_SIZE] = {};
			errno = 0;
			const std::size_t prefix_read = std::fread(prefix, 1u, RECORD_PREFIX_SIZE, input_guard.file);

			if(std::ferror(input_guard.file))
			{
				report_system_error(function_name, "std::fread", (std::int64_t)errno);

				failed = true;
			}

			else if(prefix_read != RECORD_PREFIX_SIZE)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, truncated record prefix or missing EOF chunk");

				failed = true;
			}

			else
			{
				const std::uint32_t record_size = read_u32_le(prefix);
				const bool is_eof = (record_size == 0u);

				if(!is_eof && record_size > CHUNK_SIZE)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, invalid record size");

					failed = true;
				}

				else if(!is_eof && chunk_index == MAX_CHUNKS)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, too many chunks in the encrypted file");

					failed = true;
				}

				else
				{
					const std::size_t expected_bytes = (std::size_t)record_size + TAG_SIZE;
					errno = 0;
					const std::size_t bytes_read = std::fread(cipher, 1u, expected_bytes, input_guard.file);

					if(std::ferror(input_guard.file))
					{
						report_system_error(function_name, "std::fread", (std::int64_t)errno);

						failed = true;
					}

					else if(bytes_read != expected_bytes)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, truncated chunk or missing EOF tag");

						failed = true;
					}

					else
					{
						const std::size_t plain_size = (std::size_t)record_size;
						std::uint8_t nonce[NONCE_SIZE] = {};
						std::uint8_t aad[AAD_SIZE] = {};

						make_chunk_nonce(header + NONCE_OFFSET, chunk_index, nonce);
						build_chunk_aad(header, header_mac, chunk_index, record_size, is_eof ? 1u : 0u, aad);

				if(decrypt_chunk(function_name, file_key, nonce, aad, cipher, bytes_read, plain))
				{
					OPENSSL_cleanse(plain, sizeof(plain));
					failed = true;
				}

				else if(is_eof)
				{
					if(plaintext_total != original_size)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, decrypted size does not match the header");

						failed = true;
					}

					else
					{
						std::clearerr(input_guard.file);
						const int trailing = std::fgetc(input_guard.file);

						if(trailing != EOF || std::ferror(input_guard.file))
						{
							CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, trailing data after the EOF chunk");

							failed = true;
						}
					}

					eof_found = true;
				}

				else if(plain_size > original_size - plaintext_total)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, decrypted size exceeds the header");

					OPENSSL_cleanse(plain, plain_size);
					failed = true;
				}

				else
				{
					if(std::fwrite(plain, 1u, plain_size, output_guard.file) != plain_size)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, function std::fwrite failed for chunk");

						failed = true;
					}

					else
					{
						plaintext_total += plain_size;
						chunk_index++;
					}

					OPENSSL_cleanse(plain, plain_size);
				}
				}
			}
		}
		}

		if(!eof_found && !failed)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, missing EOF chunk");

			failed = true;
		}

		errno = 0;

		if(std::fclose(input_guard.file) == EOF)
		{
			report_system_error(function_name, "std::fclose(input)", (std::int64_t)errno);

			failed = true;
		}

		input_guard.file = nullptr;

		errno = 0;

		if(std::fclose(output_guard.file) == EOF)
		{
			report_system_error(function_name, "std::fclose(output)", (std::int64_t)errno);

			failed = true;
		}

		output_guard.file = nullptr;

		OPENSSL_cleanse(header_mac, sizeof(header_mac));
		OPENSSL_cleanse(file_key, sizeof(file_key));
		OPENSSL_cleanse(header_key, sizeof(header_key));
		OPENSSL_cleanse(cipher, sizeof(cipher));
		OPENSSL_cleanse(plain, sizeof(plain));

		if(failed)
		{
			return true;
		}

		temp_guard.armed = false;

		return finalize_temporary_file(function_name, temporary_path, output_path.c_str());
	}

	char *Crypto_Utils::encrypt_memory
	(
		const char *const input,
		const std::size_t input_size,
		const char *const passphrase,
		std::size_t *const output_size
	)
	{
		constexpr const char *function_name = "CPP_Utils::Crypto_Utils::encrypt_memory";

		if(!is_initialized())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, Crypto_Utils is not initialized");

			return nullptr;
		}

		if(input_size > 0u && !input)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, the input is a null pointer");

			return nullptr;
		}

		if(!passphrase)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, the passphrase is a null pointer");

			return nullptr;
		}

		if(passphrase[0] == '\0')
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, the passphrase is an empty string");

			return nullptr;
		}

		if(!output_size)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, the output_size is a null pointer");

			return nullptr;
		}

		const std::size_t data_chunks = input_size / CHUNK_SIZE + ((input_size % CHUNK_SIZE) != 0u ? 1u : 0u);

		if(data_chunks >= MAX_CHUNKS)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, too many chunks in the input");

			return nullptr;
		}

		if(input_size > SIZE_MAX - HEADER_WITH_MAC_SIZE - RECORD_PREFIX_SIZE - TAG_SIZE - 1u ||
			data_chunks > (SIZE_MAX - HEADER_WITH_MAC_SIZE - RECORD_PREFIX_SIZE - TAG_SIZE - 1u - input_size) / (RECORD_PREFIX_SIZE + TAG_SIZE))
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, the input is too big");

			return nullptr;
		}

		else
		{
			std::uint8_t salt[SALT_SIZE] = {};
			std::uint8_t base_nonce[NONCE_SIZE] = {};
			std::uint8_t header[HEADER_SIZE] = {};
			std::uint8_t header_mac[MAC_SIZE] = {};
			std::uint8_t commitment[COMMITMENT_SIZE] = {};
			std::uint8_t file_key[KEY_SIZE] = {};
			std::uint8_t header_key[KEY_SIZE] = {};

			if(random_bytes(salt, sizeof(salt)) || random_bytes(base_nonce, sizeof(base_nonce)))
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, function random_bytes failed");

				return nullptr;
			}

			if(derive_keys(function_name, passphrase, salt, file_key, header_key) ||
				compute_key_commitment(function_name, file_key, salt, commitment))
			{
				OPENSSL_cleanse(file_key, sizeof(file_key));
				OPENSSL_cleanse(header_key, sizeof(header_key));

				return nullptr;
			}

			build_header(header, salt, base_nonce, (std::uint64_t)input_size, commitment);

			if(compute_header_mac(function_name, header_key, header, header_mac))
			{
				OPENSSL_cleanse(file_key, sizeof(file_key));
				OPENSSL_cleanse(header_key, sizeof(header_key));

				return nullptr;
			}

			const std::size_t total_size = HEADER_WITH_MAC_SIZE + input_size + (data_chunks + 1u) * (RECORD_PREFIX_SIZE + TAG_SIZE);
			char *const output = (char *)std::malloc(total_size + 1u);

			if(!output)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_memory, function std::malloc failed");

				OPENSSL_cleanse(file_key, sizeof(file_key));
				OPENSSL_cleanse(header_key, sizeof(header_key));

				return nullptr;
			}

			std::memcpy(output, header, HEADER_SIZE);
			std::memcpy(output + HEADER_SIZE, header_mac, MAC_SIZE);

			std::size_t offset = HEADER_WITH_MAC_SIZE;
			std::uint32_t chunk_index = 0u;
			bool failed = false;

			while(!failed && chunk_index < data_chunks)
			{
				const std::size_t plain_size = std::min(CHUNK_SIZE, input_size - (std::size_t)chunk_index * CHUNK_SIZE);
				std::uint8_t chunk_plain[CHUNK_SIZE] = {};
				std::uint8_t nonce[NONCE_SIZE] = {};
				std::uint8_t aad[AAD_SIZE] = {};

				std::memcpy(chunk_plain, input + (std::size_t)chunk_index * CHUNK_SIZE, plain_size);

				make_chunk_nonce(base_nonce, chunk_index, nonce);
				build_chunk_aad(header, header_mac, chunk_index, (std::uint32_t)plain_size, 0u, aad);
				write_u32_le((std::uint8_t *)(output + offset), (std::uint32_t)plain_size);

				if(encrypt_chunk
				(
					function_name,
					file_key,
					nonce,
					aad,
					chunk_plain,
					plain_size,
					(std::uint8_t *)(output + offset + RECORD_PREFIX_SIZE)
				))
				{
					OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

					failed = true;
				}

				else
				{
					OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

					offset += RECORD_PREFIX_SIZE + plain_size + TAG_SIZE;
					chunk_index++;
				}
			}

			if(!failed)
			{
				std::uint8_t nonce[NONCE_SIZE] = {};
				std::uint8_t aad[AAD_SIZE] = {};

				make_chunk_nonce(base_nonce, chunk_index, nonce);
				build_chunk_aad(header, header_mac, chunk_index, 0u, 1u, aad);
				write_u32_le((std::uint8_t *)(output + offset), 0u);

				if(encrypt_chunk(function_name, file_key, nonce, aad, nullptr, 0u, (std::uint8_t *)(output + offset + RECORD_PREFIX_SIZE)))
				{
					failed = true;
				}
			}

			OPENSSL_cleanse(salt, sizeof(salt));
			OPENSSL_cleanse(base_nonce, sizeof(base_nonce));
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			if(failed)
			{
				OPENSSL_cleanse(output, total_size);
				std::free(output);

				return nullptr;
			}

			output[total_size] = '\0';
			*output_size = total_size;

			return output;
		}
	}

	char *Crypto_Utils::decrypt_memory
	(
		const char *const input,
		const std::size_t input_size,
		const char *const passphrase,
		std::size_t *const output_size
	)
	{
		constexpr const char *function_name = "CPP_Utils::Crypto_Utils::decrypt_memory";

		if(!is_initialized())
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, Crypto_Utils is not initialized");

			return nullptr;
		}

		if(!input)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, the input is a null pointer");

			return nullptr;
		}

		if(!passphrase)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, the passphrase is a null pointer");

			return nullptr;
		}

		if(passphrase[0] == '\0')
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, the passphrase is an empty string");

			return nullptr;
		}

		if(!output_size)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, the output_size is a null pointer");

			return nullptr;
		}

		if(input_size < HEADER_WITH_MAC_SIZE + TAG_SIZE)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, the input is smaller than the header plus EOF tag");

			return nullptr;
		}

		const unsigned char *const data = (const unsigned char *)input;

		if(validate_header(data))
		{
			return nullptr;
		}

		std::uint8_t commitment[COMMITMENT_SIZE] = {};
		std::uint8_t file_key[KEY_SIZE] = {};
		std::uint8_t header_key[KEY_SIZE] = {};

		if(derive_keys(function_name, passphrase, data + SALT_OFFSET, file_key, header_key) ||
			compute_key_commitment(function_name, file_key, data + SALT_OFFSET, commitment))
		{
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return nullptr;
		}

		if(CRYPTO_memcmp(commitment, data + COMMITMENT_OFFSET, COMMITMENT_SIZE) != 0)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, key commitment verification failed (wrong passphrase)");

			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return nullptr;
		}

		if(verify_header_mac(function_name, header_key, data, data + HEADER_SIZE))
		{
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return nullptr;
		}

		const std::uint64_t original_size = read_u64_le(data + ORIGINAL_SIZE_OFFSET);

		if(original_size > static_cast<std::uint64_t>(SIZE_MAX - 1u))
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, the header size is too big");

			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return nullptr;
		}

		char *const output = (char *)std::malloc((std::size_t)original_size + 1u);

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, function std::malloc failed");

			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return nullptr;
		}

		std::size_t offset = HEADER_WITH_MAC_SIZE;
		std::size_t plaintext_total = 0u;
		std::uint32_t chunk_index = 0u;
		bool failed = false;
		bool eof_found = false;

		while(!failed && !eof_found)
		{
			if(input_size - offset < RECORD_PREFIX_SIZE)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, truncated record prefix or missing EOF chunk");

				failed = true;
			}

			else
			{
				const std::uint32_t record_size = read_u32_le(data + offset);
				const bool is_eof = (record_size == 0u);

				if(!is_eof && record_size > CHUNK_SIZE)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, invalid record size");

					failed = true;
				}

				else if(!is_eof && chunk_index == MAX_CHUNKS)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, too many chunks in the input");

					failed = true;
				}

				else
				{
					const std::size_t expected_bytes = RECORD_PREFIX_SIZE + (std::size_t)record_size + TAG_SIZE;

					if(input_size - offset < expected_bytes)
					{
						CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, truncated chunk or missing EOF tag");

						failed = true;
					}

					else
					{
						const std::size_t plain_size = (std::size_t)record_size;
						std::uint8_t chunk_plain[CHUNK_SIZE] = {};
						std::uint8_t nonce[NONCE_SIZE] = {};
						std::uint8_t aad[AAD_SIZE] = {};

						make_chunk_nonce(data + NONCE_OFFSET, chunk_index, nonce);
						build_chunk_aad(data, data + HEADER_SIZE, chunk_index, record_size, is_eof ? 1u : 0u, aad);

						if(decrypt_chunk
						(
							function_name,
							file_key,
							nonce,
							aad,
							data + offset + RECORD_PREFIX_SIZE,
							plain_size + TAG_SIZE,
							is_eof ? nullptr : chunk_plain
						))
						{
							OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

							failed = true;
						}

						else
						{
							offset += expected_bytes;

							if(is_eof)
							{
								if(plaintext_total != original_size)
								{
									CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, decrypted size does not match the header");

									failed = true;
								}

								eof_found = true;
							}

							else if(plain_size > original_size - plaintext_total)
							{
								CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, decrypted size exceeds the header");

								OPENSSL_cleanse(chunk_plain, plain_size);

								failed = true;
							}

							else
							{
								std::memcpy(output + plaintext_total, chunk_plain, plain_size);
								OPENSSL_cleanse(chunk_plain, plain_size);

								plaintext_total += plain_size;
								chunk_index++;
							}
						}
					}
				}
			}
		}

		OPENSSL_cleanse(file_key, sizeof(file_key));
		OPENSSL_cleanse(header_key, sizeof(header_key));

		if(failed || !eof_found)
		{
			OPENSSL_cleanse(output, plaintext_total);
			std::free(output);

			return nullptr;
		}

		output[plaintext_total] = '\0';
		*output_size = plaintext_total;

		return output;
	}
}
