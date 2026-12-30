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
#include <mutex>
#include <string>
#include <openssl/evp.h>
#include <openssl/kdf.h>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Crypto-Utils main class (thread-safe per instance via internal mutex): */
	class CPP_UTILS_API Crypto_Utils
	{
	private:
		/************************************/
		/* Crypto-Utils constants:          */
		/************************************/

		static constexpr std::size_t MAGIC_SIZE = 8u;
		static constexpr std::size_t VERSION_OFFSET = MAGIC_SIZE;
		static constexpr std::size_t VERSION_FIELD = 8u;
		static constexpr std::size_t KDF_OFFSET = VERSION_OFFSET + VERSION_FIELD;
		static constexpr std::size_t MEMCOST_OFFSET = KDF_OFFSET + 1u;
		static constexpr std::size_t ITER_OFFSET = MEMCOST_OFFSET + 4u;
		static constexpr std::size_t LANES_OFFSET = ITER_OFFSET + 1u;
		static constexpr std::size_t ORIGINAL_SIZE_OFFSET = LANES_OFFSET + 1u;
		static constexpr std::size_t ORIGINAL_SIZE_FIELD = 8u;
		static constexpr std::size_t SALT_OFFSET = ORIGINAL_SIZE_OFFSET + ORIGINAL_SIZE_FIELD;
		static constexpr std::size_t SALT_SIZE = 16u;
		static constexpr std::size_t COMMITMENT_OFFSET = SALT_OFFSET + SALT_SIZE;
		static constexpr std::size_t COMMITMENT_SIZE = 32u;
		static constexpr std::size_t NONCE_OFFSET = COMMITMENT_OFFSET + COMMITMENT_SIZE;
		static constexpr std::size_t NONCE_SIZE = 12u;
		static constexpr std::size_t HEADER_SIZE = NONCE_OFFSET + NONCE_SIZE;
		static constexpr std::size_t MAC_SIZE = 16u;
		static constexpr std::size_t HEADER_WITH_MAC_SIZE = HEADER_SIZE + MAC_SIZE;
		static constexpr std::size_t CHUNK_SIZE = 65536u;
		static constexpr std::size_t TAG_SIZE = 16u;
		static constexpr std::size_t AAD_SIZE = HEADER_WITH_MAC_SIZE + 4u + 1u;
		static constexpr std::size_t KEY_SIZE = 32u;
		static constexpr std::uint32_t MAX_CHUNKS = 0xFFFFFFFFu;

		static constexpr std::uint64_t FORMAT_VERSION = 2026123002ull;
		static constexpr std::uint8_t KDF_ARGON2ID = 2u;
		static constexpr std::uint32_t ARGON2_MEMCOST = 262144u; /* 256 MiB, comparavel ao scrypt do age */
		static constexpr std::uint32_t ARGON2_ITER = 3u;
		static constexpr std::uint32_t ARGON2_LANES = 1u;
		static constexpr std::uint32_t ARGON2_VERSION = 0x13u;
		static constexpr char MAGIC[MAGIC_SIZE] = {'C', 'P', 'P', 'C', 'R', 'Y', 'P', 'T'};
		static constexpr char EXTENSION[] = ".cppcrypt";
		static constexpr std::size_t EXTENSION_SIZE = 9u;

		/************************************/
		/* Crypto-Utils member variables:   */
		/************************************/

		/* Crypto-Utils OpenSSL AES-256-GCM-SIV cipher (fetched in constructor, freed in destructor). */
		EVP_CIPHER *cipher_algorithm;

		/* Crypto-Utils OpenSSL cipher context (created in constructor, freed in destructor). */
		EVP_CIPHER_CTX *cipher_context;

		/* Crypto-Utils OpenSSL Argon2id KDF (created in constructor, freed in destructor). */
		EVP_KDF *kdf;

		/* Crypto-Utils OpenSSL Argon2id KDF context (created in constructor, freed in destructor). */
		EVP_KDF_CTX *kdf_context;

		/* Crypto-Utils OpenSSL HKDF (created in constructor, freed in destructor). */
		EVP_KDF *hkdf;

		/* Crypto-Utils OpenSSL HKDF context (created in constructor, freed in destructor). */
		EVP_KDF_CTX *hkdf_context;

		/* Crypto-Utils flag that indicates whether this object initialized successfully. */
		bool initialization_succeeded;

		/* Crypto-Utils mutex that serializes access to the shared OpenSSL contexts (thread-safe instance). */
		std::mutex mutex;

		/* Crypto-Utils global mutex that serializes process-wide OpenSSL calls (RAND/ERR/fetch). */
		static std::mutex global_mutex;

		/************************************/
		/* Crypto-Utils private functions:  */
		/************************************/

		static void report_system_error
		(
			const char *const function_name,
			const char *const call_name,
			const std::int64_t error_code
		);

		static void write_u32_le(std::uint8_t *const output, const std::uint32_t value);
		static std::uint32_t read_u32_le(const std::uint8_t *const input);
		static void write_u64_le(std::uint8_t *const output, const std::uint64_t value);
		static std::uint64_t read_u64_le(const std::uint8_t *const input);

		bool derive_argon2id_key
		(
			const char *const function_name,
			const char *const passphrase,
			const std::uint8_t *const salt,
			const std::uint32_t memcost,
			const std::uint32_t iter,
			const std::uint32_t lanes,
			std::uint8_t *const key
		);

		bool derive_hkdf_key
		(
			const char *const function_name,
			const std::uint8_t *const master,
			const char *const info,
			std::uint8_t *const output
		);

		bool derive_keys
		(
			const char *const function_name,
			const char *const passphrase,
			const std::uint8_t *const salt,
			std::uint8_t *const file_key,
			std::uint8_t *const header_key
		);

		static bool compute_key_commitment
		(
			const char *const function_name,
			const std::uint8_t *const file_key,
			const std::uint8_t *const salt,
			std::uint8_t *const commitment
		);

		void build_header
		(
			std::uint8_t *const header,
			const std::uint8_t *const salt,
			const std::uint8_t *const base_nonce,
			const std::uint64_t original_size,
			const std::uint8_t *const commitment
		);

		bool validate_header(const std::uint8_t *const header);

		bool compute_header_mac
		(
			const char *const function_name,
			const std::uint8_t *const header_key,
			const std::uint8_t *const header,
			std::uint8_t *const mac
		);

		bool verify_header_mac
		(
			const char *const function_name,
			const std::uint8_t *const header_key,
			const std::uint8_t *const header,
			const std::uint8_t *const mac
		);

		static void make_chunk_nonce
		(
			const std::uint8_t *const base_nonce,
			const std::uint32_t chunk_index,
			std::uint8_t *const nonce
		);

		static void build_chunk_aad
		(
			const std::uint8_t *const header,
			const std::uint8_t *const header_mac,
			const std::uint32_t chunk_index,
			const std::uint8_t is_eof,
			std::uint8_t *const aad
		);

		bool encrypt_chunk
		(
			const char *const function_name,
			const std::uint8_t *const file_key,
			const std::uint8_t *const nonce,
			const std::uint8_t *const aad,
			const std::uint8_t *const plain,
			const std::size_t plain_size,
			std::uint8_t *const output
		);

		bool decrypt_chunk
		(
			const char *const function_name,
			const std::uint8_t *const file_key,
			const std::uint8_t *const nonce,
			const std::uint8_t *const aad,
			const std::uint8_t *const cipher,
			const std::size_t cipher_size,
			std::uint8_t *const output
		);

		static std::string make_temporary_path(const char *const path);

		static bool finalize_temporary_file
		(
			const char *const function_name,
			const std::string &temporary_path,
			const char *const target_path
		);

	public:
		/******************************************/
		/* Crypto-Utils constructors/destructor:  */
		/******************************************/

		/* Crypto-Utils constructor that fetches AES-256-GCM-SIV and creates the OpenSSL contexts. */
		Crypto_Utils();

		/* Crypto-Utils destructor that frees the OpenSSL contexts (RAII). */
		~Crypto_Utils();

		/* Disable copy constructor to prevent double-free of OpenSSL contexts. */
		Crypto_Utils(const Crypto_Utils &) = delete;

		/* Disable copy assignment operator to prevent double-free of OpenSSL contexts. */
		Crypto_Utils &operator=(const Crypto_Utils &) = delete;

		/* Crypto-Utils function to check whether the constructor initialized successfully. */
		bool is_initialized() const noexcept;

		/*************************/
		/* Crypto-Utils functions: */
		/*************************/

		/* Crypto-Utils static function to fill a buffer with random bytes using RAND_priv_bytes. */
		static bool random_bytes(std::uint8_t *const buffer, const std::size_t size);

		/* Crypto-Utils static function to generate a random 64-bit signed integer in the inclusive interval [minimum, maximum]. */
		static bool random_integer
		(
			const std::int64_t minimum,
			const std::int64_t maximum,
			std::int64_t *const output
		);

		/* Crypto-Utils function to encrypt a file into <file>.cppcrypt with a passphrase, keeping the original (streaming chunks, Argon2id + AES-256-GCM). */
		bool encrypt_file(const char *const file, const char *const passphrase);

		/* Crypto-Utils function to decrypt a <file>.cppcrypt into <file> with a passphrase, keeping the encrypted file. */
		bool decrypt_file(const char *const file, const char *const passphrase);

		/* Crypto-Utils function to encrypt a memory buffer with a passphrase (returns a newly allocated buffer). */
		char *encrypt_memory
		(
			const char *const input,
			const std::size_t input_size,
			const char *const passphrase,
			std::size_t *const output_size
		);

		/* Crypto-Utils function to decrypt a memory buffer with a passphrase (returns a newly allocated buffer). */
		char *decrypt_memory
		(
			const char *const input,
			const std::size_t input_size,
			const char *const passphrase,
			std::size_t *const output_size
		);
	};
}

#endif
