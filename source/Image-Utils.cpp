#ifndef CPP_UTILS_COMPILE
#include "../include/Image-Utils.hpp"
#include "../include/CPP-Utils.hpp"
#else
#include "Image-Utils.hpp"
#include "CPP-Utils.hpp"
#endif
#include <algorithm>
#include <cerrno>
#include <csetjmp>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>
#include <png.h>
#include <jpeglib.h>

namespace CPP_Utils
{
	static void report_system_error
	(
		const char *const function_name,
		const char *const call_name,
		const std::int64_t error_code
	)
	{
		const char *const safe_function_name = function_name ? function_name : "CPP_Utils::Image_Utils::report_system_error";
		const char *const safe_call_name = call_name ? call_name : "Unknown call";
		const std::int64_t safe_error_code = error_code ? error_code : 1;
		const std::size_t prefix_size =
			std::strlen("Error in function ") + std::strlen(safe_function_name) +
			std::strlen(", function ") + std::strlen(safe_call_name) +
			std::strlen(" failed, error code: ");
		std::uint64_t absolute_code = (safe_error_code < 0) ? (0ull - (std::uint64_t)safe_error_code) : (std::uint64_t)safe_error_code;
		std::size_t error_size = 1u;

		while(absolute_code >= 10u)
		{
			absolute_code /= 10u;
			error_size++;
		}

		if(safe_error_code < 0)
		{
			error_size++;
		}

		char *const prefix = (char *)std::malloc(prefix_size + 1u);

		if(!prefix)
		{
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Image_Utils::report_system_error, function std::malloc failed");

			return;
		}

		std::sprintf(prefix, "Error in function %s, function %s failed, error code: ", safe_function_name, safe_call_name);

		::CPP_Utils::CPP_Utils cpp_utils;

		char *const error_string = cpp_utils.string_write
		(
			prefix,
			&safe_error_code,
			sizeof(safe_error_code),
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
			CPP_UTILS_REPORT_ERROR("Error in function CPP_Utils::Image_Utils::report_system_error, the error string size is invalid");
		}

		std::free(error_string);

		return;
	}

	static void report_image_error(const char *const function_name, const char *const reason)
	{
		char message[256] = {};

		std::snprintf(message, sizeof(message), "Error in function %s, %s", function_name, reason);

		CPP_UTILS_REPORT_ERROR(message);

		return;
	}

	static bool validate_image(const Image_Utils::Image &image, const char *const function_name)
	{
		if(image.data.empty())
		{
			report_image_error(function_name, "the image.data is empty");

			return true;
		}

		if(image.width == 0u || image.height == 0u)
		{
			report_image_error(function_name, "the image.width == 0u || image.height == 0u");

			return true;
		}

		if(image.channels != 3u && image.channels != 4u)
		{
			report_image_error(function_name, "the image.channels != 3u && image.channels != 4u");

			return true;
		}

		const std::size_t height = (std::size_t)image.height;
		const std::size_t channels = (std::size_t)image.channels;

		if((std::size_t)image.width > std::numeric_limits<std::size_t>::max() / channels)
		{
			report_image_error(function_name, "the image dimensions overflow std::size_t");

			return true;
		}

		const std::size_t row_size = (std::size_t)image.width * channels;

		if(height > std::numeric_limits<std::size_t>::max() / row_size)
		{
			report_image_error(function_name, "the image dimensions overflow std::size_t");

			return true;
		}

		if(image.data.size() < row_size * height)
		{
			report_image_error(function_name, "the image.data is smaller than width * height * channels");

			return true;
		}

		return false;
	}

	struct guard_allocation
	{
		void *memory;
		void (*finish)(void *);

		guard_allocation() : memory(nullptr), finish(nullptr)
		{
		}

		~guard_allocation()
		{
			if(memory)
			{
				if(finish)
				{
					finish(memory);
				}

				std::free(memory);
			}

			return;
		}

