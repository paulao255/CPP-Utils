/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_MATH_UTILS_HPP
#define CPP_UTILS_MATH_UTILS_HPP

/************************************************/
/* Import Error-Utils for macros and error API: */
/************************************************/

#include "Error-Utils.hpp"
#include <cstddef>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Math-Utils main class: */
	class CPP_UTILS_API Math_Utils
	{
	public:
		/*************************/
		/* Math-Utils constants: */
		/*************************/

		/* Math-Utils PI constant using a 32 bits float type: */
		static const float PI_FLOAT32;

		/* Math-Utils Euler constant using a 32 bits float type: */
		static const float E_FLOAT32;

		/* Math-Utils PI constant using a 64 bits float type: */
		static const double PI_FLOAT64;

		/* Math-Utils Euler constant using a 64 bits float type: */
		static const double E_FLOAT64;

		/* Math-Utils minimum Celsius temperature constant (in float): */
		static const float MINIMUM_CELSIUS_FLOAT32;

		/* Math-Utils minimum Fahrenheit temperature constant (in float): */
		static const float MINIMUM_FAHRENHEIT_FLOAT32;

		/* Math-Utils minimum Kelvin temperature constant (in float): */
		static const float MINIMUM_KELVIN_FLOAT32;

		/* Math-Utils minimum Celsius temperature constant (in double): */
		static const double MINIMUM_CELSIUS_FLOAT64;

		/* Math-Utils minimum Fahrenheit temperature constant (in double): */
		static const double MINIMUM_FAHRENHEIT_FLOAT64;

		/* Math-Utils minimum Kelvin temperature constant (in double): */
		static const double MINIMUM_KELVIN_FLOAT64;

		/*************************/
		/* Math-Utils functions: */
		/*************************/

		/* Math-Utils function to calculate the summation of a sequence: */
		bool generic_summation
		(
			const void *const lower_bound,
			const void *const upper_bound,
			const void *(*const f)(const void *const i, const std::size_t f_element_size),
			const std::size_t element_size,
			void *const result
		);

		/* Math-Utils function to calculate the product of a sequence: */
		bool generic_product
		(
			const void *const lower_bound,
			const void *const upper_bound,
			const void *(*const f)(const void *const i, const std::size_t f_element_size),
			const std::size_t element_size,
			void *const result
		);

		/* Math-Utils function to calculate the termial of a number: */
		bool generic_termial
		(
			const void *const value,
			const std::size_t element_size,
			void *const result
		);

		/* Math-Utils function to calculate the factorial of a number: */
		bool generic_factorial
		(
			const void *const value,
			const std::size_t element_size,
			void *const result
		);

		/* Math-Utils function to calculate the logarithm of a number in a given base: */
		bool generic_log_base
		(
			const void *const base,
			const void *const value,
			const std::size_t element_size,
			void *const result
		);

		/* Math-Utils generic Kelvin to Celsius conversion function: */
		bool generic_kelvin_to_celsius
		(
			const void *const kelvin_value_pointer,
			std::size_t element_size,
			void *const output
		);

		/* Math-Utils generic Kelvin to Fahrenheit conversion function: */
		bool generic_kelvin_to_fahrenheit
		(
			const void *const kelvin_value_pointer,
			std::size_t element_size,
			void *const output
		);

		/* Math-Utils generic Celsius to Fahrenheit conversion function: */
		bool generic_celsius_to_fahrenheit
		(
			const void *const celsius_value_pointer,
			std::size_t element_size,
			void *const output
		);

		/* Math-Utils generic Celsius to Kelvin conversion function: */
		bool generic_celsius_to_kelvin
		(
			const void *const celsius_value_pointer,
			std::size_t element_size,
			void *const output
		);

		/* Math-Utils generic Fahrenheit to Celsius conversion function: */
		bool generic_fahrenheit_to_celsius
		(
			const void *const fahrenheit_value_pointer,
			std::size_t element_size,
			void *const output
		);

		/* Math-Utils generic Fahrenheit to Kelvin conversion function: */
		bool generic_fahrenheit_to_kelvin
		(
			const void *const fahrenheit_value_pointer,
			std::size_t element_size,
			void *const output
		);
	};
}

#endif
