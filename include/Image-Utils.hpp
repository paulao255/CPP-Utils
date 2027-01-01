/******************/
/* Include guard: */
/******************/

#ifndef CPP_UTILS_IMAGE_UTILS_HPP
#define CPP_UTILS_IMAGE_UTILS_HPP

/************************************************/
/* Import Error-Utils for macros and error API: */
/************************************************/

#include "Error-Utils.hpp"

/*************************/
/* Library importations: */
/*************************/

#include <cstdint>
#include <vector>

/* C++-Utils namespace: */
namespace CPP_Utils
{
	/* Image-Utils main class: */
	class CPP_UTILS_API Image_Utils
	{
	public:
		/************************************/
		/* Image-Utils type definitions:    */
		/************************************/

		/* Image-Utils image structure that owns its pixel buffer (RAII). */
		struct Image
		{
			/* Image-Utils image width in pixels. */
			std::uint32_t width;

			/* Image-Utils image height in pixels. */
			std::uint32_t height;

			/* Image-Utils number of channels per pixel (3 for RGB, 4 for RGBA). */
			std::uint8_t channels;

			/* Image-Utils pixel buffer owned by std::vector (freed automatically). */
			std::vector<std::uint8_t> data;

			/* Image-Utils constructor that initializes width and height to zero and channels to zero. */
			Image();
		};

		/*************************/
		/* Image-Utils functions: */
		/*************************/

		/* Image-Utils function to save an RGB or RGBA image as a PNG file. */
		static bool save_png(const char *const filename, const Image &image);

		/* Image-Utils function to load a PNG file into an empty image, normalizing it to 8-bit RGB or RGBA. */
		static bool load_png(const char *const filename, Image &image);

		/* Image-Utils function to save an RGB or RGBA image as a JPG file with quality clamped to 0-100. */
		static bool save_jpg(const char *const filename, const Image &image, const signed int quality);

		/* Image-Utils function to load a JPG file into an empty image. */
		static bool load_jpg(const char *const filename, Image &image);

		/* Image-Utils function to flip an image vertically in place. */
		static bool flip_vertical(Image &image);

		/* Image-Utils function to flip an image horizontally in place. */
		static bool flip_horizontal(Image &image);
	};
}

#endif
