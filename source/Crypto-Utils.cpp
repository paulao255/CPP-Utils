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

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Crypto-Utils global mutex that serializes process-wide OpenSSL calls: */
	std::mutex Crypto_Utils::global_mutex;

	/******************************************/
	/* Crypto-Utils constructors/destructor:  */
	/******************************************/

	/* Crypto-Utils constructor that creates the OpenSSL cipher, Argon2id and HKDF contexts: */
	Crypto_Utils::Crypto_Utils()
		: cipher_algorithm(nullptr),
		  cipher_context(nullptr),
		  kdf(nullptr),
		  kdf_context(nullptr),
		  hkdf(nullptr),
		  hkdf_context(nullptr),
		  initialization_succeeded(false)
	{
		std::lock_guard<std::mutex> lock(global_mutex);

		ERR_clear_error();

		if(OPENSSL_init_crypto(OPENSSL_INIT_LOAD_CONFIG | OPENSSL_INIT_ADD_ALL_CIPHERS | OPENSSL_INIT_ADD_ALL_DIGESTS, nullptr) != 1)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", "OPENSSL_init_crypto", (std::int64_t)ERR_get_error());

			return;
		}

		cipher_algorithm = EVP_CIPHER_fetch(nullptr, "AES-256-GCM-SIV", nullptr);

		if(!cipher_algorithm)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", "EVP_CIPHER_fetch(AES-256-GCM-SIV)", (std::int64_t)ERR_get_error());

			return;
		}

		cipher_context = EVP_CIPHER_CTX_new();

		if(!cipher_context)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", "EVP_CIPHER_CTX_new", (std::int64_t)ERR_get_error());

			return;
		}

		kdf = EVP_KDF_fetch(nullptr, "ARGON2ID", nullptr);

		if(!kdf)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", "EVP_KDF_fetch(ARGON2ID)", (std::int64_t)ERR_get_error());

			return;
		}

		kdf_context = EVP_KDF_CTX_new(kdf);

		if(!kdf_context)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", "EVP_KDF_CTX_new(ARGON2ID)", (std::int64_t)ERR_get_error());

			return;
		}

		hkdf = EVP_KDF_fetch(nullptr, "HKDF", nullptr);

		if(!hkdf)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", "EVP_KDF_fetch(HKDF)", (std::int64_t)ERR_get_error());

			return;
		}

		hkdf_context = EVP_KDF_CTX_new(hkdf);

		if(!hkdf_context)
		{
			report_system_error("CPP_Utils::Crypto_Utils::Crypto_Utils", "EVP_KDF_CTX_new(HKDF)", (std::int64_t)ERR_get_error());

			return;
		}

		ERR_clear_error();
		initialization_succeeded = true;

		return;
	}

	/* Crypto-Utils destructor that frees the OpenSSL contexts (RAII): */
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

	/*************************/
	/* Crypto-Utils functions: */
	/*************************/

	/* Crypto-Utils function to check whether the constructor initialized successfully: */
	bool Crypto_Utils::is_initialized() const noexcept
	{
		if(!cipher_algorithm || !cipher_context || !kdf || !kdf_context || !hkdf || !hkdf_context || !initialization_succeeded)
		{
			return false;
		}

		return true;
	}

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

	/* Crypto-Utils static function to fill a buffer with random bytes using RAND_priv_bytes: */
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
			std::lock_guard<std::mutex> lock(global_mutex);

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

	/* Crypto-Utils static function to generate a random 64-bit signed integer in the inclusive interval [minimum, maximum]: */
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

	/************************************************/
	/* Crypto-Utils passphrase encryption functions: */
	/************************************************/

	/* Crypto-Utils function to write little-endian 32-bit values: */
	void Crypto_Utils::write_u32_le(std::uint8_t *const output, const std::uint32_t value)
	{
		output[0] = (std::uint8_t)(value & 0xFFu);
		output[1] = (std::uint8_t)((value >> 8) & 0xFFu);
		output[2] = (std::uint8_t)((value >> 16) & 0xFFu);
		output[3] = (std::uint8_t)((value >> 24) & 0xFFu);

		return;
	}

	/* Crypto-Utils function to read little-endian 32-bit values: */
	std::uint32_t Crypto_Utils::read_u32_le(const std::uint8_t *const input)
	{
		return (std::uint32_t)input[0] |
			((std::uint32_t)input[1] << 8) |
			((std::uint32_t)input[2] << 16) |
			((std::uint32_t)input[3] << 24);
	}

	/* Crypto-Utils function to write little-endian 64-bit values: */
	void Crypto_Utils::write_u64_le(std::uint8_t *const output, const std::uint64_t value)
	{
		for(std::size_t index = 0u; index < 8u; index++)
		{
			output[index] = (std::uint8_t)((value >> (index * 8u)) & 0xFFu);
		}

		return;
	}

	/* Crypto-Utils function to read little-endian 64-bit values: */
	std::uint64_t Crypto_Utils::read_u64_le(const std::uint8_t *const input)
	{
		std::uint64_t value = 0u;

		for(std::size_t index = 0u; index < 8u; index++)
		{
			value |= ((std::uint64_t)input[index] << (index * 8u));
		}

		return value;
	}

	/* Crypto-Utils function to derive a 32-byte key using the Argon2id KDF context: */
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
		std::scoped_lock lock(mutex, global_mutex);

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

		ERR_clear_error();

		if(EVP_KDF_derive(kdf_context, key, KEY_SIZE, params) != 1)
		{
			const unsigned long error_code = ERR_get_error();

			report_system_error
			(
				function_name,
				"EVP_KDF_derive(ARGON2ID)",
				(error_code != 0ul) ? (std::int64_t)error_code : -1
			);

			OPENSSL_cleanse(key, KEY_SIZE);

			return true;
		}

		ERR_clear_error();

		return false;
	}

	/* Crypto-Utils function to derive a 32-byte subkey using HKDF-SHA256: */
	bool Crypto_Utils::derive_hkdf_key
	(
		const char *const function_name,
		const std::uint8_t *const master,
		const char *const info,
		std::uint8_t *const output
	)
	{
		std::scoped_lock lock(mutex, global_mutex);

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

		ERR_clear_error();

		if(EVP_KDF_derive(hkdf_context, output, KEY_SIZE, params) != 1)
		{
			const unsigned long error_code = ERR_get_error();

			report_system_error
			(
				function_name,
				"EVP_KDF_derive(HKDF)",
				(error_code != 0ul) ? (std::int64_t)error_code : -1
			);

			OPENSSL_cleanse(output, KEY_SIZE);

			return true;
		}

		ERR_clear_error();

		return false;
	}

	/* Crypto-Utils function to derive the file key and header key from a passphrase and salt: */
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

	/* Crypto-Utils function to compute the key commitment SHA-256(file_key || salt): */
	bool Crypto_Utils::compute_key_commitment
	(
		const char *const function_name,
		const std::uint8_t *const file_key,
		const std::uint8_t *const salt,
		std::uint8_t *const commitment
	)
	{
		std::lock_guard<std::mutex> lock(global_mutex);
		std::uint8_t combined[KEY_SIZE + SALT_SIZE] = {};
		unsigned int digest_size = 0u;

		ERR_clear_error();
		std::memcpy(combined, file_key, KEY_SIZE);
		std::memcpy(combined + KEY_SIZE, salt, SALT_SIZE);

		const int result = EVP_Digest(combined, sizeof(combined), commitment, &digest_size, EVP_sha256(), nullptr);

		OPENSSL_cleanse(combined, sizeof(combined));

		if(result != 1 || digest_size != COMMITMENT_SIZE)
		{
			report_system_error(function_name, "EVP_Digest(SHA256)", (std::int64_t)ERR_get_error());

			return true;
		}

		ERR_clear_error();

		return false;
	}

	/* Crypto-Utils function to build the file header: */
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
		header[VERSION_OFFSET] = FORMAT_VERSION;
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

	/* Crypto-Utils function to validate magic, version, KDF and Argon2id parameters: */
	bool Crypto_Utils::validate_header(const std::uint8_t *const header)
	{
		if(std::memcmp(header, MAGIC, MAGIC_SIZE) != 0)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::validate_header, invalid magic in the encrypted data");

			return true;
		}

		if(header[VERSION_OFFSET] != FORMAT_VERSION)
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

	/* Crypto-Utils function to authenticate the header with AES-256-GCM-SIV (empty plaintext, header as AAD): */
	bool Crypto_Utils::compute_header_mac
	(
		const char *const function_name,
		const std::uint8_t *const header_key,
		const std::uint8_t *const header,
		std::uint8_t *const mac
	)
	{
		std::scoped_lock lock(mutex, global_mutex);
		const std::uint8_t zero_nonce[NONCE_SIZE] = {};
		std::uint8_t dummy = 0u;
		int length = 0;
		int final_length = 0;

		if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
			EVP_EncryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
			EVP_EncryptInit_ex(cipher_context, nullptr, nullptr, header_key, zero_nonce) != 1)
		{
			report_system_error(function_name, "EVP_EncryptInit_ex(header)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(EVP_EncryptUpdate(cipher_context, nullptr, &length, header, (int)HEADER_SIZE) != 1 ||
			EVP_EncryptFinal_ex(cipher_context, &dummy, &final_length) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_GET_TAG, (int)MAC_SIZE, mac) != 1)
		{
			report_system_error(function_name, "EVP_EncryptFinal_ex(header)", (std::int64_t)ERR_get_error());

			return true;
		}

		ERR_clear_error();

		return false;
	}

	/* Crypto-Utils function to verify the header MAC before streaming any chunks: */
	bool Crypto_Utils::verify_header_mac
	(
		const char *const function_name,
		const std::uint8_t *const header_key,
		const std::uint8_t *const header,
		const std::uint8_t *const mac
	)
	{
		std::scoped_lock lock(mutex, global_mutex);
		const std::uint8_t zero_nonce[NONCE_SIZE] = {};
		std::uint8_t dummy = 0u;
		int length = 0;
		int final_length = 0;

		if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
			EVP_DecryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
			EVP_DecryptInit_ex(cipher_context, nullptr, nullptr, header_key, zero_nonce) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_TAG, (int)MAC_SIZE, (void *)mac) != 1)
		{
			report_system_error(function_name, "EVP_DecryptInit_ex(header)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(EVP_DecryptUpdate(cipher_context, nullptr, &length, header, (int)HEADER_SIZE) != 1 ||
			EVP_DecryptFinal_ex(cipher_context, &dummy, &final_length) != 1)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::verify_header_mac, authentication failed (wrong passphrase or corrupted header)");

			return true;
		}

		ERR_clear_error();

		return false;
	}

	/* Crypto-Utils function to build the unique 96-bit nonce for a chunk index: */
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

	/* Crypto-Utils function to build the AAD that binds a chunk to the header and its position: */
	void Crypto_Utils::build_chunk_aad
	(
		const std::uint8_t *const header,
		const std::uint8_t *const header_mac,
		const std::uint32_t chunk_index,
		const std::uint8_t is_eof,
		std::uint8_t *const aad
	)
	{
		std::memcpy(aad, header, HEADER_SIZE);
		std::memcpy(aad + HEADER_SIZE, header_mac, MAC_SIZE);
		write_u32_le(aad + HEADER_WITH_MAC_SIZE, chunk_index);
		aad[AAD_SIZE - 1u] = is_eof ? 1u : 0u;

		return;
	}

	/* Crypto-Utils function to encrypt one chunk plus its 16-byte GCM-SIV tag: */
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
		std::scoped_lock lock(mutex, global_mutex);
		int length = 0;
		int final_length = 0;

		if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
			EVP_EncryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
			EVP_EncryptInit_ex(cipher_context, nullptr, nullptr, file_key, nonce) != 1)
		{
			report_system_error(function_name, "EVP_EncryptInit_ex(chunk)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(EVP_EncryptUpdate(cipher_context, nullptr, &length, aad, (int)AAD_SIZE) != 1)
		{
			report_system_error(function_name, "EVP_EncryptUpdate(AAD)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(plain_size > 0u && EVP_EncryptUpdate(cipher_context, output, &length, plain, (int)plain_size) != 1)
		{
			report_system_error(function_name, "EVP_EncryptUpdate(chunk)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(EVP_EncryptFinal_ex(cipher_context, output + plain_size, &final_length) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_GET_TAG, (int)TAG_SIZE, output + plain_size) != 1)
		{
			report_system_error(function_name, "EVP_EncryptFinal_ex(chunk)", (std::int64_t)ERR_get_error());

			return true;
		}

		ERR_clear_error();

		return false;
	}

	/* Crypto-Utils function to authenticate and decrypt one chunk: */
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
		std::scoped_lock lock(mutex, global_mutex);
		const std::size_t plaintext_size = cipher_size - TAG_SIZE;
		std::uint8_t dummy = 0u;
		int length = 0;
		int final_length = 0;

		if(EVP_CIPHER_CTX_reset(cipher_context) != 1 ||
			EVP_DecryptInit_ex(cipher_context, cipher_algorithm, nullptr, nullptr, nullptr) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_IVLEN, (int)NONCE_SIZE, nullptr) != 1 ||
			EVP_DecryptInit_ex(cipher_context, nullptr, nullptr, file_key, nonce) != 1 ||
			EVP_CIPHER_CTX_ctrl(cipher_context, EVP_CTRL_AEAD_SET_TAG, (int)TAG_SIZE, (void *)(cipher + plaintext_size)) != 1)
		{
			report_system_error(function_name, "EVP_DecryptInit_ex(chunk)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(EVP_DecryptUpdate(cipher_context, nullptr, &length, aad, (int)AAD_SIZE) != 1)
		{
			report_system_error(function_name, "EVP_DecryptUpdate(AAD)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(plaintext_size > 0u && EVP_DecryptUpdate(cipher_context, output, &length, cipher, (int)plaintext_size) != 1)
		{
			report_system_error(function_name, "EVP_DecryptUpdate(chunk)", (std::int64_t)ERR_get_error());

			return true;
		}

		if(EVP_DecryptFinal_ex(cipher_context, output ? (output + plaintext_size) : &dummy, &final_length) != 1)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_chunk, authentication failed (wrong passphrase or corrupted data)");

			return true;
		}

		ERR_clear_error();

		return false;
	}

	/* Crypto-Utils function to build a unique temporary file path in the target directory: */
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

	/* Crypto-Utils function to atomically publish a temporary file over the target (overwrite allowed): */
	bool Crypto_Utils::finalize_temporary_file
	(
		const char *const function_name,
		const std::string &temporary_path,
		const char *const target_path
	)
	{
		std::error_code error;
		std::filesystem::rename(temporary_path, target_path, error);

		/* No Windows, std::filesystem::rename nao sobrescreve um destino existente. */
		if(error)
		{
			std::error_code exists_error;
			const bool destination_exists = std::filesystem::exists(target_path, exists_error);

			if(!exists_error && destination_exists)
			{
				std::error_code remove_error;
				std::filesystem::remove(target_path, remove_error);

				if(!remove_error)
				{
					error.clear();
					std::filesystem::rename(temporary_path, target_path, error);
				}
			}
		}

		if(error)
		{
			report_system_error(function_name, "std::filesystem::rename", (std::int64_t)error.value());

			std::error_code cleanup_error;
			std::filesystem::remove(temporary_path, cleanup_error);

			return true;
		}

		return false;
	}

	/* Crypto-Utils function to encrypt a file into <file>.cppcrypt with a passphrase, keeping the original: */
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

		/* Abre a entrada antes de medir: original_size vem do proprio FILE*, sem TOCTOU. */
		errno = 0;
		std::FILE *const input = std::fopen(file, "rb");

		if(!input)
		{
			report_system_error(function_name, "std::fopen(input)", (std::int64_t)errno);

			return true;
		}

		errno = 0;

		if(std::fseek(input, 0L, SEEK_END) != 0)
		{
			report_system_error(function_name, "std::fseek(input)", (std::int64_t)errno);

			std::fclose(input);

			return true;
		}

		const long int file_end = std::ftell(input);

		if(file_end < 0L)
		{
			report_system_error(function_name, "std::ftell(input)", (std::int64_t)errno);

			std::fclose(input);

			return true;
		}

		errno = 0;

		if(std::fseek(input, 0L, SEEK_SET) != 0)
		{
			report_system_error(function_name, "std::fseek(input)", (std::int64_t)errno);

			std::fclose(input);

			return true;
		}

		const std::uint64_t original_size = (std::uint64_t)file_end;
		const std::string output_path = std::string(file) + EXTENSION;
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

			std::fclose(input);

			return true;
		}

		if(derive_keys(function_name, passphrase, salt, file_key, header_key) ||
			compute_key_commitment(function_name, file_key, salt, commitment))
		{
			std::fclose(input);
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		build_header(header, salt, base_nonce, original_size, commitment);

		if(compute_header_mac(function_name, header_key, header, header_mac))
		{
			std::fclose(input);
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		const std::string temporary_path = make_temporary_path(output_path.c_str());

		if(temporary_path.empty())
		{
			std::fclose(input);
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		errno = 0;
		std::FILE *const output = std::fopen(temporary_path.c_str(), "wb");

		if(!output)
		{
			report_system_error(function_name, "std::fopen(output)", (std::int64_t)errno);

			std::fclose(input);
			std::error_code cleanup_error;
			std::filesystem::remove(temporary_path, cleanup_error);
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		std::uint8_t plain[CHUNK_SIZE] = {};
		std::uint8_t cipher[CHUNK_SIZE + TAG_SIZE] = {};
		std::uint32_t chunk_index = 0u;
		bool failed = false;

		if(std::fwrite(header, 1u, HEADER_SIZE, output) != HEADER_SIZE ||
			std::fwrite(header_mac, 1u, MAC_SIZE, output) != MAC_SIZE)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, function std::fwrite failed for header");

			failed = true;
		}

		while(!failed)
		{
			errno = 0;
			const std::size_t read_bytes = std::fread(plain, 1u, CHUNK_SIZE, input);

			if(std::ferror(input))
			{
				report_system_error(function_name, "std::fread", (std::int64_t)errno);

				failed = true;

				break;
			}

			if(read_bytes == 0u)
			{
				break;
			}

			if(chunk_index == MAX_CHUNKS)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, too many chunks in the input file");

				failed = true;

				break;
			}

			if(read_bytes < CHUNK_SIZE)
			{
				std::memset(plain + read_bytes, 0, CHUNK_SIZE - read_bytes);
			}

			std::uint8_t nonce[NONCE_SIZE] = {};
			std::uint8_t aad[AAD_SIZE] = {};

			make_chunk_nonce(base_nonce, chunk_index, nonce);
			build_chunk_aad(header, header_mac, chunk_index, 0u, aad);

			if(encrypt_chunk(function_name, file_key, nonce, aad, plain, CHUNK_SIZE, cipher))
			{
				failed = true;

				break;
			}

			if(std::fwrite(cipher, 1u, CHUNK_SIZE + TAG_SIZE, output) != CHUNK_SIZE + TAG_SIZE)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, function std::fwrite failed for chunk");

				failed = true;

				break;
			}

			chunk_index++;

			if(read_bytes < CHUNK_SIZE)
			{
				break;
			}
		}

		/* Chunk final de EOF: 0 bytes de plaintext + tag autenticado. */
		if(!failed)
		{
			std::uint8_t nonce[NONCE_SIZE] = {};
			std::uint8_t aad[AAD_SIZE] = {};
			std::uint8_t eof_tag[TAG_SIZE] = {};

			make_chunk_nonce(base_nonce, chunk_index, nonce);
			build_chunk_aad(header, header_mac, chunk_index, 1u, aad);

			if(encrypt_chunk(function_name, file_key, nonce, aad, nullptr, 0u, eof_tag))
			{
				failed = true;
			}

			else if(std::fwrite(eof_tag, 1u, TAG_SIZE, output) != TAG_SIZE)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::encrypt_file, function std::fwrite failed for EOF tag");

				failed = true;
			}

			OPENSSL_cleanse(eof_tag, sizeof(eof_tag));
		}

		errno = 0;

		if(std::fclose(input) == EOF)
		{
			report_system_error(function_name, "std::fclose(input)", (std::int64_t)errno);

			failed = true;
		}

		errno = 0;

		if(std::fclose(output) == EOF)
		{
			report_system_error(function_name, "std::fclose(output)", (std::int64_t)errno);

			failed = true;
		}

		OPENSSL_cleanse(salt, sizeof(salt));
		OPENSSL_cleanse(base_nonce, sizeof(base_nonce));
		OPENSSL_cleanse(file_key, sizeof(file_key));
		OPENSSL_cleanse(header_key, sizeof(header_key));
		OPENSSL_cleanse(plain, sizeof(plain));
		OPENSSL_cleanse(cipher, sizeof(cipher));

		if(failed)
		{
			std::error_code cleanup_error;
			std::filesystem::remove(temporary_path, cleanup_error);

			return true;
		}

		return finalize_temporary_file(function_name, temporary_path, output_path.c_str());
	}

	/* Crypto-Utils function to decrypt a <file>.cppcrypt into <file> with a passphrase, keeping the encrypted file: */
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
		std::FILE *const input = std::fopen(file, "rb");

		if(!input)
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

		if(std::fread(header, 1u, HEADER_SIZE, input) != HEADER_SIZE ||
			std::fread(header_mac, 1u, MAC_SIZE, input) != MAC_SIZE)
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
			std::fclose(input);
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		const std::string temporary_path = make_temporary_path(output_path.c_str());

		if(temporary_path.empty())
		{
			std::fclose(input);
			OPENSSL_cleanse(file_key, sizeof(file_key));
			OPENSSL_cleanse(header_key, sizeof(header_key));

			return true;
		}

		errno = 0;
		std::FILE *const output = std::fopen(temporary_path.c_str(), "wb");

		if(!output)
		{
			report_system_error(function_name, "std::fopen(output)", (std::int64_t)errno);

			std::fclose(input);
			std::error_code cleanup_error;
			std::filesystem::remove(temporary_path, cleanup_error);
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

		while(!failed)
		{
			errno = 0;
			const std::size_t bytes_read = std::fread(cipher, 1u, CHUNK_SIZE + TAG_SIZE, input);

			if(std::ferror(input))
			{
				report_system_error(function_name, "std::fread", (std::int64_t)errno);

				failed = true;

				break;
			}

			if(bytes_read != CHUNK_SIZE + TAG_SIZE && bytes_read != TAG_SIZE)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, truncated chunk or missing EOF chunk");

				failed = true;

				break;
			}

			if(chunk_index == MAX_CHUNKS)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, too many chunks in the encrypted file");

				failed = true;

				break;
			}

			const bool is_eof = (bytes_read == TAG_SIZE);
			std::uint8_t nonce[NONCE_SIZE] = {};
			std::uint8_t aad[AAD_SIZE] = {};

			make_chunk_nonce(header + NONCE_OFFSET, chunk_index, nonce);
			build_chunk_aad(header, header_mac, chunk_index, is_eof ? 1u : 0u, aad);

			if(decrypt_chunk(function_name, file_key, nonce, aad, cipher, bytes_read, plain))
			{
				failed = true;

				break;
			}

			if(is_eof)
			{
				if(plaintext_total != original_size)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, decrypted size does not match the header");

					failed = true;
				}

				else if(std::fgetc(input) != EOF)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, trailing data after the EOF chunk");

					failed = true;
				}

				eof_found = true;

				break;
			}

			if(plaintext_total > original_size)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, decrypted size exceeds the header");

				failed = true;

				break;
			}

			const std::size_t to_write = (std::size_t)std::min((std::uint64_t)CHUNK_SIZE, original_size - plaintext_total);

			if(std::fwrite(plain, 1u, to_write, output) != to_write)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, function std::fwrite failed for chunk");

				failed = true;

				break;
			}

			plaintext_total += to_write;
			chunk_index++;
		}

		if(!eof_found && !failed)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_file, missing EOF chunk");

			failed = true;
		}

		errno = 0;

		if(std::fclose(input) == EOF)
		{
			report_system_error(function_name, "std::fclose(input)", (std::int64_t)errno);

			failed = true;
		}

		errno = 0;

		if(std::fclose(output) == EOF)
		{
			report_system_error(function_name, "std::fclose(output)", (std::int64_t)errno);

			failed = true;
		}

		OPENSSL_cleanse(header_mac, sizeof(header_mac));
		OPENSSL_cleanse(file_key, sizeof(file_key));
		OPENSSL_cleanse(header_key, sizeof(header_key));
		OPENSSL_cleanse(cipher, sizeof(cipher));
		OPENSSL_cleanse(plain, sizeof(plain));

		if(failed)
		{
			std::error_code cleanup_error;
			std::filesystem::remove(temporary_path, cleanup_error);

			return true;
		}

		return finalize_temporary_file(function_name, temporary_path, output_path.c_str());
	}

	/* Crypto-Utils function to encrypt a memory buffer with a passphrase (same chunked format as encrypt_file): */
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

		constexpr std::size_t chunk_overhead = CHUNK_SIZE + TAG_SIZE;

		if(data_chunks > (SIZE_MAX - HEADER_WITH_MAC_SIZE - TAG_SIZE - 1u) / chunk_overhead)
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

			const std::size_t total_size = HEADER_WITH_MAC_SIZE + data_chunks * chunk_overhead + TAG_SIZE;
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

			while(chunk_index < data_chunks)
			{
				const std::size_t plain_size = std::min(CHUNK_SIZE, input_size - (std::size_t)chunk_index * CHUNK_SIZE);
				std::uint8_t chunk_plain[CHUNK_SIZE] = {};
				std::uint8_t nonce[NONCE_SIZE] = {};
				std::uint8_t aad[AAD_SIZE] = {};

				std::memcpy(chunk_plain, input + (std::size_t)chunk_index * CHUNK_SIZE, plain_size);

				make_chunk_nonce(base_nonce, chunk_index, nonce);
				build_chunk_aad(header, header_mac, chunk_index, 0u, aad);

				if(encrypt_chunk
				(
					function_name,
					file_key,
					nonce,
					aad,
					chunk_plain,
					CHUNK_SIZE,
					(std::uint8_t *)(output + offset)
				))
				{
					OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

					failed = true;

					break;
				}

				OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

				offset += CHUNK_SIZE + TAG_SIZE;
				chunk_index++;
			}

			if(!failed)
			{
				std::uint8_t nonce[NONCE_SIZE] = {};
				std::uint8_t aad[AAD_SIZE] = {};

				make_chunk_nonce(base_nonce, chunk_index, nonce);
				build_chunk_aad(header, header_mac, chunk_index, 1u, aad);

				if(encrypt_chunk(function_name, file_key, nonce, aad, nullptr, 0u, (std::uint8_t *)(output + offset)))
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

	/* Crypto-Utils function to decrypt a memory buffer with a passphrase (same chunked format as decrypt_file): */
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

		while(!failed)
		{
			const std::size_t remaining = input_size - offset;

			const std::size_t take = std::min(remaining, CHUNK_SIZE + TAG_SIZE);

			if(take != CHUNK_SIZE + TAG_SIZE && take != TAG_SIZE)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, truncated chunk or missing EOF chunk");

				failed = true;

				break;
			}

			if(chunk_index == MAX_CHUNKS)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, too many chunks in the input");

				failed = true;

				break;
			}

			const bool is_eof = (take == TAG_SIZE);
			std::uint8_t chunk_plain[CHUNK_SIZE] = {};
			std::uint8_t nonce[NONCE_SIZE] = {};
			std::uint8_t aad[AAD_SIZE] = {};

			make_chunk_nonce(data + NONCE_OFFSET, chunk_index, nonce);
			build_chunk_aad(data, data + HEADER_SIZE, chunk_index, is_eof ? 1u : 0u, aad);

			if(decrypt_chunk
			(
				function_name,
				file_key,
				nonce,
				aad,
				data + offset,
				take,
				is_eof ? nullptr : chunk_plain
			))
			{
				OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

				failed = true;

				break;
			}

			offset += take;

			if(is_eof)
			{
				if(plaintext_total != original_size)
				{
					CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, decrypted size does not match the header");

					failed = true;
				}

				eof_found = true;

				break;
			}

			if(plaintext_total > original_size)
			{
				CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Crypto_Utils::decrypt_memory, decrypted size exceeds the header");

				OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

				failed = true;

				break;
			}

			const std::size_t to_copy = std::min((std::uint64_t)CHUNK_SIZE, original_size - plaintext_total);

			std::memcpy(output + plaintext_total, chunk_plain, to_copy);
			OPENSSL_cleanse(chunk_plain, sizeof(chunk_plain));

			plaintext_total += to_copy;
			chunk_index++;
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
