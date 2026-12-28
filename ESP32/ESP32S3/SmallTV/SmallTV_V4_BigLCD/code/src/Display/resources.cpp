#include "paint.h"
#include "bed.h"
#include <esp_heap_caps.h>
#include <cstring>
extern "C" {
#include <esp32s3/rom/miniz.h>
}

extern const uint8_t packedStart[] asm("_binary__pio_tv_assets_bin_start");
extern const uint8_t packedEnd[] asm("_binary__pio_tv_assets_bin_end");
extern const uint8_t rain[] asm("_binary_src_Clock_assets_rain_bin_start");

// One cache for the lifetime of the display. Decode before Wi-Fi allocates its heap.
bool Paint::loadResources(Resources &out)
{
	constexpr size_t screen = 320 * 240 * 2;
	constexpr size_t countdownOffset = 6 * screen;
	constexpr size_t symbolsOffset = countdownOffset + 4 * screen;
	constexpr size_t facesOffset = symbolsOffset + 9 * 92 * 92 * 3;
	constexpr size_t homeOffset = facesOffset + 4 * screen + 10 * 70 * 70 * 2;
	constexpr size_t fontsOffset = homeOffset + HomeAssets::total;
	const size_t packedSize = uintptr_t(packedEnd) - uintptr_t(packedStart);
	if (packedSize <= 4) return false;
	uint32_t fontSize;
	memcpy(&fontSize, packedStart, 4);
	if (fontSize < 48 || fontSize > 2 * 1024 * 1024) return false;

	const size_t total = fontsOffset + fontSize;
	auto *cache = static_cast<uint8_t *>(heap_caps_malloc(total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
	if (!cache) return false;
	// tinfl's dictionary state would consume most of the display task stack.
	auto *state = static_cast<tinfl_decompressor *>(heap_caps_malloc(sizeof(tinfl_decompressor), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
	bool ok = false;
	if (state)
	{
		tinfl_init(state);
		size_t src = packedSize - 4, dst = total;
		const auto status = tinfl_decompress(state, packedStart + 4, &src, cache, cache, &dst,
			TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
		ok = status == TINFL_STATUS_DONE && dst == total && src == packedSize - 4;
		heap_caps_free(state);
	}
	if (!ok)
	{
		heap_caps_free(cache);
		return false;
	}
	out = {cache + fontsOffset, cache, cache + symbolsOffset, cache + facesOffset,
		   rain, cache + countdownOffset, cache + 3 * screen, cache + homeOffset};
	return true;
}
