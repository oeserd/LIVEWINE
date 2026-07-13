#define COBJMACROS

#include <windows.h>
#include <shobjidl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HWND create_owner_window(void)
{
    static const WCHAR class_name[] = L"PortalFileDialogReproOwner";
    WNDCLASSW wc = {0};
    HINSTANCE instance = GetModuleHandleW(NULL);
    HWND window;

    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = class_name;
    RegisterClassW(&wc);

    window = CreateWindowExW(0, class_name, L"Codex Portal Harness Owner",
                             WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                             480, 180, NULL, NULL, instance, NULL);
    if (window)
    {
        ShowWindow(window, SW_SHOW);
        UpdateWindow(window);
    }
    return window;
}

static HRESULT set_current_folder(IFileDialog *dialog)
{
    IShellItem *folder = NULL;
    WCHAR path[MAX_PATH];
    HRESULT hr;

    if (!GetCurrentDirectoryW(sizeof(path) / sizeof(path[0]), path))
        return HRESULT_FROM_WIN32(GetLastError());

    hr = SHCreateItemFromParsingName(path, NULL, &IID_IShellItem, (void **)&folder);
    if (FAILED(hr)) return hr;

    hr = IFileDialog_SetFolder(dialog, folder);
    IShellItem_Release(folder);
    return hr;
}

static int print_result(IFileDialog *dialog)
{
    IShellItem *result = NULL;
    WCHAR *path = NULL;
    HRESULT hr;

    hr = IFileDialog_GetResult(dialog, &result);
    if (FAILED(hr))
    {
        printf("GET_RESULT_FAILED=0x%08x\n", (unsigned int)hr);
        return 3;
    }

    hr = IShellItem_GetDisplayName(result, SIGDN_FILESYSPATH, &path);
    IShellItem_Release(result);
    if (FAILED(hr))
    {
        printf("GET_PATH_FAILED=0x%08x\n", (unsigned int)hr);
        return 4;
    }

    {
        int length = WideCharToMultiByte(CP_UTF8, 0, path, -1, NULL, 0, NULL, NULL);
        char *utf8 = length ? malloc(length) : NULL;

        if (!utf8 || !WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8, length, NULL, NULL))
        {
            free(utf8);
            CoTaskMemFree(path);
            printf("PATH_ENCODING_FAILED=%u\n", GetLastError());
            return 8;
        }
        printf("RESULT=%s\n", utf8);
        free(utf8);
    }
    CoTaskMemFree(path);
    return 0;
}

static int run_dialog(const char *mode, HWND owner)
{
    static const COMDLG_FILTERSPEC filters[] =
    {
        {L"Text files", L"*.txt"},
        {L"All files", L"*.*"},
    };
    IFileDialog *dialog = NULL;
    FILEOPENDIALOGOPTIONS options;
    HRESULT hr;
    BOOL save = !strcmp(mode, "save");
    BOOL expect_cancel = !strcmp(mode, "cancel");
    int ret;

    hr = CoCreateInstance(save ? &CLSID_FileSaveDialog : &CLSID_FileOpenDialog,
                          NULL, CLSCTX_INPROC_SERVER, &IID_IFileDialog,
                          (void **)&dialog);
    if (FAILED(hr))
    {
        printf("CREATE_FAILED=0x%08x\n", (unsigned int)hr);
        return 2;
    }

    IFileDialog_SetTitle(dialog, save ? L"Codex Portal Save Test" :
                                  expect_cancel ? L"Codex Portal Cancel Test" :
                                                  L"Codex Portal Open Test");
    IFileDialog_SetFileTypes(dialog, sizeof(filters) / sizeof(filters[0]), filters);
    IFileDialog_SetFileTypeIndex(dialog, 1);
    if (save) IFileDialog_SetFileName(dialog, L"portal-save-result.txt");

    if (SUCCEEDED(IFileDialog_GetOptions(dialog, &options)))
    {
        options |= FOS_FORCEFILESYSTEM;
        if (!save) options |= FOS_FILEMUSTEXIST;
        IFileDialog_SetOptions(dialog, options);
    }

    hr = set_current_folder(dialog);
    if (FAILED(hr)) printf("SET_FOLDER_FAILED=0x%08x\n", (unsigned int)hr);

    hr = IFileDialog_Show(dialog, owner);
    if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED))
    {
        printf("CANCELLED=0x%08x\n", (unsigned int)hr);
        ret = expect_cancel ? 0 : 5;
    }
    else if (FAILED(hr))
    {
        printf("SHOW_FAILED=0x%08x\n", (unsigned int)hr);
        ret = 6;
    }
    else if (expect_cancel)
    {
        printf("UNEXPECTED_ACCEPT=0x%08x\n", (unsigned int)hr);
        ret = 7;
    }
    else
    {
        ret = print_result(dialog);
    }

    IFileDialog_Release(dialog);
    return ret;
}

int main(int argc, char **argv)
{
    HRESULT hr;
    HWND owner;
    int ret;

    if (argc != 2 || (strcmp(argv[1], "open") && strcmp(argv[1], "save") &&
                      strcmp(argv[1], "cancel")))
    {
        fprintf(stderr, "usage: %s open|save|cancel\n", argv[0]);
        return 64;
    }

    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr))
    {
        printf("COM_INIT_FAILED=0x%08x\n", (unsigned int)hr);
        return 1;
    }

    owner = create_owner_window();
    if (!owner)
    {
        printf("OWNER_CREATE_FAILED=%u\n", GetLastError());
        CoUninitialize();
        return 9;
    }

    ret = run_dialog(argv[1], owner);
    DestroyWindow(owner);
    CoUninitialize();
    return ret;
}
