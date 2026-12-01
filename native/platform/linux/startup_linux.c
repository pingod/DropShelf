// 开机启动：写一份 XDG autostart 的 .desktop 文件，登录后在后台运行，不弹出窗口。
// 和 Windows 版写注册表 Run 项的作用相同。
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "startup.h"
#include "log.h"

#include <gio/gio.h>
#include <stdlib.h>
#include <string.h>

#define AUTOSTART_FILENAME "io.github.wangmingkun148.DropShelf.desktop"

wchar_t *startup_build_command(const wchar_t *executable)
{
    WStr command = {0};
    wstr_appendf(&command, L"\"%ls\" --background", executable);
    return wstr_take(&command);
}

static wchar_t *autostart_path(void)
{
    const char *root = g_get_user_config_dir();
    wchar_t *wide_root = wide_from_utf8(root, strlen(root));
    if (!wide_root) return NULL;
    wchar_t *folder = path_join(wide_root, L"autostart");
    free(wide_root);
    if (!folder) return NULL;
    wchar_t *file = path_join(folder, L"io.github.wangmingkun148.DropShelf.desktop");
    free(folder);
    return file;
}

/// 开机启动要写一条长期有效的路径。AppImage 运行时把 $APPIMAGE 指向 .AppImage 文件本身，
/// 而 /proc/self/exe 是 /tmp/.mount_XXXX 里的临时可执行文件，程序退出后就没了，
/// 登录时再按它启动只会失败。所以有 $APPIMAGE 时优先用它。
static wchar_t *startup_executable(void)
{
    const char *appimage = getenv("APPIMAGE");
    if (appimage && *appimage)
    {
        wchar_t *path = wide_from_utf8(appimage, strlen(appimage));
        if (path) return path;
    }
    return executable_path();
}

bool startup_set_enabled(bool enabled)
{
    wchar_t *path = autostart_path();
    if (!path) return false;
    if (!enabled)
    {
        bool removed = io_delete_file(path);
        free(path);
        if (removed) return true;
        log_error(L"删除开机启动文件失败");
        return false;
    }
    wchar_t *executable = startup_executable();
    wchar_t *command = startup_build_command(executable);
    free(executable);
    WStr entry = {0};
    wstr_appendf(&entry,
        L"[Desktop Entry]\n"
        L"Type=Application\n"
        L"Name=DropShelf\n"
        L"Comment=拖一拖就收好的置物架\n"
        L"Exec=%ls\n"
        L"Icon=io.github.wangmingkun148.DropShelf\n"
        L"Terminal=false\n"
        L"X-GNOME-Autostart-enabled=true\n"
        L"StartupNotify=false\n",
        command);
    free(command);
    wchar_t *folder = path_directory(path);
    bool ready = folder && directory_create(folder);
    free(folder);
    size_t length = 0;
    char *bytes = utf8_from_wide(entry.data, &length);
    wstr_free(&entry);
    bool written = ready && bytes && file_write_atomic(path, bytes, length);
    free(bytes);
    free(path);
    if (!written) log_error(L"写入开机启动文件失败");
    return written;
}