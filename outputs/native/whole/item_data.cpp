#include "Sato/ItemObj.h"
#include "JSystem/JKernel/JKRHeap.h"

// PAL r13 = 0x803db240. initMaxDivestedFrame at 0x8021a2a0 loads
// this byte for changes of owner and the next byte for a transfer.
u8 ItemObj::sDivestedFrame = 40; // 0x803d3d94

// PAL 0x80216060, jump table 0x8035fe04. The bounds check is unsigned.
bool ItemObj::IsSpecialItem(int id) {
    switch (id) {
        case 1: case 4: case 7: case 8: case 11: case 12:
        case 14: case 17: case 19: case 21:
            return true;
        default:
            return false;
    }
}

// PAL 0x8021a0b8 selects the same stream as ItemObjMgr.
stRandom *ItemObj::getItemRnd() {
    return stGetRnd(0);
}

// PAL 0x80215174. The count is the live list length, not a kind limit.
int ItemObj::getSuccessionItemNum() {
    return IsSuccessionItem() ? static_cast<int>(_1a4.getNumLinks()) : -1;
}

// PAL 0x80213b20, strings at 0x80342568 and 0x80342580.
const char *ItemObj::getShadowBmdFileName(u8 id) {
    if (id == 0) return "/Item/Item_shadow1.bmd";
    if (id == 1) return "/Item/IBNkage.bmd";
    return nullptr;
}

// PAL 0x8021a1f8. The paired-single multiplies rebuild the working vector
// from the unscaled hand offset each time. Use the named padding regions
// because earlier ARM members can move relative to their PPC offsets.
const JGeometry::TVec3f &ItemObj::getHandOffsetPos() {
    using Vec3 = JGeometry::TVec3f;
    static_assert(sizeof(Vec3) == 12);
    static_assert(__builtin_offsetof(ItemObj, _260) % alignof(Vec3) == 0);
    float xyz[3], scale;
    __builtin_memcpy(xyz, _260 + 12, sizeof xyz);
    __builtin_memcpy(&scale, _299 + (0x2a4 - 0x299), sizeof scale);
    return *new (_260) Vec3(xyz[0]*scale, xyz[1]*scale, xyz[2]*scale);
}
