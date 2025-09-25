#include <windows.h>
#include <tchar.h>
#include <commdlg.h>

#define EDIT_ID 1

// === Глобальные переменные ===
HINSTANCE hInst;
HWND hMainWnd;
HWND hEdit;            // наш EDIT
UINT_PTR idleTimer = 0;
BOOL screenSaverActive = FALSE;
int spriteX = 50, spriteY = 50, dx = 10, dy = 6;

TCHAR currentFile[MAX_PATH] = _T("");
BOOL isModified = FALSE;
BOOL g_internalUpdate = FALSE; // флаг: идёт программное обновление EDIT (не считать как изменение)

// === Прототипы ===
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK AboutDlgProc(HWND, UINT, WPARAM, LPARAM);
void ShowAboutDialog(HWND);
void StartScreenSaver(HWND);
void StopScreenSaver(HWND);
BOOL OpenFileDialog(HWND, LPTSTR);
BOOL SaveFileDialog(HWND, LPTSTR);
BOOL LoadTextFileToEdit(HWND, LPCTSTR);
BOOL SaveTextFileFromEdit(HWND, LPCTSTR);

// === Создание меню ===
HMENU CreateMainMenu() {
    HMENU hMenu = CreateMenu();

    HMENU hFile = CreatePopupMenu();
    AppendMenu(hFile, MF_STRING, 1001, _T("Открыть"));
    AppendMenu(hFile, MF_STRING, 1002, _T("Сохранить"));
    AppendMenu(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFile, MF_STRING, 1003, _T("Выход"));

    HMENU hEditMenu = CreatePopupMenu();
    AppendMenu(hEditMenu, MF_STRING, 2001, _T("Вырезать"));
    AppendMenu(hEditMenu, MF_STRING, 2002, _T("Копировать"));
    AppendMenu(hEditMenu, MF_STRING, 2003, _T("Вставить"));

    HMENU hHelp = CreatePopupMenu();
    AppendMenu(hHelp, MF_STRING, 3001, _T("О программе"));

    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFile, _T("Файл"));
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, _T("Правка"));
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hHelp, _T("Справка"));

    return hMenu;
}