		guard_allocation(const guard_allocation &) = delete;
		guard_allocation &operator=(const guard_allocation &) = delete;
	};

	struct png_guard
	{
		std::FILE *file;
		png_structp png_ptr;
		png_infop info_ptr;
		jmp_buf jump_buffer;
		const char *function_name;
		const char *failed_call;
		std::int64_t error_code;
		bool writing;

		png_guard(const png_guard &) = delete;
		png_guard &operator=(const png_guard &) = delete;

		void finish()
		{
			if(png_ptr)
			{
				if(writing)
				{
					png_destroy_write_struct(&png_ptr, info_ptr ? &info_ptr : nullptr);
				}

				else
				{
					png_destroy_read_struct(&png_ptr, info_ptr ? &info_ptr : nullptr, nullptr);
				}

				info_ptr = nullptr;
			}

			if(file)
			{
				errno = 0;

				if(std::fclose(file))
				{
					try
					{
						report_system_error(function_name, "std::fclose", (std::int64_t)errno);
					}

					catch(...)
					{
					}

					error_code = 1;
				}

				file = nullptr;
			}

			return;
		}
	};

	static void png_error_callback(png_structp png_ptr, png_const_charp)
	{
		png_guard *const guard = (png_guard *)png_get_error_ptr(png_ptr);

		if(guard)
		{
			guard->error_code = 1;
			std::longjmp(guard->jump_buffer, 1);
		}

		std::abort();
	}

	static void png_warning_callback(png_structp, png_const_charp)
	{
		return;
	}

	struct jpeg_guard
	{
		jpeg_error_mgr error_manager;
		std::FILE *file;
		jpeg_decompress_struct decompress;
		jpeg_compress_struct compress;
		jmp_buf jump_buffer;
		const char *function_name;
		const char *failed_call;
		std::int64_t error_code;
		bool decompress_created;
		bool compress_created;

		jpeg_guard(const jpeg_guard &) = delete;
		jpeg_guard &operator=(const jpeg_guard &) = delete;

		void finish()
		{
			if(decompress_created)
			{
				jpeg_destroy_decompress(&decompress);
				decompress_created = false;
			}

			if(compress_created)
			{
				jpeg_destroy_compress(&compress);
				compress_created = false;
			}

			if(file)
			{
				errno = 0;

				if(std::fclose(file))
				{
					try
					{
						report_system_error(function_name, "std::fclose", (std::int64_t)errno);
					}

					catch(...)
					{
					}

					error_code = 1;
				}

				file = nullptr;
			}

			return;
		}
	};

	static void finish_png_guard(void *const memory)
	{
		((png_guard *)memory)->finish();

		return;
	}

	static void finish_jpeg_guard(void *const memory)
	{
		((jpeg_guard *)memory)->finish();

		return;
	}

	static png_guard *allocate_png_guard
	(
		guard_allocation &allocation,
		const char *const function_name,
		const bool writing
	)
	{
		allocation.memory = std::malloc(sizeof(png_guard));

		if(!allocation.memory)
		{
			report_system_error(function_name, "std::malloc", ENOMEM);

			return nullptr;
		}

		std::memset(allocation.memory, 0, sizeof(png_guard));
		allocation.finish = finish_png_guard;

		png_guard *const guard = (png_guard *)allocation.memory;

		guard->function_name = function_name;
		guard->writing = writing;

		return guard;
	}

	static jpeg_guard *allocate_jpeg_guard
	(
		guard_allocation &allocation,
		const char *const function_name
	)
	{
		allocation.memory = std::malloc(sizeof(jpeg_guard));

		if(!allocation.memory)
		{
			report_system_error(function_name, "std::malloc", ENOMEM);

			return nullptr;
		}

		std::memset(allocation.memory, 0, sizeof(jpeg_guard));
		allocation.finish = finish_jpeg_guard;

		jpeg_guard *const guard = (jpeg_guard *)allocation.memory;

		guard->function_name = function_name;

		return guard;
	}

