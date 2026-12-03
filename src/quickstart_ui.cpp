#include "quickstart_ui.h"

#include <windows.h>
#include <winhttp.h>

#include <algorithm>
#include <cctype>
#include <sstream>
#include <vector>

namespace flf {
namespace {

constexpr wchar_t kWindowClass[] = L"FLFQuickStartWindow";
constexpr COLORREF kBackground = RGB(24, 25, 28);
constexpr COLORREF kSurface = RGB(32, 34, 38);
constexpr COLORREF kText = RGB(236, 238, 242);
constexpr COLORREF kMuted = RGB(166, 170, 178);
constexpr COLORREF kAccent = RGB(60, 132, 255);

HBRUSH backgroundBrush() {
    static HBRUSH brush = CreateSolidBrush(kBackground);
    return brush;
}

HBRUSH surfaceBrush() {
    static HBRUSH brush = CreateSolidBrush(kSurface);
    return brush;
}

HFONT uiFont(int size, bool bold = false) {
    return CreateFontW(-size, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL,
                       FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
                       L"Segoe UI");
}

struct BoxState {
    int result = 0;
    HWND window = nullptr;
    std::vector<HWND> buttons;
};

BoxState* stateOf(HWND hwnd) {
    return reinterpret_cast<BoxState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

void layoutControls(HWND hwnd, BoxState* state) {
    RECT client{};
    GetClientRect(hwnd, &client);
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    const int buttonWidth = 150;
    const int buttonHeight = 36;
    const int gap = 10;
    int x = width - 24 - buttonWidth;
    const int y = height - 24 - buttonHeight;
    for (auto it = state->buttons.rbegin(); it != state->buttons.rend(); ++it) {
        MoveWindow(*it, x, y, buttonWidth, buttonHeight, TRUE);
        x -= buttonWidth + gap;
    }
    HWND edit = GetDlgItem(hwnd, 200);
    if (edit != nullptr) {
        MoveWindow(edit, 24, 86, width - 48, height - 86 - 24 - buttonHeight - 20, TRUE);
    }
}

LRESULT CALLBACK boxProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    BoxState* state = stateOf(hwnd);
    switch (msg) {
        case WM_CREATE: {
            auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            state = reinterpret_cast<BoxState*>(create->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
            state->window = hwnd;
            return 0;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT: {
            HDC dc = reinterpret_cast<HDC>(wParam);
            SetTextColor(dc, kText);
            SetBkColor(dc, kSurface);
            return reinterpret_cast<LRESULT>(surfaceBrush());
        }
        case WM_COMMAND: {
            if (state != nullptr && HIWORD(wParam) == BN_CLICKED) {
                state->result = LOWORD(wParam);
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            if (state != nullptr) state->result = 0;
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(state != nullptr ? state->result : 0);
            return 0;
        case WM_SIZE:
            if (state != nullptr) layoutControls(hwnd, state);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

std::wstring utf8ToWide(const std::string& value) {
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.c_str(),
                                         static_cast<int>(value.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), static_cast<int>(value.size()),
                        result.data(), size);
    return result;
}

} // namespace

QuickBoxResult showQuickBox(const std::wstring& title,
                            const std::wstring& heading,
                            const std::wstring& body,
                            const std::vector<QuickBoxButton>& buttons) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = boxProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
    wc.hbrBackground = backgroundBrush();
    wc.lpszClassName = kWindowClass;
    RegisterClassExW(&wc);

    BoxState state;
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, kWindowClass, title.c_str(),
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                                CW_USEDEFAULT, CW_USEDEFAULT, 760, 560,
                                nullptr, nullptr, wc.hInstance,
                                reinterpret_cast<LPVOID>(&state));
    if (hwnd == nullptr) {
        return QuickBoxResult::Cancel;
    }

    const HINSTANCE instance = wc.hInstance;
    HWND headingControl = CreateWindowExW(0, L"STATIC", heading.c_str(),
                                          WS_CHILD | WS_VISIBLE | SS_NOPREFIX,
                                          24, 22, 700, 42, hwnd, nullptr, instance, nullptr);
    SendMessageW(headingControl, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont(24, true)), TRUE);
    HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", body.c_str(),
                                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE
                                        | ES_READONLY | ES_AUTOVSCROLL,
                                24, 86, 700, 380, hwnd,
                                reinterpret_cast<HMENU>(200), instance, nullptr);
    SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont(16)), TRUE);
    state.buttons.clear();
    for (const auto& def : buttons) {
        HWND button = CreateWindowExW(0, L"BUTTON", def.text.c_str(),
                                      WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      0, 0, 150, 36, hwnd,
                                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(def.id)),
                                      instance, nullptr);
        SendMessageW(button, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont(15)), TRUE);
        state.buttons.push_back(button);
    }
    layoutControls(hwnd, &state);
    RECT screen{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &screen, 0);
    RECT rect{};
    GetWindowRect(hwnd, &rect);
    const int x = screen.left + ((screen.right - screen.left) - (rect.right - rect.left)) / 2;
    const int y = screen.top + ((screen.bottom - screen.top) - (rect.bottom - rect.top)) / 2;
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<QuickBoxResult>(state.result);
}

