#include "presets.h"
#include <string.h>

static const Preset presets[PRESET_COUNT] = {
    {1, L"A01 顶行三连", 2, 3, {"BRB", "RBG"}, {{0, 1}, {1, 1}}, 0},
    {2, L"A02 双行同时消", 2, 3, {"BRB", "RBR"}, {{0, 1}, {1, 1}}, 0},
    {3, L"A03 首列三连", 3, 2, {"BR", "RB", "BG"}, {{1, 0}, {1, 1}}, 0},
    {4, L"A04 末列三连", 3, 2, {"RB", "BR", "GB"}, {{1, 0}, {1, 1}}, 0},
    {5, L"A05 底行下落", 2, 3, {"RBG", "BRB"}, {{0, 1}, {1, 1}}, 0},
    {6, L"A06 顶行消除", 3, 3, {"BRB", "YBG", "GYR"}, {{0, 1}, {1, 1}}, 0},
    {7, L"A07 横向四连", 2, 4, {"BRBB", "RBGY"}, {{0, 1}, {1, 1}}, 0},
    {8, L"A08 横向五连", 2, 5, {"BBRBB", "RGBYP"}, {{0, 2}, {1, 2}}, 0},
    {9, L"A09 T 形去重", 4, 3, {"GRY", "YRB", "RGR", "BRP"}, {{2, 1}, {3, 1}}, 0},
    {10, L"A10 十字去重", 3, 3, {"GRY", "RRR", "BRG"}, {{0, 0}, {0, 0}}, 1}
};

const Preset *preset_get(int index)
{
    return index >= 0 && index < PRESET_COUNT ? &presets[index] : 0;
}

const wchar_t *preset_name(int index)
{
    const Preset *preset = preset_get(index);
    return preset ? preset->name : L"A??";
}

State preset_state(const Preset *preset)
{
    State state;
    memset(&state, 0, sizeof state);
    if (!preset) return state;
    for (int r = 0; r < preset->rows; r++)
        for (int c = 0; c < preset->cols; c++)
            state.cell[r][c] = preset->rows_data[r][c];
    return state;
}
