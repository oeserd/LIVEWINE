#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

static BOOL CALLBACK dump_child(HWND hwnd, LPARAM depth)
{
    char class_name[128] = {0};
    char text[1024] = {0};
    RECT rect;

    GetClassNameA(hwnd, class_name, sizeof(class_name));
    GetWindowTextA(hwnd, text, sizeof(text));
    GetWindowRect(hwnd, &rect);
    printf("  child=%p class=\"%s\" text=\"%s\" rect=%ld,%ld-%ld,%ld\n",
            hwnd, class_name, text, rect.left, rect.top, rect.right, rect.bottom);
    return TRUE;
}

static BOOL CALLBACK dump_window(HWND hwnd, LPARAM unused)
{
    char class_name[128] = {0};
    char text[1024] = {0};
    DWORD pid;
    RECT rect;

    if (!IsWindowVisible(hwnd)) return TRUE;
    GetClassNameA(hwnd, class_name, sizeof(class_name));
    GetWindowTextA(hwnd, text, sizeof(text));
    GetWindowThreadProcessId(hwnd, &pid);
    GetWindowRect(hwnd, &rect);
    printf("window=%p pid=%lu owner=%p class=\"%s\" text=\"%s\" rect=%ld,%ld-%ld,%ld\n",
            hwnd, pid, GetWindow(hwnd, GW_OWNER), class_name, text,
            rect.left, rect.top, rect.right, rect.bottom);
    EnumChildWindows(hwnd, dump_child, 0);
    return TRUE;
}

int main(void)
{
    EnumWindows(dump_window, 0);
    return 0;
}
