// Simple Windows GUI (Win32). The algorithms come from scheduler.cpp; this file only contains the window.
#include <windows.h>
#include <commctrl.h>
#include <cstdlib>
#include <string>
#include <vector>
#include "scheduler.hpp"
#include "ui_core.hpp"

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#endif

enum {
    ID_ARRIVAL = 201, ID_BURST = 202, ID_PRIORITY = 203, ID_ADD = 204, ID_LIST = 205,
    ID_REMOVE = 206, ID_CLEAR = 207, ID_ALGO = 102, ID_QUANTUM = 103, ID_RUN = 104, ID_OUTPUT = 105
};

static HWND hLblTitle, hLblArr, hLblBurst, hLblPrio, hArr, hBurst, hPrio, hAdd, hList;
static HWND hRemove, hClear, hLblAlgo, hAlgo, hLblQ, hQuantum, hRun, hOutput;
static HFONT hFont, hMono;

// The process table (shown in the list view on the left)
static std::vector<Process> g_procs;

// Gantt data of the last algorithm that was run (drawn in the window)
static std::vector<GanttEntry> g_gantt;
static bool g_has_gantt = false;
static RECT g_gantt_rect = {0, 0, 0, 0};

static std::string get_text(HWND h) {
    int len = GetWindowTextLengthA(h);
    std::string s(len + 1, '\0');
    GetWindowTextA(h, &s[0], len + 1);
    s.resize(len);
    return s;
}

static void warn(HWND hwnd, const char* text) {
    MessageBoxA(hwnd, text, "Invalid input", MB_OK | MB_ICONWARNING);
}

// Rebuilds the table rows from g_procs
static void refresh_list() {
    SendMessageA(hList, LVM_DELETEALLITEMS, 0, 0);
    for (int i = 0; i < (int)g_procs.size(); i++) {
        const Process& p = g_procs[i];
        std::string cols[4] = {"P" + std::to_string(p.id), std::to_string(p.arrival_time),
                               std::to_string(p.burst_time), std::to_string(p.priority)};

        LVITEMA item = {};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.iSubItem = 0;
        item.pszText = const_cast<char*>(cols[0].c_str());
        SendMessageA(hList, LVM_INSERTITEMA, 0, (LPARAM)&item);

        for (int c = 1; c < 4; c++) {
            LVITEMA sub = {};
            sub.iSubItem = c;
            sub.pszText = const_cast<char*>(cols[c].c_str());
            SendMessageA(hList, LVM_SETITEMTEXTA, i, (LPARAM)&sub);
        }
    }
}

static void renumber() {
    for (int i = 0; i < (int)g_procs.size(); i++) g_procs[i].id = i + 1;
}

static void add_process(HWND hwnd) {
    std::string a = get_text(hArr), b = get_text(hBurst), p = get_text(hPrio);
    if (a.empty() || b.empty()) {
        warn(hwnd, "Enter both arrival time and burst time");
        return;
    }
    int at = atoi(a.c_str());
    int bt = atoi(b.c_str());
    int pr = p.empty() ? 1 : atoi(p.c_str());   // priority defaults to 1
    if (bt <= 0) {
        warn(hwnd, "Burst time must be 1 or greater");
        return;
    }
    if (at > 10000 || bt > 10000 || pr > 10000) {
        warn(hwnd, "Values must be 10000 or smaller");
        return;
    }
    Process proc = {(int)g_procs.size() + 1, at, bt, pr, 0, 0, 0, 0};
    g_procs.push_back(proc);
    refresh_list();
    SetWindowTextA(hArr, "");
    SetWindowTextA(hBurst, "");
    SetFocus(hArr);
}