std::string httpGetText(const std::wstring& host, const std::wstring& path) {
    HINTERNET session = WinHttpOpen(L"FLFHMCL/0.3.12", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == nullptr) return {};
    HINTERNET connection = WinHttpConnect(session, host.c_str(),
                                           INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (connection == nullptr) {
        WinHttpCloseHandle(session);
        return {};
    }
    HINTERNET request = WinHttpOpenRequest(connection, L"GET", path.c_str(), nullptr,
                                           WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                           WINHTTP_FLAG_SECURE);
    if (request == nullptr) {
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return {};
    }
    std::string result;
    if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                           WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
            && WinHttpReceiveResponse(request, nullptr)) {
        DWORD available = 0;
        do {
            available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) break;
            if (available == 0) break;
            std::string chunk(available, '\0');
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read)) break;
            chunk.resize(read);
            result += chunk;
        } while (available > 0);
    }
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    return result;
}

bool extractJsonString(const std::string& json, const std::string& key,
                       std::string& value) {
    const std::string needle = "\"" + key + "\"";
    const auto keyPos = json.find(needle);
    if (keyPos == std::string::npos) return false;
    const auto colon = json.find(':', keyPos + needle.size());
    if (colon == std::string::npos) return false;
    const auto quote = json.find('"', colon + 1);
    if (quote == std::string::npos) return false;
    std::string out;
    for (std::size_t i = quote + 1; i < json.size(); ++i) {
        if (json[i] == '\\' && i + 1 < json.size()) {
            out.push_back(json[++i]);
            continue;
        }
        if (json[i] == '"') {
            value = out;
            return true;
        }
        out.push_back(json[i]);
    }
    return false;
}

int compareVersions(const std::string& left, const std::string& right) {
    auto parse = [](const std::string& text) {
        std::vector<int> parts;
        std::string current;
        for (char c : text) {
            if (std::isdigit(static_cast<unsigned char>(c))) {
                current.push_back(c);
            } else if (!current.empty()) {
                parts.push_back(std::stoi(current));
                current.clear();
            }
        }
        if (!current.empty()) parts.push_back(std::stoi(current));
        while (parts.size() < 4) parts.push_back(0);
        return parts;
    };
    const auto a = parse(left);
    const auto b = parse(right);
    for (std::size_t i = 0; i < (std::max)(a.size(), b.size()); ++i) {
        const int av = i < a.size() ? a[i] : 0;
        const int bv = i < b.size() ? b[i] : 0;
        if (av != bv) return av < bv ? -1 : 1;
    }
    return 0;
}

} // namespace flf
