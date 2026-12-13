#include <dolphin/gx.h>
#include <dolphin/types.h>
#include <limits.h>

#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/util.h>

GXPosNrmMtx HSD_Index2PosNrmMtx(s32 index)
{
    switch (index) {
    case 0:
        return GX_PNMTX0;
    case 1:
        return GX_PNMTX1;
    case 2:
        return GX_PNMTX2;
    case 3:
        return GX_PNMTX3;
    case 4:
        return GX_PNMTX4;
    case 5:
        return GX_PNMTX5;
    case 6:
        return GX_PNMTX6;
    case 7:
        return GX_PNMTX7;
    case 8:
        return GX_PNMTX8;
    case 9:
        return GX_PNMTX9;
    default:
        HSD_ASSERT(132, 0);
        return GX_PNMTX0;
    }
}

int HSD_GetNbBits(u32 value)
{
    const int bit_width = sizeof(value) * CHAR_BIT;
    int nb_bits;
    int i;

    nb_bits = 0;
    for (i = 0; i < bit_width; i++) {
        if ((value & (1UL << i)) != 0) {
            nb_bits++;
        }
    }

    return nb_bits;
}

void HSD_MulColor(GXColor* a, GXColor* b, GXColor* out)
{
    const u32 channel_max = UCHAR_MAX;

    out->r = a->r * b->r / channel_max;
    out->g = a->g * b->g / channel_max;
    out->b = a->b * b->b / channel_max;
    out->a = a->a * b->a / channel_max;
}