static void remove_selected() {
    int idx = (int)SendMessageA(hList, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    if (idx < 0 || idx >= (int)g_procs.size()) return;
    g_procs.erase(g_procs.begin() + idx);
    renumber();
    refresh_list();
}

static void clear_all() {
    g_procs.clear();
    refresh_list();
}

static void layout(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right, H = rc.bottom;
    int leftW = 290;
    int gantt_h = 130;
    int areaBottom = H - gantt_h - 20;
    int yb = areaBottom - 140;            // top of the bottom block (buttons, algorithm, quantum, run)
    int listTop = 90;
    int listH = yb - listTop - 8;
    if (listH < 60) listH = 60;

    MoveWindow(hLblTitle, 10, 10, leftW, 20, TRUE);
    MoveWindow(hLblArr, 10, 34, 65, 18, TRUE);
    MoveWindow(hLblBurst, 85, 34, 65, 18, TRUE);
    MoveWindow(hLblPrio, 160, 34, 65, 18, TRUE);
    MoveWindow(hArr, 10, 54, 65, 24, TRUE);
    MoveWindow(hBurst, 85, 54, 65, 24, TRUE);
    MoveWindow(hPrio, 160, 54, 65, 24, TRUE);
    MoveWindow(hAdd, 235, 54, 65, 24, TRUE);
    MoveWindow(hList, 10, listTop, leftW, listH, TRUE);

    MoveWindow(hRemove, 10, yb, 140, 26, TRUE);
    MoveWindow(hClear, 160, yb, 140, 26, TRUE);
    MoveWindow(hLblAlgo, 10, yb + 37, 80, 20, TRUE);
    MoveWindow(hAlgo, 95, yb + 34, 205, 200, TRUE);
    MoveWindow(hLblQ, 10, yb + 71, 80, 20, TRUE);
    MoveWindow(hQuantum, 95, yb + 68, 60, 24, TRUE);
    MoveWindow(hRun, 10, yb + 102, leftW, 32, TRUE);

    MoveWindow(hOutput, leftW + 25, 10, W - leftW - 35, H - gantt_h - 30, TRUE);

    g_gantt_rect.left = 10;
    g_gantt_rect.right = W - 10;
    g_gantt_rect.top = H - gantt_h;
    g_gantt_rect.bottom = H - 10;
}

static void run_selected(HWND hwnd) {
    if (g_procs.empty()) {
        warn(hwnd, "Add at least one process first");
        return;
    }

    int choice = (int)SendMessageA(hAlgo, CB_GETCURSEL, 0, 0);
    int quantum = atoi(get_text(hQuantum).c_str());
    if ((choice == 2 || choice == 5) && quantum <= 0) {
        warn(hwnd, "Quantum must be 1 or greater");
        return;
    }

    std::vector<Process> procs = g_procs;
    if (choice == 5) {                                   // compare all
        std::vector<ScheduleResult> all = {
            run_fcfs(procs), run_sjf(procs), run_round_robin(procs, quantum),
            run_priority(procs), run_priority_preemptive(procs)
        };
        SetWindowTextA(hOutput, format_comparison(all).c_str());
        g_has_gantt = false;
    } else {
        ScheduleResult r;
        if (choice == 0) r = run_fcfs(procs);
        else if (choice == 1) r = run_sjf(procs);
        else if (choice == 2) r = run_round_robin(procs, quantum);
        else if (choice == 3) r = run_priority(procs);
        else r = run_priority_preemptive(procs);
        SetWindowTextA(hOutput, format_result(r).c_str());
        g_gantt = r.gantt;
        g_has_gantt = true;
    }
    InvalidateRect(hwnd, NULL, TRUE);
}

static void draw_gantt(HDC hdc) {
    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, hFont);
    TextOutA(hdc, g_gantt_rect.left, g_gantt_rect.top, "Gantt Chart", 11);
    if (!g_has_gantt || g_gantt.empty()) return;

    static const COLORREF colors[] = {
        RGB(100, 160, 230), RGB(120, 200, 140), RGB(240, 180, 90), RGB(210, 120, 160),
        RGB(150, 130, 220), RGB(100, 200, 200), RGB(230, 140, 110), RGB(180, 200, 100)
    };

    int x0 = g_gantt_rect.left;
    int width = g_gantt_rect.right - g_gantt_rect.left;
    int top = g_gantt_rect.top + 26;
    int bottom = top + 50;
    int t0 = g_gantt.front().start;
    int total = g_gantt.back().end - t0;
    if (total <= 0 || width <= 0) return;

    for (const auto& g : g_gantt) {
        int xs = x0 + (int)((long long)(g.start - t0) * width / total);
        int xe = x0 + (int)((long long)(g.end - t0) * width / total);
        RECT box = {xs, top, xe, bottom};

        COLORREF col = (g.pid == 0) ? RGB(200, 200, 200) : colors[g.pid % 8];
        HBRUSH br = CreateSolidBrush(col);
        FillRect(hdc, &box, br);
        DeleteObject(br);
        FrameRect(hdc, &box, (HBRUSH)GetStockObject(BLACK_BRUSH));

        std::string label = (g.pid == 0) ? std::string("IDLE") : "P" + std::to_string(g.pid);
        DrawTextA(hdc, label.c_str(), -1, &box, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        std::string t = std::to_string(g.start);
        TextOutA(hdc, xs, bottom + 4, t.c_str(), (int)t.size());
    }
    std::string last = std::to_string(g_gantt.back().end);
    TextOutA(hdc, g_gantt_rect.right - 8 * (int)last.size(), bottom + 4, last.c_str(), (int)last.size());
}

static HWND make_label(HWND parent, const char* text) {
    return CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, parent, NULL, NULL, NULL);
}

