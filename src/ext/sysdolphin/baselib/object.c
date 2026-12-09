#include <sysdolphin/baselib/class.h>
#include <sysdolphin/baselib/object.h>

void HSD_ObjInit(void)
{
    HSD_ClassInfoInit(&hsd_ObjInfo, &hsdClass, "sysdolphin_base_library", "hsd_obj",
                      sizeof(HSD_ClassInfo), sizeof(HSD_Obj));
}

HSD_ClassInfo hsd_ObjInfo = { HSD_ObjInit };