	static void jpeg_error_exit(j_common_ptr cinfo)
	{
		jpeg_guard *const guard = reinterpret_cast<jpeg_guard *>(cinfo->err);

		guard->error_code = 1;
		std::longjmp(guard->jump_buffer, 1);
	}

	static void jpeg_output_message(j_common_ptr)
	{
		return;
	}

	Image_Utils::Image::Image() : width(0u), height(0u), channels(0u), data()
	{
		return;
	}

	bool Image_Utils::save_png(const char *const filename, const Image &image)
	{
		const char *const function_name = "CPP_Utils::Image_Utils::save_png";

		if(!filename)
		{
			report_image_error(function_name, "the filename is a null pointer");

			return true;
		}

		if(validate_image(image, function_name))
		{
			return true;
		}

		guard_allocation allocation;
		png_guard *const guard = allocate_png_guard(allocation, function_name, true);

		if(!guard)
		{
			return true;
		}

		errno = 0;
		guard->file = std::fopen(filename, "wb");

		if(!guard->file)
		{
			report_system_error(function_name, "std::fopen", (std::int64_t)errno);

			return true;
		}

		if(setjmp(guard->jump_buffer))
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			return true;
		}

		guard->failed_call = "png_create_write_struct";
		guard->png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, guard, png_error_callback, png_warning_callback);

		if(!guard->png_ptr)
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			return true;
		}

		guard->failed_call = "png_create_info_struct";
		guard->info_ptr = png_create_info_struct(guard->png_ptr);

		if(!guard->info_ptr)
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			return true;
		}

		guard->failed_call = "png_init_io";
		png_init_io(guard->png_ptr, guard->file);

		guard->failed_call = "png_set_IHDR";
		png_set_IHDR
		(
			guard->png_ptr,
			guard->info_ptr,
			(png_uint_32)image.width,
			(png_uint_32)image.height,
			8,
			(image.channels == 4u) ? PNG_COLOR_TYPE_RGBA : PNG_COLOR_TYPE_RGB,
			PNG_INTERLACE_NONE,
			PNG_COMPRESSION_TYPE_DEFAULT,
			PNG_FILTER_TYPE_DEFAULT
		);

		guard->failed_call = "png_write_info";
		png_write_info(guard->png_ptr, guard->info_ptr);

		const std::size_t row_bytes = (std::size_t)image.width * (std::size_t)image.channels;

		for(png_uint_32 y = 0u; y < (png_uint_32)image.height; y++)
		{
			guard->failed_call = "png_write_row";
			png_write_row(guard->png_ptr, (png_bytep)(image.data.data() + (std::size_t)y * row_bytes));
		}

		guard->failed_call = "png_write_end";
		png_write_end(guard->png_ptr, nullptr);

		guard->finish();

		return (guard->error_code != 0);
	}

	bool Image_Utils::load_png(const char *const filename, Image &image)
	{
		const char *const function_name = "CPP_Utils::Image_Utils::load_png";

		if(!filename)
		{
			report_image_error(function_name, "the filename is a null pointer");

			return true;
		}

		if(!image.data.empty())
		{
			report_image_error(function_name, "the image.data is not empty");

			return true;
		}

		image.width = 0u;
		image.height = 0u;
		image.channels = 0u;

		guard_allocation allocation;
		png_guard *const guard = allocate_png_guard(allocation, function_name, false);

		if(!guard)
		{
			return true;
		}

		errno = 0;
		guard->file = std::fopen(filename, "rb");

		if(!guard->file)
		{
			report_system_error(function_name, "std::fopen", (std::int64_t)errno);

			return true;
		}

		if(setjmp(guard->jump_buffer))
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			image.data.clear();
			image.width = 0u;
			image.height = 0u;
			image.channels = 0u;

			return true;
		}

		guard->failed_call = "png_create_read_struct";
		guard->png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, guard, png_error_callback, png_warning_callback);

		if(!guard->png_ptr)
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			return true;
		}

		guard->failed_call = "png_create_info_struct";
		guard->info_ptr = png_create_info_struct(guard->png_ptr);

		if(!guard->info_ptr)
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			return true;
		}

		guard->failed_call = "png_init_io";
		png_init_io(guard->png_ptr, guard->file);

		guard->failed_call = "png_read_info";
		png_read_info(guard->png_ptr, guard->info_ptr);

		const png_uint_32 width = png_get_image_width(guard->png_ptr, guard->info_ptr);
		const png_uint_32 height = png_get_image_height(guard->png_ptr, guard->info_ptr);
		const int bit_depth = png_get_bit_depth(guard->png_ptr, guard->info_ptr);
		int color_type = png_get_color_type(guard->png_ptr, guard->info_ptr);

		if(width == 0u || height == 0u)
		{
			report_image_error(function_name, "the PNG image has zero dimensions");

			return true;
		}

		if(color_type == PNG_COLOR_TYPE_PALETTE)
		{
			guard->failed_call = "png_set_palette_to_rgb";
			png_set_palette_to_rgb(guard->png_ptr);
		}

		if(color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
		{
			guard->failed_call = "png_set_expand_gray_1_2_4_to_8";
			png_set_expand_gray_1_2_4_to_8(guard->png_ptr);
		}

		if(png_get_valid(guard->png_ptr, guard->info_ptr, PNG_INFO_tRNS))
		{
			guard->failed_call = "png_set_tRNS_to_alpha";
			png_set_tRNS_to_alpha(guard->png_ptr);
		}

		if(bit_depth == 16)
		{
			guard->failed_call = "png_set_strip_16";
			png_set_strip_16(guard->png_ptr);
		}

		if(color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
		{
			guard->failed_call = "png_set_gray_to_rgb";
			png_set_gray_to_rgb(guard->png_ptr);
		}

		guard->failed_call = "png_read_update_info";
		png_read_update_info(guard->png_ptr, guard->info_ptr);

		color_type = png_get_color_type(guard->png_ptr, guard->info_ptr);
		const std::uint8_t channels = (color_type == PNG_COLOR_TYPE_RGBA) ? 4u : 3u;
		const std::size_t row_bytes = png_get_rowbytes(guard->png_ptr, guard->info_ptr);

		if(row_bytes != (std::size_t)width * (std::size_t)channels)
		{
			report_image_error(function_name, "unsupported PNG row size after transformations");

			return true;
		}

		if((std::size_t)height > std::numeric_limits<std::size_t>::max() / row_bytes)
		{
			report_image_error(function_name, "the PNG image dimensions overflow std::size_t");

			return true;
		}

		try
		{
			image.data.assign(row_bytes * (std::size_t)height, 0u);
		}

		catch(...)
		{
			report_system_error(function_name, "std::vector::assign", ENOMEM);

			return true;
		}

		for(png_uint_32 y = 0u; y < height; y++)
		{
			guard->failed_call = "png_read_row";
			png_read_row(guard->png_ptr, image.data.data() + (std::size_t)y * row_bytes, nullptr);
		}

		guard->failed_call = "png_read_end";
		png_read_end(guard->png_ptr, nullptr);

		image.width = (std::uint32_t)width;
		image.height = (std::uint32_t)height;
		image.channels = channels;

		guard->finish();

		return (guard->error_code != 0);
	}

	bool Image_Utils::save_jpg(const char *const filename, const Image &image, const signed int quality)
	{
		const char *const function_name = "CPP_Utils::Image_Utils::save_jpg";

		if(!filename)
		{
			report_image_error(function_name, "the filename is a null pointer");

			return true;
		}

		if(validate_image(image, function_name))
		{
			return true;
		}

		std::vector<std::uint8_t> rgb_data;

		if(image.channels == 4u)
		{
			const std::size_t pixel_count = (std::size_t)image.width * (std::size_t)image.height;

			try
			{
				rgb_data.resize(pixel_count * 3u);
			}

			catch(...)
			{
				report_system_error(function_name, "std::vector::resize", ENOMEM);

				return true;
			}

			for(std::size_t index = 0u; index < pixel_count; index++)
			{
				rgb_data[index * 3u + 0u] = image.data[index * 4u + 0u];
				rgb_data[index * 3u + 1u] = image.data[index * 4u + 1u];
				rgb_data[index * 3u + 2u] = image.data[index * 4u + 2u];
			}
		}

		guard_allocation allocation;
		jpeg_guard *const guard = allocate_jpeg_guard(allocation, function_name);

		if(!guard)
		{
			return true;
		}

		errno = 0;
		guard->file = std::fopen(filename, "wb");

		if(!guard->file)
		{
			report_system_error(function_name, "std::fopen", (std::int64_t)errno);

			return true;
		}

		jpeg_std_error(&guard->error_manager);
		guard->error_manager.error_exit = jpeg_error_exit;
		guard->error_manager.output_message = jpeg_output_message;
		guard->compress.err = &guard->error_manager;

		const std::uint8_t *const rgb_pointer = (image.channels == 4u) ? rgb_data.data() : image.data.data();

		if(setjmp(guard->jump_buffer))
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			return true;
		}

		guard->failed_call = "jpeg_create_compress";
		jpeg_create_compress(&guard->compress);
		guard->compress_created = true;

		guard->failed_call = "jpeg_stdio_dest";
		jpeg_stdio_dest(&guard->compress, guard->file);

		guard->compress.image_width = (JDIMENSION)image.width;
		guard->compress.image_height = (JDIMENSION)image.height;
		guard->compress.input_components = 3;
		guard->compress.in_color_space = JCS_RGB;

		int clamped_quality = (int)quality;

		if(clamped_quality < 0)
		{
			clamped_quality = 0;
		}

		if(clamped_quality > 100)
		{
			clamped_quality = 100;
		}

		guard->failed_call = "jpeg_set_defaults";
		jpeg_set_defaults(&guard->compress);

		guard->failed_call = "jpeg_set_quality";
		jpeg_set_quality(&guard->compress, clamped_quality, TRUE);

		guard->failed_call = "jpeg_start_compress";
		jpeg_start_compress(&guard->compress, TRUE);

		const std::size_t row_stride = (std::size_t)image.width * 3u;

		while(guard->compress.next_scanline < guard->compress.image_height)
		{
			JSAMPROW row_pointer = (JSAMPROW)(rgb_pointer + (std::size_t)guard->compress.next_scanline * row_stride);

			guard->failed_call = "jpeg_write_scanlines";
			jpeg_write_scanlines(&guard->compress, &row_pointer, 1);
		}

		guard->failed_call = "jpeg_finish_compress";
		jpeg_finish_compress(&guard->compress);

		guard->finish();
		rgb_data.clear();

		return (guard->error_code != 0);
	}

	bool Image_Utils::load_jpg(const char *const filename, Image &image)
	{
		const char *const function_name = "CPP_Utils::Image_Utils::load_jpg";

		if(!filename)
		{
			report_image_error(function_name, "the filename is a null pointer");

			return true;
		}

		if(!image.data.empty())
		{
			report_image_error(function_name, "the image.data is not empty");

			return true;
		}

		image.width = 0u;
		image.height = 0u;
		image.channels = 0u;

		guard_allocation allocation;
		jpeg_guard *const guard = allocate_jpeg_guard(allocation, function_name);

		if(!guard)
		{
			return true;
		}

		errno = 0;
		guard->file = std::fopen(filename, "rb");

		if(!guard->file)
		{
			report_system_error(function_name, "std::fopen", (std::int64_t)errno);

			return true;
		}

		jpeg_std_error(&guard->error_manager);
		guard->error_manager.error_exit = jpeg_error_exit;
		guard->error_manager.output_message = jpeg_output_message;
		guard->decompress.err = &guard->error_manager;

		if(setjmp(guard->jump_buffer))
		{
			report_system_error(function_name, guard->failed_call, guard->error_code);

			image.data.clear();
			image.width = 0u;
			image.height = 0u;
			image.channels = 0u;

			return true;
		}

		guard->failed_call = "jpeg_create_decompress";
		jpeg_create_decompress(&guard->decompress);
		guard->decompress_created = true;

		guard->failed_call = "jpeg_stdio_src";
		jpeg_stdio_src(&guard->decompress, guard->file);

		guard->failed_call = "jpeg_read_header";
		jpeg_read_header(&guard->decompress, TRUE);

		guard->decompress.out_color_space = JCS_RGB;

		guard->failed_call = "jpeg_start_decompress";
		jpeg_start_decompress(&guard->decompress);

		const std::uint32_t width = (std::uint32_t)guard->decompress.output_width;
		const std::uint32_t height = (std::uint32_t)guard->decompress.output_height;
		const std::uint8_t channels = (std::uint8_t)guard->decompress.output_components;

		if(width == 0u || height == 0u)
		{
			report_image_error(function_name, "the JPEG image has zero dimensions");

			return true;
		}

		if(channels != 3u && channels != 4u)
		{
			report_image_error(function_name, "unsupported JPEG output channel count");

			return true;
		}

		const std::size_t row_stride = (std::size_t)width * (std::size_t)channels;

		if((std::size_t)height > std::numeric_limits<std::size_t>::max() / row_stride)
		{
			report_image_error(function_name, "the JPEG image dimensions overflow std::size_t");

			return true;
		}

		try
		{
			image.data.assign(row_stride * (std::size_t)height, 0u);
		}

		catch(...)
		{
			report_system_error(function_name, "std::vector::assign", ENOMEM);

			return true;
		}

		while(guard->decompress.output_scanline < guard->decompress.output_height)
		{
			JSAMPROW row_pointer = image.data.data() + (std::size_t)guard->decompress.output_scanline * row_stride;

			guard->failed_call = "jpeg_read_scanlines";
			jpeg_read_scanlines(&guard->decompress, &row_pointer, 1);
		}

		guard->failed_call = "jpeg_finish_decompress";
		jpeg_finish_decompress(&guard->decompress);

		image.width = width;
		image.height = height;
		image.channels = channels;

		guard->finish();

		return (guard->error_code != 0);
	}

	bool Image_Utils::flip_vertical(Image &image)
	{
		const char *const function_name = "CPP_Utils::Image_Utils::flip_vertical";

		if(validate_image(image, function_name))
		{
			return true;
		}

		const std::size_t row_size = (std::size_t)image.width * (std::size_t)image.channels;

		for(std::uint32_t y = 0u; y < image.height / 2u; y++)
		{
			std::uint8_t *const top = image.data.data() + (std::size_t)y * row_size;
			std::uint8_t *const bottom = image.data.data() + (std::size_t)(image.height - 1u - y) * row_size;

			std::swap_ranges(top, top + row_size, bottom);
		}

		return false;
	}

	bool Image_Utils::flip_horizontal(Image &image)
	{
		const char *const function_name = "CPP_Utils::Image_Utils::flip_horizontal";

		if(validate_image(image, function_name))
		{
			return true;
		}

		const std::size_t channels = (std::size_t)image.channels;
		const std::size_t row_size = (std::size_t)image.width * channels;

		for(std::uint32_t y = 0u; y < image.height; y++)
		{
			std::uint8_t *const row = image.data.data() + (std::size_t)y * row_size;

			for(std::uint32_t x = 0u; x < image.width / 2u; x++)
			{
				std::uint8_t *const left = row + (std::size_t)x * channels;
				std::uint8_t *const right = row + (std::size_t)(image.width - 1u - x) * channels;

				for(std::size_t c = 0u; c < channels; c++)
				{
					std::swap(left[c], right[c]);
				}
			}
		}

		return false;
	}
}
