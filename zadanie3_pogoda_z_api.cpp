#define UNICODE   //pl signs
#define WIN32_LEAN_AND_MEAN  //wyciecie zbędnych fragmentow w celu przyspieszenia kompilacji

#include <windows.h>  //okna, przyciski, zdarzenia
#include <wininet.h>  //HTTP - pobieranie danych z internetu
#include <string>

#pragma comment(lib, "wininet.lib") //dolacz biblioteke automatycznie 

//w celu rozroznienia akcji uzytkownika przypisujemy kontrolki
#define ID_INPUT 101
#define ID_BUTTON 102
#define ID_RESULT 103

//globalne uchwyty - "zmienna ktora przechowywuje adres kontrolki w pamieci"
HWND hInput, hResult;

//konwersja string <-> wstring | WinAPI = wstring / HTTP = string
std::string toStr(const std::wstring& ws) {
    if (ws.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n -1, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &s[0], n, nullptr, nullptr);
    return s;
}

std::wstring toWstr(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring ws (n - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &ws[0], n);
    return ws;
}

//HTTP GET / odpowiedz jako string 

std::string httpGet(const std::wstring& url) {

    HINTERNET hi = InternetOpenW(L"WeatherApp", INTERNET_OPEN_TYPE_PRECONFIG, 0, 0, 0);
    if (!hi) return "";

    HINTERNET hurl = InternetOpenUrlW(hi, url.c_str(), 0, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_SECURE, 0);
    if (!hurl) {
        InternetCloseHandle(hi);
        return "";
    }

    std::string response;
    char buf[2048];
    DWORD read;
    while (InternetReadFile(hurl, buf, sizeof(buf) - 1, &read) && read) response.append(buf, read);

    InternetCloseHandle(hurl);
    InternetCloseHandle(hi);
    return response;
}



