/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_BIG_DATA_UTILS_HPP
#define CPP_UTILS_BIG_DATA_UTILS_HPP

/************************************************/
/* Import Error-Utils for macros and error API: */
/************************************************/

#include "Error-Utils.hpp"

/*************************/
/* Library importations: */
/*************************/

#include <cstddef>
#include <cstdint>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Big-Data-Utils main class: */
	class CPP_UTILS_API Big_Data_Utils
	{
	public:
		/*******************************/
		/* Big-Data-Utils functions:   */
		/*******************************/

		/* Big-Data-Utils type codes are CPP_Utils::CPP_Utils::TYPE_*; TYPE_CHARACTER requires element_size == sizeof(char), TYPE_STRING requires element_size == sizeof(char *), TYPE_UNSIGNED_INTEGER and TYPE_SIGNED_INTEGER accept 1, 2, 4 or 8, and TYPE_FLOAT accepts 4 or 8. */

		/* Big-Data-Utils function to verify if a generic array is sorted in ascending order, using CPP_Utils::CPP_Utils::TYPE_* type codes; returns true (error) when unsorted or invalid. */
		static bool generic_array_is_sorted
		(
			const void *const array,
			const std::size_t count,
			const std::size_t element_size,
			const std::uint8_t type
		);

		/* Big-Data-Utils function to sort a generic array by insertion sorting (best case: O(n), average case: O(n^2), worst case: O(n^2)). */
		static bool generic_insertion_sort
		(
			void *const array,
			const std::size_t count,
			const std::size_t element_size,
			const std::uint8_t type
		);

		/* Big-Data-Utils function to sort a generic array by merge sorting (best case: O(n log(n)), average case: O(n log(n)), worst case: O(n log(n))). */
		static bool generic_merge_sort
		(
			void *const array,
			const std::size_t count,
			const std::size_t element_size,
			const std::uint8_t type
		);

		/* Big-Data-Utils function to find an element in a generic array by a linear search (O(n)); float types use a relative tolerance of 10 * epsilon * max(|element|, |target|), the last match is returned, and position is set to count when the target is not found. */
		static bool generic_linear_search
		(
			const void *const array,
			const void *const target,
			const std::size_t count,
			const std::size_t element_size,
			const std::uint8_t type,
			std::size_t *const position
		);

		/* Big-Data-Utils function to find an element in a generic ordered array by a binary search (O(log n)); float types use a relative tolerance of 10 * epsilon * max(|element|, |target|), and position is set to count when the target is not found. */
		static bool generic_binary_search
		(
			const void *const array,
			const void *const target,
			const std::size_t count,
			const std::size_t element_size,
			const std::uint8_t type,
			std::size_t *const position
		);
	};
}

#endif
