#define UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>  
#include <wininet.h>   
#include <combaseapi.h>
#include <string>
#include <fstream>

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "ole32.lib")


// ID-ki kontrolek — żeby w WndProc wiedzieć co kliknięto

#define ID_FIRSTNAME  101
#define ID_LASTNAME   102
#define ID_COUNTRY    103
#define ID_EMAIL      104
#define ID_LOGIN      105
#define ID_PASSWORD   106
#define ID_BTN_SAVE   201
#define ID_BTN_GEN    202
#define ID_STATUS     301


HWND hFields[6]; // kolejno: imię, nazwisko, kraj, email, login, hasło
HWND hStatus;


//Konwersja wstring <-> string (UTF-8)
//Potrzebne bo WinAPI używa wstring, a zapis do pliku i HTTP — string
std::string toStr(const std::wstring& ws) {
    if (ws.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &s[0], n, nullptr, nullptr);
    return s;
}

std::wstring toWstr(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring ws(n - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &ws[0], n);
    return ws;
}

std::wstring fieldText(int index) {
    wchar_t buf[512] = {};
    GetWindowTextW(hFields[index], buf, 512);
    return buf;
}

std::string guidFilename() {
    GUID g;
    CoCreateGuid(&g);
    char buf[64];
    sprintf_s(buf, "%08X%04X%04X%02X%02X%02X%02X%02X%02X%02X%02X.json", g.Data1, g.Data2, g.Data3, g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
    return buf;
}

//Zapis formularza do pliku JSON
void onSave() {
    for (int i = 0; i < 6; i++) {
        if (fieldText(i).empty()) {
            SetWindowTextW(hStatus, L"Wypełnij wszystkie pola.");
            return;
        }
    }
 
    std::string json =
        "{\n"
        "  \"firstname\": \"" + toStr(fieldText(0)) + "\",\n"
        "  \"lastname\": \""  + toStr(fieldText(1)) + "\",\n"
        "  \"country\": \""   + toStr(fieldText(2)) + "\",\n"
        "  \"email\": \""     + toStr(fieldText(3)) + "\",\n"
        "  \"username\": \""  + toStr(fieldText(4)) + "\",\n"
        "  \"password\": \""  + toStr(fieldText(5)) + "\"\n"
        "}\n";

    std::string filename = guidFilename();
    std::ofstream file(filename);
    if (!file) { SetWindowTextW(hStatus, L"Błąd zapisu pliku."); return; }
    file << json;

    SetWindowTextW(hStatus, toWstr("Zapisano: " + filename).c_str());
}

std::string jsonGet(const std::string& json, const std::string& key) {
    size_t p = json.find("\"" + key + "\""); if (p == std::string::npos) return "";
    p = json.find('"', json.find(':', p));   if (p == std::string::npos) return "";
    size_t e = json.find('"', ++p);          if (e == std::string::npos) return "";
    return json.substr(p, e - p);
}

void onGenerate(HWND hwnd) {
    SetWindowTextW(hStatus, L"Pobieranie danych...");
    UpdateWindow(hwnd); 

    HINTERNET hi   = InternetOpenW(L"App", INTERNET_OPEN_TYPE_PRECONFIG, 0, 0, 0);
    HINTERNET hurl = InternetOpenUrlW(hi, L"https://randomuser.me/api/", 0, 0,
                                      INTERNET_FLAG_RELOAD | INTERNET_FLAG_SECURE, 0);
    if (!hurl) {
        SetWindowTextW(hStatus, L"Błąd: brak połączenia z internetem.");
        InternetCloseHandle(hi);
        return;
    }

    std::string response;
    char buf[4096]; DWORD read;
    while (InternetReadFile(hurl, buf, sizeof(buf)-1, &read) && read)
        response.append(buf, read);

    InternetCloseHandle(hurl);
    InternetCloseHandle(hi);

    SetWindowTextW(hFields[0], toWstr(jsonGet(response, "first")).c_str());
    SetWindowTextW(hFields[1], toWstr(jsonGet(response, "last")).c_str());
    SetWindowTextW(hFields[2], toWstr(jsonGet(response, "country")).c_str());
    SetWindowTextW(hFields[3], toWstr(jsonGet(response, "email")).c_str());
    SetWindowTextW(hFields[4], toWstr(jsonGet(response, "username")).c_str());
    SetWindowTextW(hFields[5], toWstr(jsonGet(response, "password")).c_str());

    SetWindowTextW(hStatus, L"Dane wygenerowane.");
}


//Tworzenie okna
void onCreate(HWND hwnd) {
    HFONT font = CreateFontW(16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    const wchar_t* labels[] = { L"Imię:", L"Nazwisko:", L"Kraj:", L"Email:", L"Login:", L"Hasło:" };
    int ids[] = { ID_FIRSTNAME, ID_LASTNAME, ID_COUNTRY, ID_EMAIL, ID_LOGIN, ID_PASSWORD };

    for (int i = 0; i < 6; i++) {
        int y = 20 + i * 44;
        
        HWND lbl = CreateWindowW(L"STATIC", labels[i], WS_CHILD|WS_VISIBLE, 20, y+4, 100, 20, hwnd, nullptr, nullptr, nullptr);
        SendMessageW(lbl, WM_SETFONT, (WPARAM)font, TRUE);

        DWORD style = WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL;
        if (i == 5) style |= ES_PASSWORD; 
        hFields[i] = CreateWindowW(L"EDIT", L"", style, 130, y, 300, 26, hwnd, (HMENU)(INT_PTR)ids[i], nullptr, nullptr);
        SendMessageW(hFields[i], WM_SETFONT, (WPARAM)font, TRUE);
    }

    //Przyciski
    int btnY = 20 + 6 * 44 + 10;
    HWND bSave = CreateWindowW(L"BUTTON", L"Zapisz", WS_CHILD|WS_VISIBLE, 130, btnY, 140, 32, hwnd, (HMENU)ID_BTN_SAVE, nullptr, nullptr);
    HWND bGen  = CreateWindowW(L"BUTTON", L"Generuj", WS_CHILD|WS_VISIBLE, 285, btnY, 140, 32, hwnd, (HMENU)ID_BTN_GEN,  nullptr, nullptr);
    SendMessageW(bSave, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageW(bGen,  WM_SETFONT, (WPARAM)font, TRUE);

    //Status
    hStatus = CreateWindowW(L"STATIC", L"", WS_CHILD|WS_VISIBLE, 20, btnY + 44, 420, 20, hwnd, (HMENU)ID_STATUS, nullptr, nullptr);
    SendMessageW(hStatus, WM_SETFONT, (WPARAM)font, TRUE);
}

//WndProc — serce aplikacji WinAPI
//Tutaj trafiają wszystkie zdarzenia
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        onCreate(hwnd);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wp) == ID_BTN_SAVE) onSave();
        if (LOWORD(wp) == ID_BTN_GEN)  onGenerate(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}


//WinMain — odpowiednik main() dla aplikacji okienkowych
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    CoInitialize(nullptr);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName= L"RegForm";
    wc.hbrBackground= (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(L"RegForm", L"Rejestracja użytkownika", WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, 480, 390, nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);
    
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CoUninitialize();
    return (int)msg.wParam;
}