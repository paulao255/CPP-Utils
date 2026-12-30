#ifndef CPP_UTILS_COMPILE
#include "../include/Math-Utils.hpp"
#else
#include "Math-Utils.hpp"
#endif
#include <cmath>
#include <cfloat>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/*************************/
	/* Math-Utils constants: */
	/*************************/

	const float Math_Utils::PI_FLOAT32 = 3.141592653589793f;
	const float Math_Utils::E_FLOAT32 = 2.718281828459045f;
	const double Math_Utils::PI_FLOAT64 = 3.141592653589793;
	const double Math_Utils::E_FLOAT64 = 2.718281828459045;

	const float Math_Utils::MINIMUM_CELSIUS_FLOAT32 = -273.15f;
	const float Math_Utils::MINIMUM_FAHRENHEIT_FLOAT32 = -459.67f;
	const float Math_Utils::MINIMUM_KELVIN_FLOAT32 = 0.0f;
	const double Math_Utils::MINIMUM_CELSIUS_FLOAT64 = -273.15;
	const double Math_Utils::MINIMUM_FAHRENHEIT_FLOAT64 = -459.67;
	const double Math_Utils::MINIMUM_KELVIN_FLOAT64 = 0.0;

	/*************************/
	/* Math-Utils functions: */
	/*************************/

	bool Math_Utils::generic_summation
	(
		const void *const lower_bound,
		const void *const upper_bound,
		const void *(*const f)(const void *const i, const std::size_t f_element_size),
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!lower_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the lower_bound is a null pointer");

			return true;
		}

		if(!upper_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the upper_bound is a null pointer");

			return true;
		}

		if(!f)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the f is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_lower_bound = *(float *)lower_bound;
			float type_upper_bound = *(float *)upper_bound;
			float accumulator = 0.0f;
			float counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation type_lower_bound is greater than type_upper_bound");

				return true;
			}

			float previous_counter = type_lower_bound;
			bool first_counter = true;

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				float current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					float type_term = *(float *)term_pointer;
					float previous_accumulator = accumulator;
					accumulator += type_term;

					if(accumulator > FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is greater than FLT_MAX");

						return true;
					}

					if(accumulator < -FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is less than -FLT_MAX");

						return true;
					}

					if(previous_accumulator != 0.0f && type_term != 0.0f && accumulator == previous_accumulator && (previous_accumulator > 0.0f ? type_term > 0.0f : type_term < 0.0f))
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, overflow");

						return true;
					}
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_lower_bound = *(double *)lower_bound;
			double type_upper_bound = *(double *)upper_bound;
			double accumulator = 0.0;
			double counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation type_lower_bound is greater than type_upper_bound");

				return true;
			}

			double previous_counter = type_lower_bound;
			bool first_counter = true;

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				double current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					double type_term = *(double *)term_pointer;
					double previous_accumulator = accumulator;
					accumulator += type_term;

					if(accumulator > DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is greater than DBL_MAX");

						return true;
					}

					if(accumulator < -DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, accumulator is less than -DBL_MAX");

						return true;
					}

					if(previous_accumulator != 0.0 && type_term != 0.0 && accumulator == previous_accumulator && (previous_accumulator > 0.0 ? type_term > 0.0 : type_term < 0.0))
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, overflow");

						return true;
					}
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_summation, element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_product
	(
		const void *const lower_bound,
		const void *const upper_bound,
		const void *(*const f)(const void *const i, const std::size_t f_element_size),
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!lower_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the lower_bound is a null pointer");

			return true;
		}

		if(!upper_bound)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the upper_bound is a null pointer");

			return true;
		}

		if(!f)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the f is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_lower_bound = *(float *)lower_bound;
			float type_upper_bound = *(float *)upper_bound;
			float accumulator = 1.0f;
			float counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the type_lower_bound is greater than type_upper_bound");

				return true;
			}

			float previous_counter = type_lower_bound;
			bool first_counter = true;

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				float current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					float type_term = *(float *)term_pointer;
					accumulator *= type_term;

					if(accumulator > FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is greater than FLT_MAX");

						return true;
					}

					if(accumulator < -FLT_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is less than -FLT_MAX");

						return true;
					}

					if(type_term != 0.0f && accumulator == 0.0f)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, overflow");

						return true;
					}
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_lower_bound = *(double *)lower_bound;
			double type_upper_bound = *(double *)upper_bound;
			double accumulator = 1.0;
			double counter;

			if(type_lower_bound > type_upper_bound)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, type_lower_bound is greater than type_upper_bound");

				return true;
			}

			double previous_counter = type_lower_bound;
			bool first_counter = true;

			for(counter = type_lower_bound; counter <= type_upper_bound; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				double current_value = counter;
				const void *const term_pointer = f((void *)&current_value, element_size);

				if(!term_pointer)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the term_pointer is a null pointer");

					return true;
				}

				else
				{
					double type_term = *(double *)term_pointer;
					accumulator *= type_term;

					if(accumulator > DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is greater than DBL_MAX");

						return true;
					}

					if(accumulator < -DBL_MAX)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the accumulator is less than -DBL_MAX");

						return true;
					}

					if(type_term != 0.0 && accumulator == 0.0)
					{
						CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, overflow");

						return true;
					}
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_product, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_termial
	(
		const void *const value,
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!value)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the value is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_value = *(float *)value;
			float accumulator = 0.0f;
			float counter;

			if(type_value < 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the value is negative");

				return true;
			}

			float previous_counter = 1.0f;
			bool first_counter = true;

			for(counter = 1.0f; counter <= type_value; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				accumulator += counter;

				if(accumulator > FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is greater than FLT_MAX");

					return true;
				}

				if(accumulator < -FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is less than -FLT_MAX");

					return true;
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_value = *(double *)value;
			double accumulator = 0.0;
			double counter;

			if(type_value < 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the value is negative");

				return true;
			}

			double previous_counter = 1.0;
			bool first_counter = true;

			for(counter = 1.0; counter <= type_value; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				accumulator += counter;

				if(accumulator > DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is greater than DBL_MAX");

					return true;
				}

				if(accumulator < -DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the accumulator is less than -DBL_MAX");

					return true;
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_termial, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_factorial
	(
		const void *const value,
		const std::size_t element_size,
		const void *const result
	)
	{
		if(!value)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the value is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_value = *(float *)value;
			float accumulator = 1.0f;
			float counter;

			if(type_value < 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the type_value is negative");

				return true;
			}

			float previous_counter = 2.0f;
			bool first_counter = true;

			for(counter = 2.0f; counter <= type_value; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				accumulator *= counter;

				if(accumulator > FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is greater than FLT_MAX");

					return true;
				}

				if(accumulator < -FLT_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is less than -FLT_MAX");

					return true;
				}

				if(accumulator == 0.0f)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is equal to zero");

					return true;
				}
			}

			*(float *)result = accumulator;
		}

		else if(element_size == 8u)
		{
			double type_value = *(double *)value;
			double accumulator = 1.0;
			double counter;

			if(type_value < 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the type_value is negative");

				return true;
			}

			double previous_counter = 2.0;
			bool first_counter = true;

			for(counter = 2.0; counter <= type_value; counter++)
			{
				if(!first_counter && counter == previous_counter)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the counter cannot be incremented (precision limit)");

					return true;
				}

				first_counter = false;
				previous_counter = counter;

				accumulator *= counter;

				if(accumulator > DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is greater than DBL_MAX");

					return true;
				}

				if(accumulator < -DBL_MAX)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is less than -DBL_MAX");

					return true;
				}

				if(accumulator == 0.0)
				{
					CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the accumulator is equal to zero");

					return true;
				}
			}

			*(double *)result = accumulator;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_factorial, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_log_base
	(
		const void *const base,
		const void *const value,
		const std::size_t element_size,
		void *const result
	)
	{
		if(!base)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the base is a null pointer");

			return true;
		}

		if(!value)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the value is a null pointer");

			return true;
		}

		if(!result)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the result is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float type_base = *(float *)base;
			float type_value = *(float *)value;

			if(type_base <= 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is less than or equal to zero");

				return true;
			}

			if(type_base == 1.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is equal to one");

				return true;
			}

			if(type_value <= 0.0f)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_value is less than or equal to zero");

				return true;
			}

			*(float *)result = (float)(log((double)type_value) / log((double)type_base));
		}

		else if(element_size == 8u)
		{
			double type_base = *(double *)base;
			double type_value = *(double *)value;

			if(type_base <= 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is less than or equal to zero");

				return true;
			}

			if(type_base == 1.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_base is equal to one");

				return true;
			}

			if(type_value <= 0.0)
			{
				CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the type_value is less than or equal to zero");

				return true;
			}

			*(double *)result = log(type_value) / log(type_base);
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_log_base, the element_size is not supported");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_kelvin_to_celsius
	(
		const void *const kelvin_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!kelvin_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_celsius, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_celsius, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float kelvin_value = *(float *)kelvin_value_pointer;
			*(float *)output = kelvin_value - 273.15f;
		}

		else if(element_size == 8u)
		{
			double kelvin_value = *(double *)kelvin_value_pointer;
			*(double *)output = kelvin_value - 273.15;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_celsius, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_kelvin_to_fahrenheit
	(
		const void *const kelvin_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!kelvin_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_fahrenheit, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_fahrenheit, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float kelvin_value = *(float *)kelvin_value_pointer;
			*(float *)output = kelvin_value * (9.0f / 5.0f) - 459.67f;
		}

		else if(element_size == 8u)
		{
			double kelvin_value = *(double *)kelvin_value_pointer;
			*(double *)output = kelvin_value * (9.0 / 5.0) - 459.67;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_kelvin_to_fahrenheit, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_celsius_to_fahrenheit
	(
		const void *const celsius_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!celsius_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_fahrenheit, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_fahrenheit, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float celsius_value = *(float *)celsius_value_pointer;
			*(float *)output = celsius_value * (9.0f / 5.0f) + 32.0f;
		}

		else if(element_size == 8u)
		{
			double celsius_value = *(double *)celsius_value_pointer;
			*(double *)output = celsius_value * (9.0 / 5.0) + 32.0;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_fahrenheit, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_celsius_to_kelvin
	(
		const void *const celsius_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!celsius_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_kelvin, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_kelvin, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float celsius_value = *(float *)celsius_value_pointer;
			*(float *)output = celsius_value + 273.15f;
		}

		else if(element_size == 8u)
		{
			double celsius_value = *(double *)celsius_value_pointer;
			*(double *)output = celsius_value + 273.15;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_celsius_to_kelvin, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_fahrenheit_to_celsius
	(
		const void *const fahrenheit_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!fahrenheit_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_celsius, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_celsius, the celsius_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float fahrenheit_value = *(float *)fahrenheit_value_pointer;
			*(float *)output = (fahrenheit_value - 32.0f) * (5.0f / 9.0f);
		}

		else if(element_size == 8u)
		{
			double fahrenheit_value = *(double *)fahrenheit_value_pointer;
			*(double *)output = (fahrenheit_value - 32.0) * (5.0 / 9.0);
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_celsius, the element_size is invalid");

			return true;
		}

		return false;
	}

	bool Math_Utils::generic_fahrenheit_to_kelvin
	(
		const void *const fahrenheit_value_pointer,
		std::size_t element_size,
		void *const output
	)
	{
		if(!fahrenheit_value_pointer)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_kelvin, the fahrenheit_value_pointer is a null pointer");

			return true;
		}

		if(!output)
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_kelvin, the kelvin_value_pointer is a null pointer");

			return true;
		}

		if(element_size == 4u)
		{
			float fahrenheit_value = *(float *)fahrenheit_value_pointer;
			*(float *)output = (fahrenheit_value - 32.0f) * (5.0f / 9.0f) + 273.15f;
		}

		else if(element_size == 8u)
		{
			double fahrenheit_value = *(double *)fahrenheit_value_pointer;
			*(double *)output = (fahrenheit_value - 32.0) * (5.0 / 9.0) + 273.15;
		}

		else
		{
			CPP_UTILS_REPORT_ERROR("Error in function Math_Utils::generic_fahrenheit_to_kelvin, the element_size is invalid");

			return true;
		}

		return false;
	}
}
