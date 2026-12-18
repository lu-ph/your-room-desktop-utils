#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef WIN_DESKTOP_EXPORTS
#define DESKTOP_API __declspec(dllexport)
#else
#define DESKTOP_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

DESKTOP_API void get_screen_size(int32_t* out_width, int32_t* out_height);

DESKTOP_API bool capture_screen_rgba8(uint8_t* out_buffer, int32_t buffer_size);

DESKTOP_API bool force_window_foreground_by_title(const wchar_t* partial_title);

#ifdef __cplusplus
}
#endif