// === Точка входа ===
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {
    hInst = hInstance;

    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = _T("EditorClass");
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClass(&wc);

    hMainWnd = CreateWindowEx(0, wc.lpszClassName, _T("Каркас редактора"),
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        800, 600, NULL, CreateMainMenu(), hInstance, NULL);

    ShowWindow(hMainWnd, nCmdShow);
    UpdateWindow(hMainWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

// === Процедура диалога "О программе" ===
INT_PTR CALLBACK AboutDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_INITDIALOG:
        SetDlgItemText(hDlg, 100, _T("Текстовый редактор\nКисель Полина"));
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// === Показ диалога "О программе" (без .rc) ===
void ShowAboutDialog(HWND hWnd) {
    static BYTE dlgBuffer[1024]; // буфер под шаблон
    DLGTEMPLATE* pDlg = (DLGTEMPLATE*)dlgBuffer;

    // параметры диалога
    pDlg->style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    pDlg->dwExtendedStyle = 0;
    pDlg->cdit = 2; // два элемента
    pDlg->x = 10; pDlg->y = 10; pDlg->cx = 200; pDlg->cy = 80;

    WORD* p = (WORD*)(pDlg + 1);
    *p++ = 0; // меню
    *p++ = 0; // класс
    p += MultiByteToWideChar(CP_ACP, 0, "О программе", -1, (LPWSTR)p, 50);

    // --- STATIC (текст) ---
    DLGITEMTEMPLATE* pItem = (DLGITEMTEMPLATE*)(((ULONG_PTR)p + 3) & ~3);
    pItem->style = WS_CHILD | WS_VISIBLE;
    pItem->dwExtendedStyle = 0;
    pItem->x = 10; pItem->y = 10; pItem->cx = 180; pItem->cy = 20;
    pItem->id = 100;
    p = (WORD*)(pItem + 1);
    *p++ = 0xFFFF; *p++ = 0x0082; // STATIC
    *p++ = 0; // без текста
    *p++ = 0; // без данных

    // --- BUTTON (OK) ---
    pItem = (DLGITEMTEMPLATE*)(((ULONG_PTR)p + 3) & ~3);
    pItem->style = WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON;
    pItem->dwExtendedStyle = 0;
    pItem->x = 70; pItem->y = 40; pItem->cx = 60; pItem->cy = 14;
    pItem->id = IDOK;
    p = (WORD*)(pItem + 1);
    *p++ = 0xFFFF; *p++ = 0x0080; // BUTTON
    *p++ = 0; // без текста
    *p++ = 0; // без данных

    DialogBoxIndirectParam(hInst, pDlg, hWnd, AboutDlgProc, 0);
}

// === Обработчик сообщений окна ===
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HBRUSH hBlackBrush = NULL;

    switch (msg) {
    case WM_CREATE:
        // EDIT
        hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, _T("EDIT"), NULL,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
            ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
            0, 0, 800, 600, hWnd, (HMENU)EDIT_ID, hInst, NULL);

        SetTimer(hWnd, 1, 1000, NULL); // таймер проверки неактивности
        hBlackBrush = CreateSolidBrush(RGB(0, 0, 0));
        break;

    case WM_SIZE:
        if (hEdit) {
            MoveWindow(hEdit, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
        }
        break;

    case WM_COMMAND:
        // 1) Перехватываем EN_CHANGE от EDIT (обычный ввод)
        if (HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) == EDIT_ID) {
            if (!g_internalUpdate) {
                isModified = TRUE;
            }
            break; // EN_CHANGE обработан
        }

        // 2) Меню / команды
        switch (LOWORD(wParam)) {
        case 1001: // Файл → Открыть
            if (OpenFileDialog(hWnd, currentFile)) {
                if (LoadTextFileToEdit(hEdit, currentFile)) {
                    isModified = FALSE;
                }
            }
            break;
        case 1002: // Файл → Сохранить
            if (_tcslen(currentFile) == 0) {
                if (!SaveFileDialog(hWnd, currentFile)) break;
            }
            SaveTextFileFromEdit(hEdit, currentFile);
            break;
        case 1003: // Файл → Выход
            SendMessage(hWnd, WM_CLOSE, 0, 0);
            break;
        case 2001: // Вырезать
            SendMessage(hEdit, WM_CUT, 0, 0);
            isModified = TRUE;
            break;
        case 2002: // Копировать
            SendMessage(hEdit, WM_COPY, 0, 0);
            break;
        case 2003: // Вставить
            SendMessage(hEdit, WM_PASTE, 0, 0);
            isModified = TRUE;
            break;
        case 3001: // Справка → О программе
            ShowAboutDialog(hWnd);
            break;
        }
        break;

    case WM_TIMER:
        if (wParam == 1 && !screenSaverActive) {
            idleTimer++;
            if (idleTimer >= 5) {
                StartScreenSaver(hWnd);
            }
        }
        if (wParam == 2 && screenSaverActive) {
            RECT rc; GetClientRect(hWnd, &rc);
            spriteX += dx; spriteY += dy;
            if (spriteX < 0 || spriteX > rc.right - 50) dx = -dx;
            if (spriteY < 0 || spriteY > rc.bottom - 50) dy = -dy;
            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;

    case WM_MOUSEMOVE:
    case WM_KEYDOWN:
    case WM_LBUTTONDOWN:
        idleTimer = 0;
        if (screenSaverActive) StopScreenSaver(hWnd);
        break;

    case WM_CLOSE:
        if (isModified) {
            int res = MessageBox(hWnd, _T("Файл изменён. Сохранить?"),
                _T("Выход"), MB_YESNOCANCEL | MB_ICONQUESTION);
            if (res == IDYES) {
                if (_tcslen(currentFile) == 0) {
                    // если пользователь отменил диалог — отменяем выход
                    if (!SaveFileDialog(hWnd, currentFile)) return 0;
                }
                if (!SaveTextFileFromEdit(hEdit, currentFile)) {
                    MessageBox(hWnd, _T("Не удалось сохранить файл."), _T("Ошибка"), MB_OK | MB_ICONERROR);
                    return 0;
                }
            }
            else if (res == IDCANCEL) {
                return 0; // отменяем закрытие
            }
        }
        DestroyWindow(hWnd);
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        if (screenSaverActive) {
            FillRect(hdc, &ps.rcPaint, hBlackBrush);
            HBRUSH hBrush = CreateSolidBrush(RGB(255, 0, 0));
            Ellipse(hdc, spriteX, spriteY, spriteX + 50, spriteY + 50);
            DeleteObject(hBrush);
        }
        else {
            TextOut(hdc, 10, 10, _T("Добро пожаловать в редактор!"), 26);
        }

        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY:
        KillTimer(hWnd, 1);
        KillTimer(hWnd, 2);
        DeleteObject(hBlackBrush);
        PostQuitMessage(0);
        break;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

// === Хранитель экрана ===
void StartScreenSaver(HWND hWnd) {
    screenSaverActive = TRUE;
    ShowWindow(hEdit, SW_HIDE);   // скрываем текстовое поле
    SetTimer(hWnd, 2, 40, NULL);
    InvalidateRect(hWnd, NULL, TRUE);
}
void StopScreenSaver(HWND hWnd) {
    screenSaverActive = FALSE;
    KillTimer(hWnd, 2);
    ShowWindow(hEdit, SW_SHOW);   // возвращаем текстовое поле
    InvalidateRect(hWnd, NULL, TRUE);
}

// === Диалоги открытия/сохранения ===
BOOL OpenFileDialog(HWND hWnd, LPTSTR szFile) {
    OPENFILENAME ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = _T("Текстовые файлы\0*.txt\0Все файлы\0*.*\0");
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    return GetOpenFileName(&ofn);
}

BOOL SaveFileDialog(HWND hWnd, LPTSTR szFile) {
    OPENFILENAME ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = _T("Текстовые файлы\0*.txt\0Все файлы\0*.*\0");
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    return GetSaveFileName(&ofn);
}

// === Чтение/запись файла (UNICODE-aware) ===
BOOL LoadTextFileToEdit(HWND hEdit, LPCTSTR pszFileName) {
    HANDLE hFile = CreateFile(pszFileName, GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, 0, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return FALSE;

    DWORD dwSize = GetFileSize(hFile, NULL);
    if (dwSize == INVALID_FILE_SIZE) { CloseHandle(hFile); return FALSE; }

    BYTE* pBuf = (BYTE*)GlobalAlloc(GPTR, dwSize + 1);
    if (!pBuf) { CloseHandle(hFile); return FALSE; }

    DWORD dwRead = 0;
    ReadFile(hFile, pBuf, dwSize, &dwRead, NULL);
    pBuf[dwRead] = 0;

#ifdef UNICODE
    // конвертация CP_ACP -> wide
    int wlen = MultiByteToWideChar(CP_ACP, 0, (LPCSTR)pBuf, -1, NULL, 0);
    WCHAR* wbuf = (WCHAR*)GlobalAlloc(GPTR, wlen * sizeof(WCHAR));
    MultiByteToWideChar(CP_ACP, 0, (LPCSTR)pBuf, -1, wbuf, wlen);
    g_internalUpdate = TRUE;
    SetWindowTextW(hEdit, wbuf);
    g_internalUpdate = FALSE;
    GlobalFree(wbuf);
#else
    g_internalUpdate = TRUE;
    SetWindowTextA(hEdit, (LPCSTR)pBuf);
    g_internalUpdate = FALSE;
#endif

    GlobalFree(pBuf);
    CloseHandle(hFile);
    return TRUE;
}

BOOL SaveTextFileFromEdit(HWND hEdit, LPCTSTR pszFileName) {
    HANDLE hFile = CreateFile(pszFileName, GENERIC_WRITE, 0, NULL,
        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return FALSE;

    BOOL ok = FALSE;

#ifdef UNICODE
    int len = GetWindowTextLengthW(hEdit);
    WCHAR* wbuf = (WCHAR*)GlobalAlloc(GPTR, (len + 1) * sizeof(WCHAR));
    GetWindowTextW(hEdit, wbuf, len + 1);

    int required = WideCharToMultiByte(CP_ACP, 0, wbuf, -1, NULL, 0, NULL, NULL);
    char* abuf = (char*)GlobalAlloc(GPTR, required);
    WideCharToMultiByte(CP_ACP, 0, wbuf, -1, abuf, required, NULL, NULL);

    DWORD toWrite = required - 1; // не записываем завершающий 0
    DWORD dwWritten = 0;
    ok = WriteFile(hFile, abuf, toWrite, &dwWritten, NULL);

    GlobalFree(abuf);
    GlobalFree(wbuf);
#else
    int len = GetWindowTextLengthA(hEdit);
    char* abuf = (char*)GlobalAlloc(GPTR, len + 1);
    GetWindowTextA(hEdit, abuf, len + 1);
    DWORD toWrite = len;
    DWORD dwWritten = 0;
    ok = WriteFile(hFile, abuf, toWrite, &dwWritten, NULL);
    GlobalFree(abuf);
#endif

    CloseHandle(hFile);

    if (ok) isModified = FALSE;
    return ok;
}
