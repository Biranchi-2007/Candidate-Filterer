// Win32 GUI only. All data logic lives in core/ (cf::Analyzer, cf::readTable).
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include "Analyzer.h"
#include "TableReader.h"

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

enum { ID_BTN_CAND = 101, ID_BTN_COL, ID_COMBO, ID_RADIO_ALL, ID_RADIO_NB, ID_LIST };

static std::wstring W(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

static struct {
    cf::Analyzer analyzer;
    cf::CollegeReport report;
    HWND candBtn, candLbl, colBtn, colLbl, sumGrp, sumTxt, colGrp, colCaption, combo, stats, radioAll, radioNb, list;
    HFONT font;
} g;

static std::wstring pickFile(HWND owner) {
    wchar_t buf[MAX_PATH * 4] = L"";
    OPENFILENAMEW o{};
    o.lStructSize = sizeof o;
    o.hwndOwner = owner;
    o.lpstrFilter = L"Data files (*.csv;*.xlsx)\0*.csv;*.xlsx\0All files (*.*)\0*.*\0";
    o.lpstrFile = buf;
    o.nMaxFile = (DWORD)(sizeof buf / sizeof buf[0]);
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER;
    return GetOpenFileNameW(&o) ? std::wstring(buf) : std::wstring();
}

static void showCollegeControls(bool show) {
    for (HWND h : {g.colGrp, g.colCaption, g.combo, g.stats, g.radioAll, g.radioNb, g.list})
        ShowWindow(h, show ? SW_SHOW : SW_HIDE);
}

static void fillList() {
    const bool nonBbsr = SendMessageW(g.radioNb, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const auto& rows = nonBbsr ? g.report.nonBbsrRows : g.report.all;
    SendMessageW(g.list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g.list);
    int i = 0;
    for (const auto& c : rows) {
        const std::wstring cols[5] = {W(c.id), W(c.name), W(c.email), W(c.institution), W(c.location)};
        LVITEMW it{};
        it.mask = LVIF_TEXT;
        it.iItem = i;
        it.pszText = const_cast<wchar_t*>(cols[0].c_str());
        ListView_InsertItem(g.list, &it);
        for (int k = 1; k < 5; ++k) ListView_SetItemText(g.list, i, k, const_cast<wchar_t*>(cols[k].c_str()));
        ++i;
    }
    SendMessageW(g.list, WM_SETREDRAW, TRUE, 0);
}

static void updateCollege() {
    int sel = (int)SendMessageW(g.combo, CB_GETCURSEL, 0, 0);
    g.report = {};
    if (sel < 0) {
        SetWindowTextW(g.stats, L"Select a college from the dropdown.");
    } else if (!g.analyzer.hasCandidates()) {
        SetWindowTextW(g.stats, L"Upload the Candidate Registration Data to see results.");
    } else {
        const std::string& name = g.analyzer.collegeNames()[(size_t)sel];
        g.report = g.analyzer.collegeReport(name);
        std::wstring t = L"Total registered students from " + W(name) + L" (unique CI/DTID): " + std::to_wstring(g.report.total) +
                         L"\r\nTotal from " + W(name) + L" with TCS Location != TCS BBSR: " + std::to_wstring(g.report.nonBbsr);
        SetWindowTextW(g.stats, t.c_str());
    }
    SetWindowTextW(g.radioAll, (L"All registered students (" + std::to_wstring(g.report.total) + L")").c_str());
    SetWindowTextW(g.radioNb, (L"Only TCS Location != TCS BBSR (" + std::to_wstring(g.report.nonBbsr) + L")").c_str());
    fillList();
}

static void refresh() {
    if (g.analyzer.hasCandidates() && g.analyzer.hasColleges()) {
        auto s = g.analyzer.summary();
        std::wstring t = L"1. Total candidates (unique CI/DTID): " + std::to_wstring(s.total) +
                         L"\r\n2. Total candidates from Odisha: " + std::to_wstring(s.odisha) +
                         L"\r\n3. Odisha candidates with TCS Location == TCS BBSR: " + std::to_wstring(s.odishaBbsr) +
                         L"\r\n4. Odisha candidates with TCS Location != TCS BBSR: " + std::to_wstring(s.odishaNonBbsr);
        SetWindowTextW(g.sumTxt, t.c_str());
    } else {
        SetWindowTextW(g.sumTxt, L"Upload both files to see the summary.");
    }
    updateCollege();
}

static void loadFile(HWND hwnd, bool candidates) {
    std::wstring path = pickFile(hwnd);
    if (path.empty()) return;
    try {
        cf::Table t = cf::readTable(std::filesystem::path(path));
        if (candidates) {
            g.analyzer.setCandidates(t);
            SetWindowTextW(g.candLbl, path.c_str());
        } else {
            g.analyzer.setColleges(t);
            SetWindowTextW(g.colLbl, path.c_str());
            SendMessageW(g.combo, CB_RESETCONTENT, 0, 0);
            for (const auto& n : g.analyzer.collegeNames()) SendMessageW(g.combo, CB_ADDSTRING, 0, (LPARAM)W(n).c_str());
            showCollegeControls(true);                       // dropdown appears only now
        }
        refresh();
    } catch (const std::exception& e) {
        MessageBoxW(hwnd, W(e.what()).c_str(), L"Could not load file", MB_ICONERROR | MB_OK);
    }
}

static void layout(int w, int h) {
    MoveWindow(g.candBtn, 10, 10, 240, 28, TRUE);
    MoveWindow(g.candLbl, 260, 16, w - 270, 20, TRUE);
    MoveWindow(g.colBtn, 10, 46, 240, 28, TRUE);
    MoveWindow(g.colLbl, 260, 52, w - 270, 20, TRUE);
    MoveWindow(g.sumGrp, 10, 84, w - 20, 108, TRUE);
    MoveWindow(g.sumTxt, 24, 104, w - 48, 82, TRUE);
    MoveWindow(g.colGrp, 10, 200, w - 20, h - 210, TRUE);
    MoveWindow(g.colCaption, 24, 226, 60, 20, TRUE);
    MoveWindow(g.combo, 90, 222, w - 120, 300, TRUE);
    MoveWindow(g.stats, 24, 256, w - 48, 40, TRUE);
    MoveWindow(g.radioAll, 24, 300, 260, 22, TRUE);
    MoveWindow(g.radioNb, 300, 300, 300, 22, TRUE);
    MoveWindow(g.list, 24, 328, w - 48, h - 328 - 20, TRUE);
}

static HWND mk(HWND p, const wchar_t* cls, const wchar_t* txt, DWORD style, int id = 0, DWORD ex = 0) {
    return CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, p, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g.candBtn = mk(hwnd, L"BUTTON", L"Upload Candidate Registration Data…", BS_PUSHBUTTON | WS_TABSTOP, ID_BTN_CAND);
        g.candLbl = mk(hwnd, L"STATIC", L"No file selected", SS_LEFT | SS_PATHELLIPSIS);
        g.colBtn  = mk(hwnd, L"BUTTON", L"Upload Odisha College List…", BS_PUSHBUTTON | WS_TABSTOP, ID_BTN_COL);
        g.colLbl  = mk(hwnd, L"STATIC", L"No file selected", SS_LEFT | SS_PATHELLIPSIS);
        g.sumGrp  = mk(hwnd, L"BUTTON", L"Summary", BS_GROUPBOX);
        g.sumTxt  = mk(hwnd, L"STATIC", L"Upload both files to see the summary.", SS_LEFT);
        g.colGrp  = mk(hwnd, L"BUTTON", L"Odisha college", BS_GROUPBOX);
        g.colCaption = mk(hwnd, L"STATIC", L"College:", SS_LEFT);
        g.combo   = mk(hwnd, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ID_COMBO);
        g.stats   = mk(hwnd, L"STATIC", L"", SS_LEFT);
        g.radioAll = mk(hwnd, L"BUTTON", L"All registered students (0)", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, ID_RADIO_ALL);
        g.radioNb  = mk(hwnd, L"BUTTON", L"Only TCS Location != TCS BBSR (0)", BS_AUTORADIOBUTTON, ID_RADIO_NB);
        g.list = mk(hwnd, WC_LISTVIEWW, L"", LVS_REPORT | LVS_SHOWSELALWAYS | WS_TABSTOP, ID_LIST, WS_EX_CLIENTEDGE);
        ListView_SetExtendedListViewStyle(g.list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
        const wchar_t* heads[5] = {L"CI/DTID", L"Name", L"Email", L"InstitutionName", L"TCS Location"};
        const int widths[5] = {110, 180, 250, 200, 140};
        for (int i = 0; i < 5; ++i) {
            LVCOLUMNW c{};
            c.mask = LVCF_TEXT | LVCF_WIDTH;
            c.pszText = const_cast<wchar_t*>(heads[i]);
            c.cx = widths[i];
            SendMessageW(g.list, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&c);
        }
        SendMessageW(g.radioAll, BM_SETCHECK, BST_CHECKED, 0);

        NONCLIENTMETRICSW ncm{ sizeof ncm };
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
        g.font = CreateFontIndirectW(&ncm.lfMessageFont);
        EnumChildWindows(hwnd, [](HWND c, LPARAM) -> BOOL { SendMessageW(c, WM_SETFONT, (WPARAM)g.font, TRUE); return TRUE; }, 0);
        showCollegeControls(false);                          // hidden until college list uploaded
        return 0;
    }
    case WM_SIZE: layout(LOWORD(lp), HIWORD(lp)); return 0;
    case WM_GETMINMAXINFO: { auto* m = (MINMAXINFO*)lp; m->ptMinTrackSize = {820, 560}; return 0; }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN_CAND: loadFile(hwnd, true); break;
        case ID_BTN_COL:  loadFile(hwnd, false); break;
        case ID_COMBO:    if (HIWORD(wp) == CBN_SELCHANGE) updateCollege(); break;
        case ID_RADIO_ALL: case ID_RADIO_NB: fillList(); break;
        }
        return 0;
    case WM_DESTROY: DeleteObject(g.font); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    INITCOMMONCONTROLSEX icc{ sizeof icc, ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"CandidateFilterWnd";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Candidate Registration Filter", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1000, 720, nullptr, nullptr, inst, nullptr);
    ShowWindow(hwnd, show);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    return (int)m.wParam;
}
