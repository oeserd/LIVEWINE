#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

typedef BOOL (WINAPI *adjust_window_rect_for_dpi_fn)(RECT *, DWORD, BOOL, DWORD, UINT);
typedef UINT (WINAPI *get_dpi_for_window_fn)(HWND);
typedef BOOL (WINAPI *enable_nonclient_dpi_scaling_fn)(HWND);
typedef BOOL (WINAPI *set_process_dpi_awareness_context_fn)(DPI_AWARENESS_CONTEXT);

static adjust_window_rect_for_dpi_fn adjust_window_rect_for_dpi;
static get_dpi_for_window_fn get_dpi_for_window;
static enable_nonclient_dpi_scaling_fn enable_nonclient_dpi_scaling;
static unsigned int resize_event_count;
static unsigned int resize_request_count;
static BOOL run_resize_loop;
static int initial_width = 1280;
static int initial_height = 720;
static int show_command = SW_MAXIMIZE;
static unsigned int timeout_ms = 1500;

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message)
    {
    case WM_NCCREATE:
        if (enable_nonclient_dpi_scaling) enable_nonclient_dpi_scaling(hwnd);
        break;

    case WM_WINDOWPOSCHANGED:
        if (run_resize_loop && resize_event_count < 256)
        {
            DWORD style = GetWindowLongW(hwnd, GWL_STYLE);
            DWORD ex_style = GetWindowLongW(hwnd, GWL_EXSTYLE);
            UINT dpi = get_dpi_for_window ? get_dpi_for_window(hwnd) : 96;
            RECT window, client, adjusted = {0};
            int adjusted_width, adjusted_height, next_width, next_height;

            GetWindowRect(hwnd, &window);
            GetClientRect(hwnd, &client);
            if (adjust_window_rect_for_dpi)
                adjust_window_rect_for_dpi(&adjusted, style, GetMenu(hwnd) != NULL, ex_style, dpi);
            else
                AdjustWindowRectEx(&adjusted, style, GetMenu(hwnd) != NULL, ex_style);

            adjusted_width = adjusted.right - adjusted.left;
            adjusted_height = adjusted.bottom - adjusted.top;
            next_width = client.right - client.left + adjusted_width;
            next_height = client.bottom - client.top + adjusted_height + MulDiv(dpi, 4, 96);
            resize_event_count++;

            if (resize_event_count <= 20 || !(resize_event_count % 16))
            {
                printf("event=%u requests=%u dpi=%u window=%d,%d %dx%d client=%dx%d adjust=%dx%d next=%dx%d\n",
                       resize_event_count, resize_request_count, dpi,
                       window.left, window.top,
                       window.right - window.left, window.bottom - window.top,
                       client.right - client.left, client.bottom - client.top,
                       adjusted_width, adjusted_height, next_width, next_height);
                fflush(stdout);
            }

            if (next_width != window.right - window.left || next_height != window.bottom - window.top)
            {
                resize_request_count++;
                SetWindowPos(hwnd, NULL, 0, 0, next_width, next_height,
                             SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
            }
        }
        break;

    case WM_TIMER:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    set_process_dpi_awareness_context_fn set_process_dpi_awareness_context;
    WNDCLASSW window_class = {0};
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    HMENU menu;
    HWND hwnd;
    MSG message;
    char mode[16] = "maximized";
    int parsed;

    (void)previous;
    (void)show;

    parsed = sscanf(command_line, "%15s %d %d %u", mode, &initial_width, &initial_height,
                    &timeout_ms);
    if (parsed >= 1)
    {
        if (!strcmp(mode, "normal")) show_command = SW_SHOWNORMAL;
        else if (strcmp(mode, "maximized"))
        {
            fprintf(stderr, "usage: ableton_window_repro.exe [normal|maximized [width height [timeout_ms]]]\n");
            return 4;
        }
    }
    if (initial_width < 1 || initial_height < 1 || timeout_ms < 1) return 5;

    adjust_window_rect_for_dpi = (void *)GetProcAddress(user32, "AdjustWindowRectExForDpi");
    get_dpi_for_window = (void *)GetProcAddress(user32, "GetDpiForWindow");
    enable_nonclient_dpi_scaling = (void *)GetProcAddress(user32, "EnableNonClientDpiScaling");
    set_process_dpi_awareness_context =
        (void *)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
    if (set_process_dpi_awareness_context)
        set_process_dpi_awareness_context(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    else
        SetProcessDPIAware();

    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = L"AbletonWindowResizeRepro";
    if (!RegisterClassW(&window_class)) return 1;

    menu = CreateMenu();
    AppendMenuW(menu, MF_STRING, 1, L"File");
    AppendMenuW(menu, MF_STRING, 2, L"Edit");
    AppendMenuW(menu, MF_STRING, 3, L"Create");
    AppendMenuW(menu, MF_STRING, 4, L"Playback");
    AppendMenuW(menu, MF_STRING, 5, L"View");
    AppendMenuW(menu, MF_STRING, 6, L"Navigate");
    AppendMenuW(menu, MF_STRING, 7, L"Options");
    AppendMenuW(menu, MF_STRING, 8, L"Help");

    hwnd = CreateWindowExW(0, window_class.lpszClassName, L"Ableton window resize reproducer",
                           WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                           initial_width, initial_height,
                           NULL, menu, instance, NULL);
    if (!hwnd) return 2;

    run_resize_loop = TRUE;
    printf("configuration mode=%s initial=%dx%d timeout_ms=%u\n", mode, initial_width,
           initial_height, timeout_ms);
    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);
    SetTimer(hwnd, 1, timeout_ms, NULL);

    while (GetMessageW(&message, NULL, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    printf("result events=%u resize_requests=%u stable=%s\n", resize_event_count,
           resize_request_count, resize_request_count ? "no" : "yes");
    return resize_request_count ? 3 : 0;
}