static HWND make_number_edit(HWND parent, int id) {
    return CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                           WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL,
                           0, 0, 0, 0, parent, (HMENU)(INT_PTR)id, NULL, NULL);
}

static HWND make_button(HWND parent, const char* text, int id) {
    return CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                         0, 0, 0, 0, parent, (HMENU)(INT_PTR)id, NULL, NULL);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        hFont = CreateFontA(18, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                            CLEARTYPE_QUALITY, 0, "Segoe UI");
        hMono = CreateFontA(18, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                            CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");

        hLblTitle = make_label(hwnd, "Add a process:");
        hLblArr = make_label(hwnd, "Arrival");
        hLblBurst = make_label(hwnd, "Burst");
        hLblPrio = make_label(hwnd, "Priority");
        hArr = make_number_edit(hwnd, ID_ARRIVAL);
        hBurst = make_number_edit(hwnd, ID_BURST);
        hPrio = make_number_edit(hwnd, ID_PRIORITY);
        hAdd = make_button(hwnd, "Add", ID_ADD);

        // Process table (list view with columns)
        hList = CreateWindowExA(WS_EX_CLIENTEDGE, "SysListView32", "",
                                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)ID_LIST, NULL, NULL);
        SendMessageA(hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        const char* names[4] = {"PID", "Arrival", "Burst", "Priority"};
        for (int i = 0; i < 4; i++) {
            LVCOLUMNA col = {};
            col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
            col.fmt = LVCFMT_CENTER;
            col.cx = 62;
            col.pszText = const_cast<char*>(names[i]);
            SendMessageA(hList, LVM_INSERTCOLUMNA, i, (LPARAM)&col);
        }

        hRemove = make_button(hwnd, "Remove selected", ID_REMOVE);
        hClear = make_button(hwnd, "Clear all", ID_CLEAR);

        hLblAlgo = make_label(hwnd, "Algorithm:");
        hAlgo = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST,
                              0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)ID_ALGO, NULL, NULL);
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"FCFS");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"SJF");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Round Robin");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Priority");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Priority Preemptive");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Compare all");
        SendMessageA(hAlgo, CB_SETCURSEL, 0, 0);

        hLblQ = make_label(hwnd, "Quantum:");
        hQuantum = make_number_edit(hwnd, ID_QUANTUM);
        SetWindowTextA(hQuantum, "2");
        hRun = make_button(hwnd, "Run", ID_RUN);

        hOutput = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                  WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                  0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)ID_OUTPUT, NULL, NULL);

        HWND normal[] = {hLblTitle, hLblArr, hLblBurst, hLblPrio, hArr, hBurst, hPrio, hAdd, hList,
                         hRemove, hClear, hLblAlgo, hAlgo, hLblQ, hQuantum, hRun};
        for (HWND h : normal) SendMessageA(h, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageA(hOutput, WM_SETFONT, (WPARAM)hMono, TRUE);

        // Start with some sample data
        g_procs = {
            {1, 0, 5, 2, 0, 0, 0, 0},
            {2, 1, 3, 1, 0, 0, 0, 0},
            {3, 2, 8, 3, 0, 0, 0, 0},
            {4, 3, 2, 2, 0, 0, 0, 0}
        };
        refresh_list();
        return 0;
    }
    case WM_SIZE:
        layout(hwnd);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_ADD: add_process(hwnd); break;
        case ID_REMOVE: remove_selected(); break;
        case ID_CLEAR: clear_all(); break;
        case ID_RUN: run_selected(hwnd); break;
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        draw_gantt(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        DeleteObject(hFont);
        DeleteObject(hMono);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    InitCommonControls();   // needed for the list view

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "CpuSchedulerWindow";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("CpuSchedulerWindow", "CPU Scheduling Simulator",
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 640,
                              NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
