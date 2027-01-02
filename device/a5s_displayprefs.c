/* libA5sDisplayPrefs: top-level Settings > Display pane (PadDance j85m).
 * Registers A5sDisplayPrefsController (a PSListController loading A5sDisplay.plist)
 * in Preferences.app, injected via LSEnvironment DYLD_INSERT_LIBRARIES. The pane has
 * one switch: "GPU Rendering" (com.skeuse.enhancements key "gpu", default on), read at
 * backboardd launch by a5s_backboardd. Pattern follows Skeuse's SkeuSEPrefsController. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>

extern const char *getprogname(void);

static void *g_ps_list_cls = NULL;

static void *a5s_display_specifiers(void *self, void *sel) {
    (void)sel;
    typedef void *(*ivar_fn)(void *, const char *);
    typedef void *(*get_ivar_fn)(void *, void *);
    typedef void (*set_ivar_fn)(void *, void *, void *);
    typedef void *(*sel_fn)(const char *);
    typedef void *(*cfstr_fn)(void *, const char *, uint32_t);
    typedef void (*cfrel_fn)(void *);
    typedef void *(*msg_load_fn)(void *, void *, void *, void *);

    ivar_fn get_iv = (ivar_fn)dlsym(RTLD_DEFAULT, "class_getInstanceVariable");
    get_ivar_fn read_iv = (get_ivar_fn)dlsym(RTLD_DEFAULT, "object_getIvar");
    set_ivar_fn write_iv = (set_ivar_fn)dlsym(RTLD_DEFAULT, "object_setIvar");
    sel_fn reg_sel = (sel_fn)dlsym(RTLD_DEFAULT, "sel_registerName");
    cfstr_fn mkstr = (cfstr_fn)dlsym(RTLD_DEFAULT, "CFStringCreateWithCString");
    cfrel_fn rel = (cfrel_fn)dlsym(RTLD_DEFAULT, "CFRelease");
    msg_load_fn msg = (msg_load_fn)dlsym(RTLD_DEFAULT, "objc_msgSend");
    if (!get_iv || !read_iv || !write_iv || !reg_sel || !mkstr || !rel || !msg || !g_ps_list_cls)
        return NULL;

    void *iv = get_iv(g_ps_list_cls, "_specifiers");
    if (!iv)
        return NULL;
    void *specs = read_iv(self, iv);
    if (!specs) {
        void *plist_name = mkstr(NULL, "A5sDisplay", 0x08000100);
        if (plist_name) {
            specs = msg(self, reg_sel("loadSpecifiersFromPlistName:target:"), plist_name, self);
            rel(plist_name);
            if (specs) {
                typedef void *(*msg_ret_fn)(void *, void *);
                ((msg_ret_fn)msg)(specs, reg_sel("retain"));
                write_iv(self, iv, specs);
            }
        }
    }
    return specs;
}

__attribute__((constructor))
static void a5s_displayprefs_init(void) {
    const char *prog = getprogname();
    if (!prog || strcmp(prog, "Preferences") != 0)
        return;

    typedef void *(*get_cls_fn)(const char *);
    typedef void *(*alloc_pair_fn)(void *, const char *, size_t);
    typedef int (*add_m_fn)(void *, void *, void *, const char *);
    typedef void (*reg_pair_fn)(void *);
    typedef void *(*sel_fn)(const char *);

    get_cls_fn get_cls = (get_cls_fn)dlsym(RTLD_DEFAULT, "objc_getClass");
    alloc_pair_fn alloc_pair = (alloc_pair_fn)dlsym(RTLD_DEFAULT, "objc_allocateClassPair");
    add_m_fn add_m = (add_m_fn)dlsym(RTLD_DEFAULT, "class_addMethod");
    reg_pair_fn reg_pair = (reg_pair_fn)dlsym(RTLD_DEFAULT, "objc_registerClassPair");
    sel_fn reg_sel = (sel_fn)dlsym(RTLD_DEFAULT, "sel_registerName");
    if (!get_cls || !alloc_pair || !add_m || !reg_pair || !reg_sel)
        return;

    if (get_cls("A5sDisplayPrefsController"))
        return;
    g_ps_list_cls = get_cls("PSListController");
    if (!g_ps_list_cls)
        return;
    void *cls = alloc_pair(g_ps_list_cls, "A5sDisplayPrefsController", 0);
    if (!cls)
        return;
    add_m(cls, reg_sel("specifiers"), (void *)a5s_display_specifiers, "@@:");
    reg_pair(cls);
}
