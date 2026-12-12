#ifndef GSAPI_GSPRIM_TEXT_H
#define GSAPI_GSPRIM_TEXT_H

#include <dolphin/types.h>

#define TEXT_RGBA(r, g, b, a) (((u32)(r) << 24) | ((u32)(g) << 16) | ((u32)(b) << 8) | (u32)(a))

int printText(int posX, int posY, u32 color, const char *text, ...);

#endif
