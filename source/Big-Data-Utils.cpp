#ifndef CPP_UTILS_COMPILE
#include "../include/Big-Data-Utils.hpp"
#include "../include/CPP-Utils.hpp"
#else
#include "Big-Data-Utils.hpp"
#include "CPP-Utils.hpp"
#endif
#include <cerrno>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace CPP_Utils
{

	typedef bool (*big_data_greater_t)(const void *const left, const void *const right);
	typedef bool (*big_data_equal_t)(const void *const left, const void *const right);
	typedef bool (*big_data_finite_t)(const void *const value);

	struct buffer_guard
	{
		void *data;

		buffer_guard() : data(nullptr)
		{
		}

		~buffer_guard()
		{
			std::free(data);
		}

		buffer_guard(const buffer_guard &) = delete;
		buffer_guard &operator=(const buffer_guard &) = delete;
	};

	template<typename T>
	static T typed_load(const void *const value)
	{
		T result;
		std::memcpy(&result, value, sizeof(T));

		return result;
	}

	template<typename T>
	static bool typed_greater(const void *const left, const void *const right)
	{
		return typed_load<T>(left) > typed_load<T>(right);
	}

	template<typename T>
	static bool typed_equal(const void *const left, const void *const right)
	{
		return typed_load<T>(left) == typed_load<T>(right);
	}

	template<typename T>
	static bool typed_finite(const void *const value)
	{
		return std::isfinite(typed_load<T>(value));
	}

	template<typename T>
	static bool typed_float_equal_epsilon
	(
		const void *const left,
		const void *const right,
		const T epsilon
	)
	{
		const T left_value = typed_load<T>(left);
		const T right_value = typed_load<T>(right);
		const T difference = left_value - right_value;
		const T absolute_difference = (difference < (T)0) ? -difference : difference;
		const T absolute_left = (left_value < (T)0) ? -left_value : left_value;
		const T absolute_right = (right_value < (T)0) ? -right_value : right_value;
		const T scale = (absolute_left > absolute_right) ? absolute_left : absolute_right;

		return absolute_difference <= (T)10 * epsilon * scale;
	}

	static bool float_equal(const void *const left, const void *const right)
	{
		return typed_float_equal_epsilon<float>(left, right, FLT_EPSILON);
	}

	static bool double_equal(const void *const left, const void *const right)
	{
		return typed_float_equal_epsilon<double>(left, right, DBL_EPSILON);
	}

	static bool char_greater(const void *const left, const void *const right)
	{
		const unsigned char left_value = (unsigned char)typed_load<char>(left);
		const unsigned char right_value = (unsigned char)typed_load<char>(right);

		return left_value > right_value;
	}

	static bool char_equal(const void *const left, const void *const right)
	{
		const unsigned char left_value = (unsigned char)typed_load<char>(left);
		const unsigned char right_value = (unsigned char)typed_load<char>(right);

		return left_value == right_value;
	}

	static bool string_greater(const void *const left, const void *const right)
	{
		const char *const left_value = typed_load<const char *>(left);
		const char *const right_value = typed_load<const char *>(right);

		return std::strcmp(left_value, right_value) > 0;
	}

	static bool string_equal(const void *const left, const void *const right)
	{
		const char *const left_value = typed_load<const char *>(left);
		const char *const right_value = typed_load<const char *>(right);

		return std::strcmp(left_value, right_value) == 0;
	}

	static std::uint8_t check_count(const std::size_t count, const std::size_t unit)
	{
		return (count > static_cast<std::size_t>(-1) / unit) ? 3u : 0u;
	}

	static std::uint8_t select_comparators
	(
		const std::uint8_t type,
		const std::size_t element_size,
		const std::size_t count,
		std::size_t *const unit,
		big_data_greater_t *const greater,
		big_data_equal_t *const equal,
		big_data_finite_t *const finite
	)
	{
		*unit = element_size;
		*greater = nullptr;
		*equal = nullptr;
		*finite = nullptr;

		if(type == CPP_Utils::TYPE_CHARACTER)
		{
			if(element_size != sizeof(char))
			{
				return 2u;
			}

			*unit = sizeof(char);
			*greater = char_greater;
			*equal = char_equal;

			return check_count(count, *unit);
		}

		if(type == CPP_Utils::TYPE_STRING)
		{
			if(element_size != sizeof(char *))
			{
				return 2u;
			}

			*unit = sizeof(char *);
			*greater = string_greater;
			*equal = string_equal;

			return check_count(count, *unit);
		}

		if(type == CPP_Utils::TYPE_UNSIGNED_INTEGER)
		{
			if(element_size == 1u)
			{
				*greater = typed_greater<std::uint8_t>;
				*equal = typed_equal<std::uint8_t>;

				return check_count(count, *unit);
			}

			else if(element_size == 2u)
			{
				*greater = typed_greater<std::uint16_t>;
				*equal = typed_equal<std::uint16_t>;

				return check_count(count, *unit);
			}

			else if(element_size == 4u)
			{
				*greater = typed_greater<std::uint32_t>;
				*equal = typed_equal<std::uint32_t>;

				return check_count(count, *unit);
			}

			else if(element_size == 8u)
			{
				*greater = typed_greater<std::uint64_t>;
				*equal = typed_equal<std::uint64_t>;

				return check_count(count, *unit);
			}

			return 2u;
		}

		if(type == CPP_Utils::TYPE_SIGNED_INTEGER)
		{
			if(element_size == 1u)
			{
				*greater = typed_greater<std::int8_t>;
				*equal = typed_equal<std::int8_t>;

				return check_count(count, *unit);
			}

			else if(element_size == 2u)
			{
				*greater = typed_greater<std::int16_t>;
				*equal = typed_equal<std::int16_t>;

				return check_count(count, *unit);
			}

			else if(element_size == 4u)
			{
				*greater = typed_greater<std::int32_t>;
				*equal = typed_equal<std::int32_t>;

				return check_count(count, *unit);
			}

			else if(element_size == 8u)
			{
				*greater = typed_greater<std::int64_t>;
				*equal = typed_equal<std::int64_t>;

				return check_count(count, *unit);
			}

			return 2u;
		}

		if(type == CPP_Utils::TYPE_FLOAT)
		{
			if(element_size == 4u)
			{
				*greater = typed_greater<float>;
				*equal = float_equal;
				*finite = typed_finite<float>;

				return check_count(count, *unit);
			}

			else if(element_size == 8u)
			{
				*greater = typed_greater<double>;
				*equal = double_equal;
				*finite = typed_finite<double>;

				return check_count(count, *unit);
			}

			return 2u;
		}

		return 1u;
	}

	static const void *element_at_const
	(
		const void *const base,
		const std::size_t index,
		const std::size_t unit
	)
	{
		return static_cast<const std::uint8_t *>(base) + index * unit;
	}

	static void *element_at
	(
		void *const base,
		const std::size_t index,
		const std::size_t unit
	)
	{
		return static_cast<std::uint8_t *>(base) + index * unit;
	}

	static std::uint8_t validate_string_pointers
	(
		const void *const array,
		const void *const target,
		const std::size_t count,
		const bool has_target
	)
	{
		std::size_t index = 0u;

		while(index < count)
		{
			if(!typed_load<const char *>(element_at_const(array, index, sizeof(char *))))
			{
				return 1u;
			}

			index++;
		}

		if(has_target && !typed_load<const char *>(target))
		{
			return 2u;
		}

		return 0u;
	}

	static bool validate_finite_array
	(
		const void *const array,
		const std::size_t count,
		const std::size_t unit,
		const big_data_finite_t finite
	)
	{
		std::size_t index = 0u;

		while(index < count)
		{
			if(!finite(element_at_const(array, index, unit)))
			{
				return true;
			}

			index++;
		}

		return false;
	}

	static bool is_sorted_impl
	(
		const void *const array,
		const std::size_t count,
		const std::size_t unit,
		const big_data_greater_t greater
	)
	{
		std::size_t index = 0u;

		while(index + 1u < count)
		{
			if(greater(element_at_const(array, index, unit), element_at_const(array, index + 1u, unit)))
			{
				return true;
			}

			index++;
		}

		return false;
	}

	static void insertion_sort_impl
	(
		void *const array,
		const std::size_t count,
		const std::size_t unit,
		const big_data_greater_t greater
	)
	{
		std::uint8_t key[8] = {};
		std::size_t index = 1u;

		while(index < count)
		{
			std::memcpy(key, element_at_const(array, index, unit), unit);
			std::size_t j = index;

			while(j > 0u && greater(element_at_const(array, j - 1u, unit), key))
			{
				std::memcpy(element_at(array, j, unit), element_at_const(array, j - 1u, unit), unit);
				j--;
			}

			std::memcpy(element_at(array, j, unit), key, unit);
			index++;
		}
	}

	static void report_allocation_error()
	{
		const std::int64_t error_code = ENOMEM;
		char *const error_buffer = CPP_Utils::string_write
		(
			"Error in function Big_Data_Utils::generic_merge_sort, function std::malloc failed, error code: ",
			&error_code,
			sizeof(error_code),
			CPP_Utils::TYPE_SIGNED_INTEGER,
			0u,
			CPP_Utils::FLOAT_ROUNDING_MODE_NONE
		);

		if(error_buffer)
		{
			CPP_UTILS_REPORT_ERROR(error_buffer);
			std::free(error_buffer);
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, function std::malloc failed");
		}
	}

	static bool merge_sort_impl
	(
		void *const array,
		const std::size_t count,
		const std::size_t unit,
		const big_data_greater_t greater
	)
	{
		if(count <= 1u)
		{
			return false;
		}

		if(count > static_cast<std::size_t>(-1) / unit)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the array size overflows std::size_t");

			return true;
		}

		buffer_guard temporary;
		temporary.data = std::malloc(count * unit);

		if(!temporary.data)
		{
			report_allocation_error();

			return true;
		}

		std::size_t width = 1u;

		while(width < count)
		{
			std::size_t left = 0u;

			while(left < count)
			{
				const std::size_t middle = ((count - left) > width) ? (left + width) : count;
				const std::size_t right = ((count - middle) > width) ? (middle + width) : count;
				std::size_t left_index = left;
				std::size_t right_index = middle;
				std::size_t merge_index = left;

				while(left_index < middle && right_index < right)
				{
					if(!greater(element_at_const(array, left_index, unit), element_at_const(array, right_index, unit)))
					{
						std::memcpy(element_at(temporary.data, merge_index, unit), element_at_const(array, left_index, unit), unit);
						left_index++;
					}

					else
					{
						std::memcpy(element_at(temporary.data, merge_index, unit), element_at_const(array, right_index, unit), unit);
						right_index++;
					}

					merge_index++;
				}

				while(left_index < middle)
				{
					std::memcpy(element_at(temporary.data, merge_index, unit), element_at_const(array, left_index, unit), unit);
					left_index++;
					merge_index++;
				}

				while(right_index < right)
				{
					std::memcpy(element_at(temporary.data, merge_index, unit), element_at_const(array, right_index, unit), unit);
					right_index++;
					merge_index++;
				}

				std::memcpy(element_at(array, left, unit), element_at_const(temporary.data, left, unit), (right - left) * unit);
				left = right;
			}

			if(width > count / 2u)
			{
				width = count;
			}

			else
			{
				width *= 2u;
			}
		}

		return false;
	}

	static void linear_search_impl
	(
		const void *const array,
		const void *const target,
		const std::size_t count,
		const std::size_t unit,
		const big_data_equal_t equal,
		std::size_t *const position
	)
	{
		*position = count;
		std::size_t index = 0u;

		while(index < count)
		{
			if(equal(element_at_const(array, index, unit), target))
			{
				*position = index;
			}

			index++;
		}
	}

	static void binary_search_impl
	(
		const void *const array,
		const void *const target,
		const std::size_t count,
		const std::size_t unit,
		const big_data_greater_t greater,
		const big_data_equal_t equal,
		std::size_t *const position
	)
	{
		*position = count;
		std::size_t low = 0u;
		std::size_t high = count;
		bool found = false;

		while(low < high && !found)
		{
			const std::size_t middle = low + (high - low) / 2u;
			const void *const candidate = element_at_const(array, middle, unit);

			if(equal(candidate, target))
			{
				*position = middle;
				found = true;
			}

			else if(greater(candidate, target))
			{
				high = middle;
			}

			else
			{
				low = middle + 1u;
			}
		}
	}

	bool Big_Data_Utils::generic_array_is_sorted
	(
		const void *const array,
		const std::size_t count,
		const std::size_t element_size,
		const std::uint8_t type
	)
	{
		if(!array)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the array is a null pointer");

			return true;
		}

		if(element_size == 0u || element_size > 8u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the element_size == 0u || element_size > 8u");

			return true;
		}

		std::size_t unit = 0u;
		big_data_greater_t greater = nullptr;
		big_data_equal_t equal = nullptr;
		big_data_finite_t finite = nullptr;
		const std::uint8_t dispatch = select_comparators(type, element_size, count, &unit, &greater, &equal, &finite);

		if(dispatch == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the type is not supported");

			return true;
		}

		if(dispatch == 2u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the element_size is not supported");

			return true;
		}

		if(dispatch == 3u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the array size overflows std::size_t");

			return true;
		}

		if(type == CPP_Utils::TYPE_STRING && validate_string_pointers(array, nullptr, count, false) == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the array contains a null string pointer");

			return true;
		}

		if(finite && validate_finite_array(array, count, unit, finite))
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the array contains a non-finite float");

			return true;
		}

		if(is_sorted_impl(array, count, unit, greater))
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_array_is_sorted, the array is not sorted");

			return true;
		}

		return false;
	}

	bool Big_Data_Utils::generic_insertion_sort
	(
		void *const array,
		const std::size_t count,
		const std::size_t element_size,
		const std::uint8_t type
	)
	{
		if(!array)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_insertion_sort, the array is a null pointer");

			return true;
		}

		if(element_size == 0u || element_size > 8u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_insertion_sort, the element_size == 0u || element_size > 8u");

			return true;
		}

		std::size_t unit = 0u;
		big_data_greater_t greater = nullptr;
		big_data_equal_t equal = nullptr;
		big_data_finite_t finite = nullptr;
		const std::uint8_t dispatch = select_comparators(type, element_size, count, &unit, &greater, &equal, &finite);

		if(dispatch == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_insertion_sort, the type is not supported");

			return true;
		}

		if(dispatch == 2u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_insertion_sort, the element_size is not supported");

			return true;
		}

		if(dispatch == 3u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_insertion_sort, the array size overflows std::size_t");

			return true;
		}

		if(type == CPP_Utils::TYPE_STRING && validate_string_pointers(array, nullptr, count, false) == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_insertion_sort, the array contains a null string pointer");

			return true;
		}

		if(finite && validate_finite_array(array, count, unit, finite))
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_insertion_sort, the array contains a non-finite float");

			return true;
		}

		insertion_sort_impl(array, count, unit, greater);

		return false;
	}

	bool Big_Data_Utils::generic_merge_sort
	(
		void *const array,
		const std::size_t count,
		const std::size_t element_size,
		const std::uint8_t type
	)
	{
		if(!array)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the array is a null pointer");

			return true;
		}

		if(element_size == 0u || element_size > 8u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the element_size == 0u || element_size > 8u");

			return true;
		}

		std::size_t unit = 0u;
		big_data_greater_t greater = nullptr;
		big_data_equal_t equal = nullptr;
		big_data_finite_t finite = nullptr;
		const std::uint8_t dispatch = select_comparators(type, element_size, count, &unit, &greater, &equal, &finite);

		if(dispatch == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the type is not supported");

			return true;
		}

		if(dispatch == 2u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the element_size is not supported");

			return true;
		}

		if(dispatch == 3u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the array size overflows std::size_t");

			return true;
		}

		if(type == CPP_Utils::TYPE_STRING && validate_string_pointers(array, nullptr, count, false) == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the array contains a null string pointer");

			return true;
		}

		if(finite && validate_finite_array(array, count, unit, finite))
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_merge_sort, the array contains a non-finite float");

			return true;
		}

		return merge_sort_impl(array, count, unit, greater);
	}

	bool Big_Data_Utils::generic_linear_search
	(
		const void *const array,
		const void *const target,
		const std::size_t count,
		const std::size_t element_size,
		const std::uint8_t type,
		std::size_t *const position
	)
	{
		if(!array)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the array is a null pointer");

			return true;
		}

		if(!target)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the target is a null pointer");

			return true;
		}

		if(!position)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the position is a null pointer");

			return true;
		}

		if(element_size == 0u || element_size > 8u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the element_size == 0u || element_size > 8u");

			return true;
		}

		std::size_t unit = 0u;
		big_data_greater_t greater = nullptr;
		big_data_equal_t equal = nullptr;
		big_data_finite_t finite = nullptr;
		const std::uint8_t dispatch = select_comparators(type, element_size, count, &unit, &greater, &equal, &finite);

		if(dispatch == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the type is not supported");

			return true;
		}

		if(dispatch == 2u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the element_size is not supported");

			return true;
		}

		if(dispatch == 3u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the array size overflows std::size_t");

			return true;
		}

		if(type == CPP_Utils::TYPE_STRING)
		{
			const std::uint8_t strings = validate_string_pointers(array, target, count, true);

			if(strings == 1u)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the array contains a null string pointer");

				return true;
			}

			if(strings == 2u)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the target is a null string pointer");

				return true;
			}
		}

		if(finite && (validate_finite_array(array, count, unit, finite) || !finite(target)))
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_linear_search, the array or target contains a non-finite float");

			return true;
		}

		linear_search_impl(array, target, count, unit, equal, position);

		return false;
	}

	bool Big_Data_Utils::generic_binary_search
	(
		const void *const array,
		const void *const target,
		const std::size_t count,
		const std::size_t element_size,
		const std::uint8_t type,
		std::size_t *const position
	)
	{
		if(!array)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the array is a null pointer");

			return true;
		}

		if(!target)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the target is a null pointer");

			return true;
		}

		if(!position)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the position is a null pointer");

			return true;
		}

		if(element_size == 0u || element_size > 8u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the element_size == 0u || element_size > 8u");

			return true;
		}

		std::size_t unit = 0u;
		big_data_greater_t greater = nullptr;
		big_data_equal_t equal = nullptr;
		big_data_finite_t finite = nullptr;
		const std::uint8_t dispatch = select_comparators(type, element_size, count, &unit, &greater, &equal, &finite);

		if(dispatch == 1u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the type is not supported");

			return true;
		}

		if(dispatch == 2u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the element_size is not supported");

			return true;
		}

		if(dispatch == 3u)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the array size overflows std::size_t");

			return true;
		}

		if(type == CPP_Utils::TYPE_STRING)
		{
			const std::uint8_t strings = validate_string_pointers(array, target, count, true);

			if(strings == 1u)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the array contains a null string pointer");

				return true;
			}

			if(strings == 2u)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the target is a null string pointer");

				return true;
			}
		}

		if(finite && (validate_finite_array(array, count, unit, finite) || !finite(target)))
		{
			CPP_UTILS_REPORT_ERROR("Error in function Big_Data_Utils::generic_binary_search, the array or target contains a non-finite float");

			return true;
		}

		binary_search_impl(array, target, count, unit, greater, equal, position);

		return false;
	}
}
