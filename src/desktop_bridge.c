#include<windows.h>
#include<stdint.h>

static void ensure_dpi_aware() {
    static bool initialized = false;
    if (!initialized) {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        initialized = true;
    }
}

void get_screen_size(int32_t* out_width, int32_t* out_height) {
    ensure_dpi_aware();
    if (out_width) *out_width = GetSystemMetrics(SM_CXSCREEN);
    if (out_height) *out_width = GetSystemMetrics(SM_CYSCREEN);
}