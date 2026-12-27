#ifndef GEM_PRESETS_H
#define GEM_PRESETS_H

#include "gem.h"
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PRESET_COUNT = 10 };

typedef struct {
    int number;
    const wchar_t *name;
    int rows, cols;
    const char *rows_data[4];
    Move move;
    int scan_only;
} Preset;

const Preset *preset_get(int index);
const wchar_t *preset_name(int index);
State preset_state(const Preset *preset);

#ifdef __cplusplus
}
#endif
#endif
