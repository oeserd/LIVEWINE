#define UNICODE
#define _UNICODE

#include <windows.h>
#include <stdio.h>

struct window_candidate
{
    HWND window;
    ULONGLONG area;
};

static BOOL contains_text(const WCHAR *text, const WCHAR *needle)
{
    int text_length = lstrlenW(text);
    int needle_length = lstrlenW(needle);
    int i;

    for (i = 0; i <= text_length - needle_length; ++i)
        if (CompareStringOrdinal(text + i, needle_length, needle, needle_length, FALSE) == CSTR_EQUAL)
            return TRUE;

    return FALSE;
}

static BOOL CALLBACK find_ableton_window(HWND window, LPARAM parameter)
{
    struct window_candidate *candidate = (struct window_candidate *)parameter;
    WCHAR class_name[128];
    WCHAR title[512];
    RECT rect;
    ULONGLONG area;

    if (!GetClassNameW(window, class_name, ARRAYSIZE(class_name)))
        return TRUE;
    if (lstrlenW(class_name) < 19
            || CompareStringOrdinal(class_name, 19, L"Ableton Live Window", 19, FALSE) != CSTR_EQUAL)
        return TRUE;

    GetWindowTextW(window, title, ARRAYSIZE(title));
    if (!contains_text(title, L" - Ableton Live"))
        return TRUE;
    if (!GetWindowRect(window, &rect))
        return TRUE;
    if (!IsIconic(window)
            && (rect.right - rect.left < 640 || rect.bottom - rect.top < 480))
        return TRUE;

    area = (ULONGLONG)(rect.right - rect.left) * (rect.bottom - rect.top);
    if (area > candidate->area)
    {
        candidate->window = window;
        candidate->area = area;
    }

    return TRUE;
}

int main(void)
{
    struct window_candidate candidate = {0};
    MONITORINFO monitor = {0};
    RECT rect;

    EnumWindows(find_ableton_window, (LPARAM)&candidate);
    if (!candidate.window)
    {
        fputs("Ableton window not found\n", stderr);
        return 1;
    }

    GetWindowRect(candidate.window, &rect);
    monitor.cbSize = sizeof(monitor);

    printf("Ableton hwnd=%p rect=%d,%d-%d,%d visible=%d iconic=%d\n",
            candidate.window, rect.left, rect.top, rect.right, rect.bottom,
            IsWindowVisible(candidate.window), IsIconic(candidate.window));

    ShowWindowAsync(candidate.window, SW_RESTORE);
    if (GetMonitorInfoW(MonitorFromWindow(candidate.window, MONITOR_DEFAULTTOPRIMARY), &monitor))
    {
        SetWindowPos(candidate.window, HWND_TOPMOST,
                monitor.rcWork.left, monitor.rcWork.top,
                monitor.rcWork.right - monitor.rcWork.left,
                monitor.rcWork.bottom - monitor.rcWork.top,
                SWP_ASYNCWINDOWPOS | SWP_SHOWWINDOW);
    }
    BringWindowToTop(candidate.window);
    SetForegroundWindow(candidate.window);
    ShowWindowAsync(candidate.window, SW_MAXIMIZE);
    SetWindowPos(candidate.window, HWND_NOTOPMOST, 0, 0, 0, 0,
            SWP_ASYNCWINDOWPOS | SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    return 0;
}
