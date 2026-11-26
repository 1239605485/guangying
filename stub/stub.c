/*******************************************************************************
 * 光影 Lights And Shadows —— 桌面平台空壳模块
 *
 * 这个 Mod 的渲染实现是 Android 专用（EGL/GLES 后处理），桌面端不做任何渲染介入。
 * 但 TEFKernel 的多人游戏版本校验是按 “模块 pkg_id + version_code” 逐一比对的：
 * 只要一端加载了 lzup.lightsandshadows，另一端也必须加载同名同版本的模块，
 * 否则会提示 missing/extra 而拒绝连接。
 *
 * 因此桌面端提供一个空壳动态库：报告与 Android 版完全一致的模块信息，
 * init/cleanup 均为空操作，不注册任何 Hook，也不依赖 OpenGL。
 *******************************************************************************/

#if defined(_WIN32)
#define STUB_EXPORT __declspec(dllexport)
#define STUB_CALL __cdecl
#else
#define STUB_EXPORT __attribute__((visibility("default")))
#define STUB_CALL
#endif

typedef struct kernel_mod_handle_t kernel_mod_handle_t;

typedef struct kernel_mod_info_t {
    const char *pkg_id;   ///< 唯一包名
    int version_code;     ///< 版本代码
    int api_version;      ///< api 版本
    const char *version;  ///< 版本字符串
} kernel_mod_info_t;

typedef struct kernel_mod_ops_t {
    void (*init_mod)(kernel_mod_handle_t *handle);
    void (*cleanup_mod)(kernel_mod_handle_t *handle);
    kernel_mod_info_t *(*get_info)(void);
} kernel_mod_ops_t;

typedef enum mod_log_level_t {
    MOD_LOG_LEVEL_TRACE = 0,
    MOD_LOG_LEVEL_DEBUG = 1,
    MOD_LOG_LEVEL_INFO = 2,
    MOD_LOG_LEVEL_WARNING = 3,
    MOD_LOG_LEVEL_ERROR = 4,
    MOD_LOG_LEVEL_CRITICAL = 5,
    MOD_LOG_LEVEL_FATAL = 6
} mod_log_level_t;

/* KernelLoader 会把日志函数指针写进这个符号；必须导出，否则它写空指针会崩溃。 */
STUB_EXPORT void (*STUB_CALL mod_logger_write)(mod_log_level_t level, const char *tag,
                                               const char *fmt, ...) = 0;

/* 必须与 Android 版的 g_info 完全一致，否则多人版本校验不通过。 */
static kernel_mod_info_t g_stub_info = {
    .pkg_id = "lzup.lightsandshadows",
    .version_code = 20,
    .api_version = 1,
    .version = "2.6.5-light",
};

static void stub_init_mod(kernel_mod_handle_t *handle) {
    (void) handle;
    if (mod_logger_write)
        mod_logger_write(MOD_LOG_LEVEL_INFO, "LightsAndShadows",
                         "桌面空壳模块已加载：光影渲染仅支持 Android，本平台不做任何介入");
}

static void stub_cleanup_mod(kernel_mod_handle_t *handle) {
    (void) handle;
}

static kernel_mod_info_t *stub_get_info(void) { return &g_stub_info; }

STUB_EXPORT kernel_mod_ops_t *STUB_CALL create_kernel_mod(void) {
    static kernel_mod_ops_t ops = {
        .init_mod = stub_init_mod,
        .cleanup_mod = stub_cleanup_mod,
        .get_info = stub_get_info,
    };
    return &ops;
}

#if defined(_WIN32)
/* 用 -nostdlib 链接时没有 CRT，自带一个最小 DllMain 作为入口点（不依赖任何外部符号）。 */
STUB_EXPORT int __stdcall DllMain(void *module, unsigned long reason, void *reserved) {
    (void) module;
    (void) reason;
    (void) reserved;
    return 1;
}
#endif
