/* Compile with -ffunction-sections and linker garbage collection. */
#include "../cellSaveData.c"
#include <assert.h>
uint8_t* vm_base;
uint32_t ppu_vm_size;
int g_resv_store_active;
uint32_t g_ww_lo, g_ww_hi;
ps3_guest_caller_fn g_ps3_guest_caller;
void ppu_resv_break_store(uint64_t ea) { (void)ea; }
void ps3_ww_report_inline(uint32_t a, uint64_t v, int w) { (void)a; (void)v; (void)w; }
int spu_coh_is_reserved(uint32_t a) { (void)a; return 0; }
void spu_coh_notify_write(uint32_t a) { (void)a; }
void spu_lockline_lock(void) {}
void spu_lockline_unlock(void) {}
void ps3_hle_register_ctx(uint32_t nid, const char* name, void (*fn)(ppu_context*))
{ (void)nid; (void)name; (void)fn; assert(!"Unexpected HLE registration in root fixture"); }

int main(int argc, char** argv)
{
    assert(argc == 2);
    assert(ps3_savedata_set_root(argv[1]) == CELL_OK);
    char before[1024]; strcpy(before, s_save_root);
    assert(ps3_savedata_set_root(NULL) == CELL_SAVEDATA_ERROR_PARAM);
    assert(ps3_savedata_set_root("relative/savedata") == CELL_SAVEDATA_ERROR_PARAM);
    char oversized[1025]; memset(oversized, 'x', sizeof oversized); oversized[1024] = 0;
    assert(ps3_savedata_set_root(oversized) == CELL_SAVEDATA_ERROR_PARAM);
    assert(strcmp(before, s_save_root) == 0);
    char trailing[1024]; assert(strlen(before) + 2 < sizeof trailing);
    snprintf(trailing, sizeof trailing, "%s/", before);
    assert(ps3_savedata_set_root(trailing) == CELL_OK);
    assert(strcmp(before, s_save_root) == 0);
    ensure_dirs(s_save_root);
    assert(dir_exists(s_save_root));
    char target[1024];
    assert(build_save_path(target, sizeof target, "TEST00000"));
    assert(strstr(target, "TEST00000"));
    size_t required = strlen(target) + 1;
    assert(build_save_path(target, required, "TEST00000"));
    assert(!build_save_path(target, required - 1, "TEST00000"));
    assert(target[0] == 0);
    assert(!build_save_path(target, 0, "TEST00000"));
    /* A valid-sized parent can still overflow once a payload name is added. */
    char long_parent[1024];
    memset(long_parent, 'x', sizeof long_parent);
    long_parent[0] = '/';
    long_parent[sizeof long_parent - 1] = 0;
    char name[] = "DATA.BIN", byte = 0;
    CellSaveDataFileSet read = {
        .fileOperation = CELL_SAVEDATA_FILEOP_READ,
        .fileType = CELL_SAVEDATA_FILETYPE_NORMALFILE,
        .fileName = name, .fileBuf = &byte, .fileSize = 1, .fileBufSize = 1,
    };
    assert(process_file_op(long_parent, &read) == CELL_SAVEDATA_ERROR_PARAM);
    /* A slot with either metadata name just fitting is valid, but a
     * one-byte overflow must never reach save execution. */
    const size_t limit = sizeof target - sizeof "/PARAM.SFO";
    long_parent[limit] = 0;
    assert(sfo_path_of(target, sizeof target, long_parent));
    assert(strlen(target) == sizeof target - 1);
    assert(strcmp(target + limit + 1, "PARAM.SFO") == 0);
    assert(pfd_path(long_parent, target, sizeof target));
    assert(strlen(target) == sizeof target - 1);
    assert(strcmp(target + limit + 1, "PARAM.PFD") == 0);
    long_parent[limit] = 'x';
    long_parent[limit + 1] = 0;
    assert(!sfo_path_of(target, sizeof target, long_parent) && target[0] == 0);
    assert(!pfd_path(long_parent, target, sizeof target) && target[0] == 0);
    /* The save root and root/slot fit individually; root/slot/PARAM.SFO does not. */
#ifdef _WIN32
    memcpy(long_parent, "C:\\", 3);
#endif
    long_parent[limit + 1 - sizeof "TEST00000"] = 0;
    assert(ps3_savedata_set_root(long_parent) == CELL_OK);
    assert(build_save_path(target, sizeof target, "TEST00000"));
    assert(strlen(target) == limit + 1);
    assert(savedata_execute("TEST00000", 1, NULL, (void*)0x900, NULL, NULL)
           == CELL_SAVEDATA_ERROR_PARAM);
    puts("Savedata root: absolute configuration, rejection preservation and contained parent creation pass");
}
