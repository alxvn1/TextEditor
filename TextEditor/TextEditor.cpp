#include <windows.h>
#include <tchar.h>

// === Глобальные переменные ===
HINSTANCE hInst;
HWND hMainWnd;
UINT_PTR idleTimer = 0;
BOOL screenSaverActive = FALSE;
int spriteX = 50, spriteY = 50, dx = 5, dy = 3;

// === Прототипы ===
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK AboutDlgProc(HWND, UINT, WPARAM, LPARAM);
void ShowAboutDialog(HWND);
void StartScreenSaver(HWND);
void StopScreenSaver(HWND);

// === Создание меню ===
HMENU CreateMainMenu() {
    HMENU hMenu = CreateMenu();

    HMENU hFile = CreatePopupMenu();
    AppendMenu(hFile, MF_STRING, 1001, _T("Открыть"));
    AppendMenu(hFile, MF_STRING, 1002, _T("Сохранить"));
    AppendMenu(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFile, MF_STRING, 1003, _T("Выход"));

    HMENU hEdit = CreatePopupMenu();
    AppendMenu(hEdit, MF_STRING, 2001, _T("Вырезать"));
    AppendMenu(hEdit, MF_STRING, 2002, _T("Копировать"));
    AppendMenu(hEdit, MF_STRING, 2003, _T("Вставить"));

    HMENU hHelp = CreatePopupMenu();
    AppendMenu(hHelp, MF_STRING, 3001, _T("О программе"));

    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFile, _T("Файл"));
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEdit, _T("Правка"));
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
        SetTimer(hWnd, 1, 1000, NULL); // таймер проверки неактивности
        hBlackBrush = CreateSolidBrush(RGB(0, 0, 0));
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1003: // Файл → Выход
            PostMessage(hWnd, WM_CLOSE, 0, 0);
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
    SetTimer(hWnd, 2, 50, NULL); // обновляем спрайт каждые 50 мс
    InvalidateRect(hWnd, NULL, TRUE);
}

void StopScreenSaver(HWND hWnd) {
    screenSaverActive = FALSE;
    KillTimer(hWnd, 2);
    InvalidateRect(hWnd, NULL, TRUE);
}
