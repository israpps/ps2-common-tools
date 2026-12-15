#include "irx_imports.h"

int loadModuleAnnoying(const char* path) {
#ifdef OLD_IMPLEMENTATION
    static void* allocptr = NULL;
    int modres = -60;
    int ret = -666;
    int fd = open(path, O_RDONLY);
    if (fd >= 0) {
        int size = lseek(fd, 0, SEEK_END);
        lseek(fd, 0, SEEK_SET);
        if (size > 0) {
            allocptr = AllocSysMemory(ALLOC_FIRST, size, NULL);
            if (allocptr != NULL) {
                int read2 = read(fd, allocptr, size);
                if (read2 > 0) {
                    printf("loading module %s with size %d (sk:%d) at pointer %p\n", path, read2, size, allocptr);
                    int modid = ret = LoadModuleBuffer(allocptr);
                    
                    if (ret > 0) {
                        ret = StartModule(ret, path, 0, NULL, &modres);
                        printf("> %s module id %d ret %d\n", path, modid, modres);
                    } else printf("Failed to loadmodule\n");
                }
            FreeSysMemory(allocptr);
            allocptr = NULL;
            }
        }
    close(fd);
    }
#else
    int ret=1, id;
    id = LoadStartModule(path, 0, NULL, &ret);
    printf("> %s module id %d ret %d\n", path, id, ret);
#endif
    return ret;
}

#ifndef OLD_IMPLEMENTATION
static iop_library_t g_modload_libinfo = {NULL, NULL, 0x100, 0, "modload"};
int sbv_iop_disable_prefix_check() // taken from https://github.com/ps2dev/ps2sdk/pull/989 by UYJULIAN
{
	u32 **modload_exports;
	u32 *funcdata;
	int state;
	CpuSuspendIntr(&state);
	modload_exports = (u32 **)QueryLibraryEntryTable(&g_modload_libinfo);
	CpuResumeIntr(state);
	if ( !modload_exports )
		return -1;
	funcdata = modload_exports[15]; // this export is used to whitelist/blacklist devices to allow/forbid loading plain ELF/IRX
	if ( !funcdata )
		return -2;
	funcdata[0] = 0x03e00008; /* jr $ra */
	funcdata[1] = 0x00001021; /* addiu $v0, $0, 0 */
	FlushIcache();
	return 0;
}
#endif

#define SIZEOF_ARRAY(array) (sizeof(array) / sizeof(array[0]))
const char* modlist [] = {
    "mc0:ACCORER",
    "mc0:ACUART"
};



int _start() {
    #ifndef OLD_IMPLEMENTATION
    if (sbv_iop_disable_prefix_check() != 0)
        printf("HIJACK: FAILED TO CASTRATE MODLOAD[15]()\n");
    #endif
    for (int i = 0; i < SIZEOF_ARRAY(modlist); i++)
        loadModuleAnnoying(modlist[i]);
    
    return MODULE_RESIDENT_END;
}