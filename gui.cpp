// Simple Windows GUI (Win32). The algorithms come from scheduler.cpp; this file only contains the window.
#include <windows.h>
#include <string>
#include <vector>
#include "scheduler.hpp"
#include "ui_core.hpp"

enum { ID_INPUT = 101, ID_ALGO = 102, ID_QUANTUM = 103, ID_RUN = 104, ID_OUTPUT = 105 };

static HWND hInput, hAlgo, hQuantum, hRun, hOutput;
static HWND hLbl1, hLbl2, hLbl3;
static HFONT hFont, hMono;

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

static void layout(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right, H = rc.bottom;
    int leftW = 280;
    int gantt_h = 130;

    MoveWindow(hLbl1, 10, 10, leftW, 20, TRUE);
    MoveWindow(hInput, 10, 32, leftW, H - gantt_h - 180, TRUE);
    int y = 32 + (H - gantt_h - 180) + 12;
    MoveWindow(hLbl2, 10, y, 80, 20, TRUE);
    MoveWindow(hAlgo, 95, y - 3, leftW - 85, 200, TRUE);
    MoveWindow(hLbl3, 10, y + 34, 80, 20, TRUE);
    MoveWindow(hQuantum, 95, y + 31, 60, 24, TRUE);
    MoveWindow(hRun, 10, y + 66, leftW, 32, TRUE);

    MoveWindow(hOutput, leftW + 25, 10, W - leftW - 35, H - gantt_h - 30, TRUE);

    g_gantt_rect.left = 10;
    g_gantt_rect.right = W - 10;
    g_gantt_rect.top = H - gantt_h;
    g_gantt_rect.bottom = H - 10;
}

static void run_selected(HWND hwnd) {
    std::vector<Process> procs;
    std::string error;
    if (!parse_processes(get_text(hInput), procs, error)) {
        MessageBoxA(hwnd, error.c_str(), "Invalid input", MB_OK | MB_ICONWARNING);
        return;
    }

    int choice = (int)SendMessageA(hAlgo, CB_GETCURSEL, 0, 0);
    int quantum = atoi(get_text(hQuantum).c_str());
    if ((choice == 2 || choice == 5) && quantum <= 0) {
        MessageBoxA(hwnd, "Quantum must be 1 or greater", "Invalid input", MB_OK | MB_ICONWARNING);
        return;
    }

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

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        hFont = CreateFontA(18, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                            CLEARTYPE_QUALITY, 0, "Segoe UI");
        hMono = CreateFontA(18, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                            CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");

        hLbl1 = CreateWindowA("STATIC", "Processes (arrival burst priority):",
                              WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        // Start with some sample data
        hInput = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "0 5 2\r\n1 3 1\r\n2 8 3\r\n3 2 2",
                                 WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                 0, 0, 0, 0, hwnd, (HMENU)ID_INPUT, NULL, NULL);
        hLbl2 = CreateWindowA("STATIC", "Algorithm:", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        hAlgo = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST,
                              0, 0, 0, 0, hwnd, (HMENU)ID_ALGO, NULL, NULL);
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"FCFS");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"SJF");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Round Robin");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Priority");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Priority Preemptive");
        SendMessageA(hAlgo, CB_ADDSTRING, 0, (LPARAM)"Compare all");
        SendMessageA(hAlgo, CB_SETCURSEL, 0, 0);
        hLbl3 = CreateWindowA("STATIC", "Quantum:", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        hQuantum = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "2",
                                   WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL,
                                   0, 0, 0, 0, hwnd, (HMENU)ID_QUANTUM, NULL, NULL);
        hRun = CreateWindowA("BUTTON", "Run", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             0, 0, 0, 0, hwnd, (HMENU)ID_RUN, NULL, NULL);
        hOutput = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                  WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                  0, 0, 0, 0, hwnd, (HMENU)ID_OUTPUT, NULL, NULL);

        HWND normal[] = {hLbl1, hInput, hLbl2, hAlgo, hLbl3, hQuantum, hRun};
        for (HWND h : normal) SendMessageA(h, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendMessageA(hOutput, WM_SETFONT, (WPARAM)hMono, TRUE);
        SendMessageA(hInput, WM_SETFONT, (WPARAM)hMono, TRUE);
        return 0;
    }
    case WM_SIZE:
        layout(hwnd);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == ID_RUN) run_selected(hwnd);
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
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "CpuSchedulerWindow";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("CpuSchedulerWindow", "CPU Scheduling Simulator",
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 620,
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
