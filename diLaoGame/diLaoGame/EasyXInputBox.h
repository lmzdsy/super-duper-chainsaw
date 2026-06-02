#pragma once
#include <graphics.h>
#include <string>
#include <vector>  // 必须加！
using namespace std;

// -------------------------
// 字符串转换（安全版，无警告）
// -------------------------
string WStrToStr(const wstring& wstr) {
    if (wstr.empty()) return "";
    int len = WideCharToMultiByte(CP_ACP, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    string res(len, 0);
    WideCharToMultiByte(CP_ACP, 0, wstr.c_str(), -1, &res[0], len, NULL, NULL);
    if (!res.empty()) res.pop_back();
    return res;
}

wstring StrToWStr(const string& str) {
    if (str.empty()) return L"";
    int len = MultiByteToWideChar(CP_ACP, 0, str.c_str(), -1, NULL, 0);
    wstring res(len, 0);
    MultiByteToWideChar(CP_ACP, 0, str.c_str(), -1, &res[0], len);
    if (!res.empty()) res.pop_back(); // 去掉末尾的'\0'
    return res;
}

class InputBox {
private:
    int x, y, w, h;
    string text;
    string hint;
    bool focused = false;
    bool isPassword = false;

public:
    InputBox(int x_, int y_, int w_, int h_, string hint_, bool isPwd = false)
        : x(x_), y(y_), w(w_), h(h_), hint(hint_), isPassword(isPwd) {
    }

    void draw() {
        setfillcolor(WHITE);
        solidrectangle(x, y, x + w, y + h);
        rectangle(x, y, x + w, y + h);

        if (text.empty() && !focused) {
            settextcolor(LIGHTGRAY);
            settextstyle(18, 0, _T("微软雅黑"));
            wstring whint = StrToWStr(hint);
            outtextxy(x + 10, y + 10, whint.c_str());
        }
        else {
            settextcolor(BLACK);
            settextstyle(18, 0, _T("微软雅黑"));
            string showText = isPassword ? string(text.size(), '*') : text;
            wstring wshow = StrToWStr(showText);
            outtextxy(x + 10, y + 10, wshow.c_str());
        }

        if (focused) {
            line(x + 10 + text.size() * 10, y + 5, x + 10 + text.size() * 10, y + h - 5);
        }
    }

    void handleKey(char c) {
        if (!focused) return;
        if (c == '\b') {
            if (!text.empty()) text.pop_back();
        }
        else if (c >= 32 && c <= 126) {
            text += c;
        }
    }

    bool isClicked(const MOUSEMSG& m) {
        return m.x >= x && m.x <= x + w && m.y >= y && y + h;
    }

    void setFocus(bool f) { focused = f; }
    string getText() { return text; }
};