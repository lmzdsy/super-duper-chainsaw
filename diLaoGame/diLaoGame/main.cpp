#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <conio.h>
#include <vector>
#include <Windows.h>  
#include "EasyXInputBox.h"
using namespace std;

#define _CRT_SECURE_NO_WARNINGS

// ==============================
// 隐藏/显示控制台窗口
// ==============================
void HideConsole() { ShowWindow(GetConsoleWindow(), SW_HIDE); }
void ShowConsole() { ShowWindow(GetConsoleWindow(), SW_SHOW); }

// ==============================
// 用户数据
// ==============================
struct UserData {
    string username; string password; int coin = 0;
    bool level[3][3] = { false }; bool skinOwned[6] = { true }; int backpack[100] = { 0 };
};
vector<UserData> userList; string currentUser;

bool userExists(const string& name) { for (auto& u : userList) if (u.username == name) return true; return false; }
void loadAllUsers() {
    userList.clear(); ifstream f("users.txt"); if (!f) return;
    while (true) {
        UserData d; f >> d.username; if (d.username.empty()) break;
        f >> d.password >> d.coin;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) f >> d.level[i][j];
        for (int i = 0; i < 6; i++) f >> d.skinOwned[i];
        for (int i = 0; i < 100; i++) f >> d.backpack[i]; userList.push_back(d);
    } f.close();
}
void saveAllUsers() {
    ofstream f("users.txt"); for (auto& u : userList) {
        f << u.username << " " << u.password << " " << u.coin << endl;
        for (int i = 0; i < 3; i++) { for (int j = 0; j < 3; j++) f << u.level[i][j] << " "; f << endl; }
        for (int i = 0; i < 6; i++) f << u.skinOwned[i] << " "; f << endl;
        for (int i = 0; i < 100; i++) f << u.backpack[i] << " "; f << endl;
    } f.close();
}
UserData* getCurrentUser() { for (auto& u : userList) { if (u.username == currentUser) return &u; } return nullptr; }

// ==============================
// 勇者类
// ==============================
class Hero;

// ==============================
// 存档系统类（适配你的 UserData）
// ==============================
class SaveSystem {
private:
    const string lastSaveFile = "last_save.txt";

public:
    // 保存当前用户为“上次存档”
    void saveLastUser() {
        ofstream f(lastSaveFile);
        if (f) f << currentUser;
        f.close();
        saveAllUsers();
    }

    // 读取上次存档的用户
    bool loadLastUser() {
        ifstream f(lastSaveFile);
        if (!f) return false;
        string user;
        f >> user;
        f.close();
        if (user.empty() || !userExists(user)) return false;
        currentUser = user;
        return true;
    }

    // 是否有存档
    bool hasSave() {
        ifstream f(lastSaveFile);
        string user;
        f >> user;
        return !user.empty() && userExists(user);
    }
};

// ==============================
// 抽象界面基类
// ==============================
class BaseUI {
public:
    virtual ~BaseUI() = default;
    virtual void showMenu(const string& title) = 0;
    virtual void showMessage(const string& msg) = 0;
    virtual int getChoice(const string& prompt, int min, int max) = 0;
    virtual void clear() = 0;
    virtual void drawMap(int mapData[20][20], int w, int h) = 0;
    virtual void drawPlayer(int x, int y) = 0;
    virtual char getMoveKey() = 0;
    virtual void showSkin(const string& name, int price, bool owned) = 0;
    virtual void showItem(int id, int count) = 0;
};

// ==============================
// 控制台界面子类
// ==============================
class ConsoleUI : public BaseUI {
public:
    ConsoleUI() { ShowConsole(); }  // 自动显示控制台

    void clear() override { system("cls"); }

    void showMenu(const string& title) override {
        clear();
        cout << "======================" << endl;
        cout << "  " << title << endl;
        cout << "======================" << endl;
    }

    void showMessage(const string& msg) override { cout << msg << endl; }

    int getChoice(const string& prompt, int min, int max) override {
        int c;
        while (true) {
            cout << prompt;
            cin >> c;
            if (c >= min && c <= max) return c;
            showMessage("输入无效！");
        }
    }

    void drawPlayer(int x, int y) override {
        cout << "勇者位置：(" << x << "," << y << ")" << endl;
    }

    void drawMap(int mapData[20][20], int w, int h) override {
        for (int i = 0; i < h; i++) {
            for (int j = 0; j < w; j++) {
                int g = mapData[i][j]; string s;

                if (g == 0) s = "入";
                else if (g == 1) s = "出";
                else if (g == 2) s = "草";
                else if (g == 3) s = "花";
                else if (g == 4) s = "丛";
                else if (g == -1 || g == 5) s = "　";
                else if (g == 6) s = "墙";
                else if (g >= 7 && g <= 10) s = "害";
                else if (g >= 11 && g <= 30) s = "怪";
                else if (g >= 31 && g <= 50) s = "人";
                else if (g >= 51 && g <= 59) s = "密";
                else if (g >= 61 && g <= 69) s = "钥";
                else if (g >= 71 && g <= 90) s = "药";
                else if (g == 100) s = "币";
                else s = "　";
                cout << s << "\t";
            }
            cout << endl;
        }
    }

    char getMoveKey() override {
        while (true) {
            char c = _getch();
            if (c == 0 || c == -32) continue;
            c = tolower(c);
            if (c == 'w' || c == 's' || c == 'a' || c == 'd' || c == 'q' || c == 'b')
                return c;
        }
    }

    void showSkin(const string& name, int price, bool owned) override {
        if (owned) cout << "√ " << name << "  已拥有" << endl;
        else cout << "□ " << name << "  价格：" << price << "金币" << endl;
    }

    void showItem(int id, int count) override {
        string name;
        if (id == 1000) name = "金币";
        else if (id == 91) name = "铁剑(攻击+2)";
        else if (id == 92) name = "钢剑(攻击+4)";
        else if (id == 93) name = "金剑(攻击+6)";
        else if (id >= 71 && id <= 75) name = "小型回血药";
        else if (id >= 76 && id <= 80) name = "中型回血药";
        else if (id >= 81 && id <= 83) name = "攻击强化药";
        else if (id >= 84 && id <= 86) name = "防御强化药";
        else if (id >= 87 && id <= 90) name = "生命上限药";
        else if (id >= 61 && id <= 69) name = "钥匙";
        else name = "道具";
        cout << "· " << name << " x" << count << endl;
    }
};

// ==============================
// 图形界面子类 (带登录/注册 输入框+按钮)
// ==============================
// -------------------------
// 基础控件
// -------------------------
class BasicWidget
{
protected:
    int m_x, m_y;
    int m_w, m_h;
public:
    BasicWidget(int x = 0, int y = 0, int w = 100, int h = 30)
        : m_x(x), m_y(y), m_w(w), m_h(h) {
    }

    bool isPointIn(int x, int y)
    {
        return x >= m_x && x <= m_x + m_w &&
            y >= m_y && y <= m_y + m_h;
    }
};

class LineEdit : public BasicWidget
{
private:
    wstring m_text;
    wstring m_hint;

public:
    LineEdit(int x, int y, int w, int h) : BasicWidget(x, y, w, h) {}

    void setHint(const wchar_t* str) { m_hint = str; }
    wstring getText() { return m_text; }
    void setText(wstring t) { m_text = t; }

    void draw()
    {
        setfillcolor(WHITE);
        fillrectangle(m_x, m_y, m_x + m_w, m_y + m_h);
        setlinecolor(LIGHTGRAY);
        rectangle(m_x, m_y, m_x + m_w, m_y + m_h);

        setbkmode(TRANSPARENT);
        if (m_text.empty()) {
            settextcolor(LIGHTGRAY);
            outtextxy(m_x + 6, m_y + 6, m_hint.c_str());
        }
        else {
            settextcolor(BLACK);
            outtextxy(m_x + 6, m_y + 6, m_text.c_str());
        }
    }

    void dealMouse(MOUSEMSG& m)
    {
        if (m.uMsg == WM_LBUTTONDOWN && isPointIn(m.x, m.y)) {
            wchar_t buf[256] = { 0 };
            if (InputBox(buf, 256, L"请输入内容")) {
                m_text = buf;
            }
        }
    }
};

class Button : public BasicWidget
{
private:
    wstring m_text;
public:
    Button(int x, int y, int w, int h, const wchar_t* text)
        : BasicWidget(x, y, w, h), m_text(text) {
    }

    bool onClick(MOUSEMSG& m) {
        return m.uMsg == WM_LBUTTONDOWN && isPointIn(m.x, m.y);
    }

    void draw() {
        setfillcolor(RGB(220, 220, 220));
        fillrectangle(m_x, m_y, m_x + m_w, m_y + m_h);
        setlinecolor(BLACK);
        rectangle(m_x, m_y, m_x + m_w, m_y + m_h);
        setfont(28, 0, L"黑体");

        setbkmode(TRANSPARENT);
        settextcolor(BLACK);
        outtextxy(m_x + 10, m_y + 5, m_text.c_str());
    }
};
// -------------------------
// 图形界面主类
// -------------------------
int oriW, oriH; // 记录原本窗口大小

class GraphicUI : public BaseUI {
public:
    wstring logMsg = L"正在探索关卡..."; // 【新增】初始化默认日志内容

    bool graphInited = false;
    IMAGE bgMain;
    IMAGE btnImage;
    int mouseX, mouseY;
    wstring tipText;

    int mapWindowW = 0;
    int mapWindowH = 0;
    int gridSize = 40;

    IMAGE mapBg;
    Hero* hero = nullptr;

    void initGraph() {
        if (graphInited) return;
        initgraph(1200, 750);
        oriW = getwidth();
        oriH = getheight();
        loadimage(&bgMain, _T("D:\\1-2C++\\diLaoGame\\主页背景图.png"), 1200, 750);
        loadimage(&btnImage, _T("按钮.jpg"), 120, 40);
        HideConsole();
        graphInited = true;
    }

    void drawBackground() {
        int w = getwidth();
        int h = getheight();
        setfillcolor(RGB(30, 60, 120));
        solidrectangle(0, 0, w, h); // 底色铺满当前窗口
        // 【修改点2】拉伸背景图以铺满放大的窗口，解决黑边问题
        putimage(0, 0, w, h, &bgMain, 0, 0);
    }

    void drawButton(int x, int y, const char* text) {
        int w = 120, h = 40;
        setfillcolor(DARKGRAY);
        solidrectangle(x - w / 2, y - h / 2, x + w / 2, y + h / 2);
        putimage(x - w / 2, y - h / 2, &btnImage);

        settextcolor(WHITE);
        setbkmode(TRANSPARENT);
        setfont(22, 0, _T("黑体"));

        wstring wt = StrToWStr(text);
        if (wt.empty()) return;

        int tx = x - textwidth(wt.c_str()) / 2;
        int ty = y - 11;
        outtextxy(tx, ty, wt.c_str());
    }

    bool isClick(int cx, int cy, int w = 120, int h = 40) {
        return mouseX >= cx - w / 2 && mouseX <= cx + w / 2 &&
            mouseY >= cy - h / 2 && mouseY <= cy + h / 2;
    }

public:
    GraphicUI() {
        initGraph();
        tipText = L"";
    }

    void clear() override {
        cleardevice();
        drawBackground(); // 调用拉伸后的背景
    }

    void showMenu(const string& title) override {
        clear();
        settextcolor(WHITE);
        setbkmode(TRANSPARENT);
        setfont(28, 0, _T("黑体"));
        wstring wt = StrToWStr(title);
        outtextxy(400 - textwidth(wt.c_str()) / 2, 80, wt.c_str());
    }

    void showMessage(const string& msg) override {
        settextcolor(YELLOW);
        setbkmode(TRANSPARENT);
        setfont(22, 0, _T("黑体"));
        wstring wt = StrToWStr(msg);
        tipText = StrToWStr(msg); // 屏幕下方的黄色大字
        logMsg = tipText;         // 同时更新右侧日志区
        outtextxy(getwidth() / 2 - textwidth(wt.c_str()) / 2, getheight() - 80, wt.c_str());
    }

    int getChoice(const string& prompt, int min, int max) override {
        while (true) {
            BeginBatchDraw();
            cleardevice();
            drawBackground();
            drawButton(600, 220, "登录");
            drawButton(600, 320, "注册");
            drawButton(600, 420, "退出");
            EndBatchDraw();

            if (MouseHit()) {
                MOUSEMSG m = GetMouseMsg();
                mouseX = m.x; mouseY = m.y;
                if (m.uMsg == WM_LBUTTONDOWN) {
                    if (isClick(600, 220)) return 1;
                    if (isClick(600, 320)) return 2;
                    if (isClick(600, 420)) return 0;
                }
            }
            Sleep(10);
        }
    }

    bool loginUI();
    bool registerUI();

    void drawMap(int mapData[20][20], int w, int h) override {
        // 1. 动态计算格子大小
        if (w >= 20) gridSize = 30; // 困难模式
        else gridSize = 40;         // 简单/普通/密室

        mapWindowW = w * gridSize;
        mapWindowH = h * gridSize;

        if (mapWindowW == 0 || mapWindowH == 0) return;

        // 2. 计算居中坐标
        int mapX = 150 + (800 - mapWindowW) / 2;
        int mapY = (750 - mapWindowH) / 2;

        // ---------------------------------------------------------
        // 【关键修复 1】：全屏重绘背景，彻底擦除上一局的残留
        // ---------------------------------------------------------
        // 不管地图多大，先用主背景把整个窗口刷一遍
        putimage(0, 0, 1200, 750, &bgMain, 0, 0);

        // ---------------------------------------------------------
        // 【关键修复 2】：绘制一层干净的底色（地牢地砖感）
        // ---------------------------------------------------------
        setfillcolor(RGB(45, 45, 45));
        solidrectangle(mapX, mapY, mapX + mapWindowW, mapY + mapWindowH);

        // 3. 遍历绘制每个格子
        for (int i = 0; i < h; i++) {
            for (int j = 0; j < w; j++) {
                int t = mapData[i][j];
                int x = mapX + j * gridSize;
                int y = mapY + i * gridSize;

                // 绘制网格线，增加层次感
                setlinecolor(RGB(60, 60, 60));
                rectangle(x, y, x + gridSize, y + gridSize);

                if (t == 6) { // 墙壁
                    setfillcolor(RGB(80, 60, 40));
                    solidrectangle(x + 1, y + 1, x + gridSize - 1, y + gridSize - 1);
                    continue;
                }

                // 获取图片路径
                wstring path = getTileImagePath(t);
                if (!path.empty()) {
                    IMAGE img;
                    loadimage(&img, path.c_str(), gridSize, gridSize);

                    // 【关键修复 3】：解决 PNG 透明部分变黑的问题
                    // 使用 SRCPAINT 模式或其他技巧可以缓解，但最稳妥的是在 drawImage 之前
                    // 确保该格子已经铺了底色（上面第2步已做），这里直接 putimage 即可
                    putimage(x, y, &img);
                }
            }
        }
    }

    wstring getTileImagePath(int type) {
        if (type == 6 || type == 0) return L"";
        if (type == 2) return L"D:\\1-2C++\\diLaoGame\\草.png";
        if (type == 3) return L"D:\\1-2C++\\diLaoGame\\花.png";
        if (type == 4) return L"D:\\1-2C++\\diLaoGame\\丛.png";
        if (type >= 7 && type <= 10) return L"D:\\1-2C++\\diLaoGame\\害.png";
        if (type == 1) return L"D:\\1-2C++\\diLaoGame\\出.png";

        // 怪物
        if (type >= 11 && type <= 30) {
            if (type == 14) return L"D:\\1-2C++\\diLaoGame\\精英怪.png";
            return L"D:\\1-2C++\\diLaoGame\\小怪兽.png";
        }

        // NPC
        if (type >= 31 && type <= 37) {
            switch (type) {
            case 31: return L"D:\\1-2C++\\diLaoGame\\老者.png";
            case 32: return L"D:\\1-2C++\\diLaoGame\\负伤勇者.png";
            case 33: return L"D:\\1-2C++\\diLaoGame\\路人.png";
            case 34: return L"D:\\1-2C++\\diLaoGame\\铸器匠人.png";
            case 35: return L"D:\\1-2C++\\diLaoGame\\隐世医者.png";
            case 36: return L"D:\\1-2C++\\diLaoGame\\秘境守将.png";
            case 37: return L"D:\\1-2C++\\diLaoGame\\山野贤者.png";
            }
        }

        // 密室门
        if (type >= 51 && type <= 59) return L"D:\\1-2C++\\diLaoGame\\密.png";

        // 【核心修改】：钥匙 61-69 对应 钥匙1.png - 钥匙9.png
        if (type >= 61 && type <= 69) {
            return L"D:\\1-2C++\\diLaoGame\\钥匙" + to_wstring(type - 60) + L".png";
        }

        // 【核心修改】：药水 71-90 对应 名称.png
        if (type >= 71 && type <= 75) return L"D:\\1-2C++\\diLaoGame\\小型回血药.png";
        if (type >= 76 && type <= 80) return L"D:\\1-2C++\\diLaoGame\\中型回血药.png";
        if (type >= 81 && type <= 83) return L"D:\\1-2C++\\diLaoGame\\攻击强化药.png";
        if (type >= 84 && type <= 86) return L"D:\\1-2C++\\diLaoGame\\防御强化药.png";
        if (type >= 87 && type <= 90) return L"D:\\1-2C++\\diLaoGame\\生命上限药.png";

        if (type == 100) return L"D:\\1-2C++\\diLaoGame\\金币.png";

        return L"";
    }

    void drawPlayer(int x, int y) override; // 在下面实现

    char getMoveKey() override {
        if (_kbhit()) {
            return tolower(_getch());
        }
        return 0;
    }

    void showSkin(const string& name, int price, bool owned) override {}
    void showItem(int id, int count) override {}
};

// -------------------------
// 登录界面（放在类外，避免变量找不到）
// -------------------------
bool GraphicUI::loginUI() {
    int centerX = 600;

    LineEdit editAcc(centerX - 200, 250, 400, 50);
    LineEdit editPwd(centerX - 200, 320, 400, 50);

    Button btn(centerX - 90, 400, 135, 60, L"确认登录");
    Button btnBack(centerX - 90, 480, 135, 60, L"返    回");

    editAcc.setHint(L"请输入账号");
    editPwd.setHint(L"请输入密码");
    tipText = L"";

    while (true) {
        BeginBatchDraw();
        cleardevice();
        drawBackground();

        settextcolor(WHITE);
        setfont(45, 0, _T("黑体"));
        outtextxy(centerX - textwidth(L"账号登录") / 2, 120, L"账号登录");

        setfont(26, 0, _T("黑体"));
        outtextxy(centerX - 270, 260, L"账号：");
        outtextxy(centerX - 270, 330, L"密码：");

        if (MouseHit()) {
            MOUSEMSG m = GetMouseMsg();
            editAcc.dealMouse(m);
            editPwd.dealMouse(m);

            if (btn.onClick(m)) {
                string acc = WStrToStr(editAcc.getText());
                string pwd = WStrToStr(editPwd.getText());

                for (int i = 0; i < userList.size(); i++) {
                    UserData& u = userList[i];
                    if (u.username == acc && u.password == pwd) {
                        currentUser = acc;
                        tipText = L"登录成功！";
                        EndBatchDraw();
                        Sleep(500);
                        return true;
                    }
                }
                tipText = L"账号或密码错误！";
            }

            // 返回按钮逻辑
            if (btnBack.onClick(m)) {
                tipText = L"已返回主菜单";
                EndBatchDraw();
                Sleep(500);
                return false;
            }
        }

        editAcc.draw();
        editPwd.draw();
        btn.draw();
        btnBack.draw(); // 绘制返回

        settextcolor(YELLOW);
        setfont(24, 0, _T("黑体"));
        int tipX = centerX - textwidth(tipText.c_str()) / 2;
        outtextxy(tipX, 560, tipText.c_str());
        EndBatchDraw();
        Sleep(10);
    }
}

// -------------------------
// 注册界面（放在类外）
// -------------------------
bool GraphicUI::registerUI() {
    // ======================
    // 全部居中适配 1200×750
    // ======================
    int cx = 600;  // 新中心点
    LineEdit editAcc(450, 220, 300, 40);   // 账号输入框
    LineEdit editPwd(450, 290, 300, 40);   // 密码输入框
    Button btn(cx - 70, 370, 140, 50, L"确认注册");      // 确认按钮
    Button btnBack(cx - 70, 440, 140, 50, L"返    回");   // 返回按钮

    editAcc.setHint(L"请输入账号");
    editPwd.setHint(L"请输入密码");
    tipText = L"";

    while (true) {
        BeginBatchDraw();
        cleardevice();
        drawBackground();

        // 标题居中
        settextcolor(WHITE);
        setfont(32, 0, _T("黑体"));
        int titleW = textwidth(L"用户注册");
        outtextxy(cx - titleW / 2, 120, L"用户注册");

        // 文字标签居中
        setfont(24, 0, _T("黑体"));
        outtextxy(380, 225, L"账号：");
        outtextxy(380, 295, L"密码：");

        if (MouseHit()) {
            MOUSEMSG m = GetMouseMsg();
            editAcc.dealMouse(m);
            editPwd.dealMouse(m);

            if (btn.onClick(m)) {
                string acc = WStrToStr(editAcc.getText());
                string pwd = WStrToStr(editPwd.getText());

                if (acc.empty() || pwd.empty()) {
                    tipText = L"账号密码不能为空！";
                    continue;
                }
                if (userExists(acc)) {
                    tipText = L"账号已存在！";
                    continue;
                }

                UserData d;
                d.username = acc;
                d.password = pwd;
                d.coin = 50;
                userList.push_back(d);
                saveAllUsers();

                tipText = L"注册成功！赠送50金币！";
                currentUser = acc;
                EndBatchDraw();
                Sleep(800);
                return true;
            }

            if (btnBack.onClick(m)) {
                tipText = L"已返回主菜单";
                EndBatchDraw();
                Sleep(500);
                return false;
            }
        }

        editAcc.draw();
        editPwd.draw();
        btn.draw();
        btnBack.draw();

        // 提示文字居中
        settextcolor(YELLOW);
        setfont(24, 0, _T("黑体"));
        int tipW = textwidth(tipText.c_str());
        outtextxy(cx - tipW / 2, 510, tipText.c_str());

        EndBatchDraw();
        Sleep(10);
    }
}
// ==============================
// 背包系统
// ==============================
class Backpack {
public:
    int items[100] = { 0 };

    void add(int id) {
        items[id]++;
    }

    bool hasItem(int id) {
        return items[id] > 0;
    }

    bool useItemById(int id, Hero* hero);

    void resetTemp() {
        for (int i = 60; i <= 70; i++)
            items[i] = 0;
    }
};

// ==============================
// 勇者类
// ==============================
class Hero {
public:
    int x = 1, y = 1;
    int hp = 50;
    int atk = 3;
    int coin = 0;
    int skinId = 0;

    int maxHp = 50;
    int energy = 0;
    int maxEnergy = 5;
    int tempAtk = 0;
    int tempDef = 0;

    Backpack bag;

    Hero() {}

    void load(int c) { coin = c; }
    string getSkinChar() const {
        switch (skinId) {
        case 0: return "人";
        case 1: return "猪";
        case 2: return "鬼";
        case 3: return "仙";
        case 4: return "神";
        case 5: return "佛";
        default: return "人";
        }
    }
    void showStatus(BaseUI* ui) {
        ui->showMessage("生命：" + to_string(hp));
        ui->showMessage("攻击：" + to_string(atk));
        ui->showMessage("金币：" + to_string(coin));
    }
    void hurt(int d) { hp -= d; if (hp < 0) hp = 0; }
    void resetPos(int sx, int sy) { x = sx; y = sy; }

    bool useSmallPotion() {
        for (int i = 71; i <= 75; i++) {
            if (bag.items[i] > 0) {
                bag.items[i]--;
                hp += 3;
                if (hp > maxHp) hp = maxHp;
                return true;
            }
        }
        return false;
    }

    bool useMidPotion() {
        for (int i = 76; i <= 80; i++) {
            if (bag.items[i] > 0) {
                bag.items[i]--;
                hp += maxHp / 2;
                if (hp > maxHp) hp = maxHp;
                return true;
            }
        }
        return false;
    }

    bool useAtkPotion() {
        for (int i = 81; i <= 83; i++) {
            if (bag.items[i] > 0) {
                bag.items[i]--;
                atk += 2;
                return true;
            }
        }
        return false;
    }

    bool useDefPotion() {
        for (int i = 84; i <= 86; i++) {
            if (bag.items[i] > 0) {
                bag.items[i]--;
                tempDef += 2;
                return true;
            }
        }
        return false;
    }

    bool useMaxHpPotion() {
        for (int i = 87; i <= 90; i++) {
            if (bag.items[i] > 0) {
                bag.items[i]--;
                maxHp += 5;
                hp += 5;
                return true;
            }
        }
        return false;
    }

    bool useWeapon(int id) {
        if (bag.items[id] <= 0) return false;
        bag.items[id]--;
        if (id == 91) atk += 2;
        if (id == 92) atk += 4;
        if (id == 93) atk += 6;
        return true;
    }
};

// 物品使用实现（唯一一份，无重复）
bool Backpack::useItemById(int id, Hero* hero) {
    if (items[id] <= 0) return false;

    // 钥匙：直接消耗
    if (id >= 61 && id <= 69) {
        items[id]--;
        return true;
    }

    if (id >= 71 && id <= 75) {
        items[id]--;
        hero->hp += 3;
        if (hero->hp > hero->maxHp) hero->hp = hero->maxHp;
        return true;
    }
    else if (id >= 76 && id <= 80) {
        items[id]--;
        hero->hp += hero->maxHp / 2;
        if (hero->hp > hero->maxHp) hero->hp = hero->maxHp;
        return true;
    }
    else if (id >= 81 && id <= 83) {
        items[id]--;
        hero->atk += 2;
        return true;
    }
    else if (id >= 84 && id <= 86) {
        items[id]--;
        hero->tempDef += 2;
        return true;
    }
    else if (id >= 87 && id <= 90) {
        items[id]--;
        hero->maxHp += 5;
        hero->hp += 5;
        return true;
    }
    else if (id == 91 || id == 92 || id == 93) {
        return hero->useWeapon(id);
    }
    return false;
}

void GraphicUI::drawPlayer(int x, int y)
{
    // 地图没初始化，或者 hero 指针为空，直接返回
    if (mapWindowW == 0 || mapWindowH == 0 || hero == nullptr)
        return;

    // 地图在窗口中居中
    int mapX = 150 + (800 - mapWindowW) / 2;
    int mapY = (750 - mapWindowH) / 2;

    // 计算玩家图片的绘制位置
    int drawX = mapX + x * gridSize;
    int drawY = mapY + y * gridSize;

    // 根据 skinId 选皮肤图片路径
    wstring skinPath = L"D:\\1-2C++\\diLaoGame\\人.png";
    switch (hero->skinId)
    {
    case 1: skinPath = L"D:\\1-2C++\\diLaoGame\\猪.png"; break;
    case 2: skinPath = L"D:\\1-2C++\\diLaoGame\\鬼.png"; break;
    case 3: skinPath = L"D:\\1-2C++\\diLaoGame\\仙.png"; break;
    case 4: skinPath = L"D:\\1-2C++\\diLaoGame\\神.png"; break;
    case 5: skinPath = L"D:\\1-2C++\\diLaoGame\\佛.png"; break;
    default: skinPath = L"D:\\1-2C++\\diLaoGame\\人.png"; break;
    }

    // 加载并绘制玩家图片
    IMAGE playerImg;
    loadimage(&playerImg, skinPath.c_str(), gridSize, gridSize);
    putimage(drawX, drawY, &playerImg);
}

// ==============================
// 地图类
// ==============================
class Map {
private:
    int data[20][20];
    int mapW, mapH;
    BaseUI* ui;
    Hero* hero;
    int startX, startY;
    int curDiff;
    int curLv;

    void copyMap(int src[20][20], int w, int h) {
        mapW = w; mapH = h;
        for (int i = 0; i < h; i++) for (int j = 0; j < w; j++) data[i][j] = src[i][j];
    }
    void mapEasy1() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,2,31,-1,6,100,71,3,6},
            {6,72,6,-1,11,4,6,3,32,6},
            {6,2,10,3,6,73,-1,6,4,6},
            {6,6,-1,100,2,3,6,33,4,6},
            {6,74,3,6,6,2,75,12,-1,6},
            {6,13,2,4,-1,6,6,3,100,6},
            {6,34,6,76,100,4,2,6,3,6},
            {6,4,14,61,6,3,35,-1,51,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }

    void mapEasy2() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,77,2,6,36,3,100,4,6},
            {6,3,4,6,12,-1,6,78,2,6},
            {6,37,6,2,3,79,6,6,62,6},
            {6,2,6,6,100,3,80,4,3,6},
            {6,71,4,-1,2,6,6,13,3,6},
            {6,6,100,2,6,31,4,2,81,6},
            {6,3,32,4,6,2,6,6,2,6},
            {6,52,14,72,3,4,33,2,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }

    void mapEasy3() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,3,34,4,6,100,73,2,6},
            {6,74,6,2,11,3,6,35,4,6},
            {6,2,9,4,6,75,3,6,2,6},
            {6,6,3,100,2,4,6,2,36,6},
            {6,76,2,6,6,3,77,12,4,6},
            {6,13,2,37,4,6,6,3,100,6},
            {6,4,6,78,100,2,31,6,63,6},
            {6,32,14,2,6,4,53,79,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }

    void mapNormal1() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6},
            {6,0,2,7,31,3,6,100,71,4,11,32,2,-1,6},
            {6,72,6,3,4,8,33,6,2,-1,6,3,100,2,6},
            {6,2,4,9,3,6,73,4,3,2,6,34,10,3,6},
            {6,6,100,2,3,-1,4,6,35,2,4,6,3,-1,6},
            {6,74,10,6,15,2,75,3,2,6,36,4,2,3,6},
            {6,100,2,37,3,6,6,4,76,2,6,3,11,4,6},
            {6,3,6,2,4,3,-1,6,3,77,2,6,4,2,6},
            {6,31,11,4,6,2,78,2,1,2,32,3,6,2,6},
            {6,2,3,6,79,2,6,3,4,-1,10,4,33,2,6},
            {6,12,2,100,3,6,34,2,6,4,2,3,6,2,6},
            {6,35,6,10,2,80,3,6,36,2,4,6,2,3,6},
            {6,3,4,2,6,2,13,37,2,6,4,2,71,2,6},
            {6,72,14,2,3,4,2,3,2,4,2,3,64,54,6},
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 15, 15); startX = 1; startY = 1;
    }

    void mapNormal2() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6},
            {6,0,7,31,2,6,3,4,100,73,32,11,3,2,6},
            {6,2,4,6,12,9,33,6,2,3,6,4,100,2,6},
            {6,74,6,8,2,3,6,6,34,2,4,6,7,2,6},
            {6,3,6,6,100,2,35,75,2,3,4,6,2,2,6},
            {6,76,2,3,4,6,6,13,36,2,6,3,2,4,6},
            {6,6,100,37,6,10,77,2,3,4,6,2,12,3,6},
            {6,2,31,3,6,2,6,6,2,78,4,6,2,3,6},
            {6,32,14,2,3,4,2,3,1,2,33,2,6,2,6},
            {6,4,2,6,79,2,6,3,4,-1,10,2,34,2,6},
            {6,12,35,2,4,6,2,3,6,4,2,3,6,2,6},
            {6,36,6,10,2,80,3,6,37,2,4,6,2,3,6},
            {6,2,3,2,6,2,13,31,2,6,3,2,71,2,6},
            {6,72,65,2,3,4,2,3,2,4,2,3,4,55,6},
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 15, 15); startX = 1; startY = 1;
    }

    void mapNormal3() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6},
            {6,0,3,31,2,6,100,7,71,32,6,2,3,4,6},
            {6,6,6,2,11,8,33,6,3,4,6,3,100,2,6},
            {6,72,3,4,6,2,3,9,34,2,4,6,2,3,6},
            {6,2,6,100,73,2,6,3,35,2,4,6,10,2,6},
            {6,74,2,6,6,3,36,12,10,4,6,2,3,2,6},
            {6,13,37,2,4,6,6,2,75,2,6,3,11,4,6},
            {6,2,6,7,100,2,31,6,3,76,4,6,2,3,6},
            {6,32,2,4,6,2,14,33,1,2,3,4,6,2,6},
            {6,3,4,6,77,2,6,3,4,-1,10,2,34,2,6},
            {6,12,35,2,4,6,2,3,6,4,2,3,6,2,6},
            {6,36,6,10,2,78,3,6,37,2,4,6,2,3,6},
            {6,2,3,2,6,2,13,31,2,6,3,2,71,2,6},
            {6,72,14,66,3,4,2,3,2,4,2,3,4,56,6},
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 15, 15); startX = 1; startY = 1;
    }

    void mapHard1() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6},
            {6,0,2,7,31,6,61,100,71,11,32,3,6,2,3,4,10,2,-1,6},
            {6,72,6,3,4,8,33,6,2,3,6,4,100,2,6,3,2,4,2,6},
            {6,2,3,2,6,6,9,34,2,4,6,3,10,2,3,4,6,2,3,6},
            {6,6,100,2,3,4,4,6,35,2,4,6,2,3,6,4,2,3,4,6},
            {6,73,10,6,15,2,62,74,36,2,6,3,2,4,6,2,11,3,4,6},
            {6,100,2,37,3,6,6,4,75,2,6,3,11,2,3,4,6,2,3,6},
            {6,3,6,2,4,3,4,6,3,76,2,6,2,4,6,2,3,4,2,6},
            {6,31,11,4,6,2,77,2,1,2,32,3,6,2,3,4,6,2,3,6},
            {6,2,3,6,78,2,6,3,4,-1,10,2,33,2,4,6,2,12,3,6},
            {6,12,34,2,4,6,2,3,6,4,2,3,6,2,3,4,6,2,3,6},
            {6,35,6,10,2,79,3,6,36,2,4,6,2,3,6,2,13,3,4,6},
            {6,2,3,2,6,2,13,37,2,6,3,2,71,2,6,4,2,3,4,6},
            {6,72,14,2,3,4,2,3,2,4,2,3,67,1,6,2,3,4,2,6},
            {6,3,4,6,80,2,6,3,4,-1,10,2,31,2,6,2,14,3,4,6},
            {6,12,32,2,4,6,2,3,6,4,2,3,6,2,3,4,6,2,3,6},
            {6,33,6,10,2,71,3,6,34,2,4,6,2,3,6,2,15,3,4,6},
            {6,2,3,2,6,2,13,35,2,6,3,2,72,2,6,4,2,3,4,6},
            {6,36,14,2,3,4,2,3,2,4,2,3,4,2,6,57,3,4,1,6},
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 20, 20); startX = 1; startY = 1;
    }

    void mapHard2() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6},
            {6,0,7,31,2,6,63,3,100,73,32,11,3,2,6,2,3,4,10,6},
            {6,2,4,6,12,9,33,6,2,3,6,4,100,2,6,3,2,4,2,6},
            {6,74,6,8,2,3,6,6,34,2,4,6,7,2,6,2,10,3,4,6},
            {6,3,6,6,100,2,64,75,35,2,3,6,2,4,6,2,3,4,2,6},
            {6,76,2,3,4,6,6,13,36,2,6,3,2,4,6,2,11,3,4,6},
            {6,6,100,37,6,10,77,2,3,4,6,2,12,3,6,2,3,4,2,6},
            {6,2,31,3,6,2,6,6,2,78,4,6,2,3,6,2,12,3,4,6},
            {6,32,14,2,3,4,2,3,1,2,33,2,6,2,3,4,6,2,3,6},
            {6,4,2,6,79,2,6,3,4,-1,10,2,34,2,4,6,2,13,3,6},
            {6,12,35,2,4,6,2,3,6,4,2,3,6,2,3,4,6,2,3,6},
            {6,36,6,10,2,80,3,6,37,2,4,6,2,3,6,2,14,3,4,6},
            {6,2,3,2,6,2,13,31,2,6,3,2,71,2,6,4,2,3,4,6},
            {6,72,14,2,3,4,2,3,2,4,2,3,68,2,2,6,2,3,1,6},
            {6,3,4,6,73,2,6,3,4,-1,10,2,32,2,6,2,15,3,4,6},
            {6,12,33,2,4,6,2,3,6,4,2,3,6,2,3,4,6,2,3,6},
            {6,34,6,10,2,74,3,6,35,2,4,6,2,3,6,2,16,3,4,6},
            {6,2,3,2,6,2,13,36,2,6,3,2,75,2,6,4,2,3,4,6},
            {6,37,14,2,3,4,2,3,2,4,2,3,4,2,6,58,3,4,1,6},
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 20, 20); startX = 1; startY = 1;
    }

    void mapHard3() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6},
            {6,0,3,31,6,65,100,7,71,32,6,2,3,4,6,2,3,4,10,6},
            {6,6,6,2,11,8,33,6,3,4,6,3,100,2,6,3,2,4,2,6},
            {6,72,3,4,6,2,3,9,34,2,4,6,2,3,6,2,10,3,4,6},
            {6,2,6,100,73,2,6,3,35,2,4,6,10,2,6,2,3,4,2,6},
            {6,74,2,6,6,3,66,12,10,36,6,2,3,4,6,2,11,3,4,6},
            {6,13,37,2,4,6,6,2,75,2,6,3,11,2,6,2,3,4,2,6},
            {6,2,6,7,100,2,31,6,3,76,32,6,2,3,6,2,12,3,4,6},
            {6,33,2,4,6,2,14,34,1,2,3,4,6,2,3,4,6,2,3,6},
            {6,3,4,6,77,2,6,3,4,-1,10,2,35,2,4,6,2,13,3,6},
            {6,12,36,2,4,6,2,3,6,4,2,3,6,2,3,4,6,2,3,6},
            {6,37,6,10,2,78,3,6,31,2,4,6,2,3,6,2,14,3,4,6},
            {6,2,3,2,6,2,13,32,2,6,3,2,71,2,6,4,2,3,4,6},
            {6,72,14,2,3,4,2,3,2,4,2,3,69,2,2,6,2,3,1,6},
            {6,3,4,6,73,2,6,3,4,-1,10,2,33,2,6,2,15,3,4,6},
            {6,12,34,2,4,6,2,3,6,4,2,3,6,2,3,4,6,2,3,6},
            {6,35,6,10,2,74,3,6,36,2,4,6,2,3,6,2,16,3,4,6},
            {6,2,3,2,6,2,13,36,2,6,3,2,75,2,6,4,2,3,4,6},
            {6,31,14,2,3,4,2,3,2,4,2,3,4,2,6,59,3,4,1,6},
            {6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 20, 20); startX = 1; startY = 1;
    }
    void mapSecret1() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,2,71,6,72,100,73,3,6},
            {6,74,6,31,11,4,6,75,2,6},
            {6,76,3,4,6,2,77,6,4,6},
            {6,6,78,2,3,79,4,6,2,6},
            {6,80,2,6,6,3,81,12,4,6},
            {6,13,82,3,4,6,6,83,2,6},
            {6,2,6,84,100,4,85,6,3,6},
            {6,4,14,2,6,86,3,4,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret2() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,3,72,6,73,100,74,2,6},
            {6,75,6,32,12,4,6,76,3,6},
            {6,77,2,3,6,4,78,6,2,6},
            {6,6,79,4,2,80,3,6,4,6},
            {6,81,2,6,6,3,82,13,2,6},
            {6,11,83,3,4,6,6,84,3,6},
            {6,4,6,85,100,4,86,6,2,6},
            {6,2,14,3,6,87,4,2,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret3() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,2,73,6,74,100,75,3,6},
            {6,76,6,33,13,4,6,77,2,6},
            {6,78,3,2,6,4,79,6,3,6},
            {6,6,80,2,4,81,3,6,2,6},
            {6,82,4,6,6,2,83,11,3,6},
            {6,12,84,2,3,6,6,85,2,6},
            {6,3,6,86,100,4,87,6,4,6},
            {6,2,11,3,6,88,2,4,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret4() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,3,74,6,75,100,76,2,6},
            {6,77,6,34,11,4,6,78,3,6},
            {6,79,2,3,6,2,80,6,2,6},
            {6,6,81,4,2,82,3,6,4,6},
            {6,83,2,6,6,4,84,12,2,6},
            {6,13,85,3,2,6,6,86,3,6},
            {6,2,6,87,100,4,88,6,2,6},
            {6,3,12,2,6,89,4,3,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret5() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,2,75,6,76,100,77,3,6},
            {6,78,6,35,12,4,6,79,2,6},
            {6,80,3,2,6,4,81,6,3,6},
            {6,6,82,2,4,83,3,6,2,6},
            {6,84,4,6,6,2,85,13,3,6},
            {6,11,86,2,3,6,6,87,2,6},
            {6,3,6,88,100,4,89,6,4,6},
            {6,2,13,3,6,90,2,3,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret6() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,3,76,6,77,100,78,2,6},
            {6,79,6,36,13,4,6,80,3,6},
            {6,81,2,3,6,2,81,6,2,6},
            {6,6,83,4,2,84,3,6,4,6},
            {6,85,2,6,6,4,86,11,2,6},
            {6,12,87,3,2,6,6,88,3,6},
            {6,2,6,89,100,4,90,6,2,6},
            {6,3,11,2,6,71,4,3,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret7() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,2,77,6,78,100,79,3,6},
            {6,80,6,37,11,4,6,81,2,6},
            {6,82,3,2,6,4,82,6,3,6},
            {6,6,84,2,4,85,3,6,2,6},
            {6,86,4,6,6,2,87,12,3,6},
            {6,13,88,2,3,6,6,89,2,6},
            {6,3,6,90,100,4,71,6,4,6},
            {6,2,12,3,6,72,2,3,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret8() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,3,78,6,79,100,80,2,6},
            {6,81,6,31,12,4,6,82,3,6},
            {6,83,2,3,6,2,84,6,2,6},
            {6,6,85,4,2,86,3,6,4,6},
            {6,87,2,6,6,4,88,13,2,6},
            {6,11,89,3,2,6,6,90,3,6},
            {6,2,6,71,100,4,72,6,2,6},
            {6,3,13,2,6,73,4,3,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }
    void mapSecret9() {
        int m[20][20] = {
            {6,6,6,6,6,6,6,6,6,6},
            {6,0,2,79,6,80,100,81,3,6},
            {6,82,6,32,13,4,6,83,2,6},
            {6,84,3,2,6,4,85,6,3,6},
            {6,6,86,2,4,87,3,6,2,6},
            {6,88,4,6,6,2,89,11,3,6},
            {6,12,90,2,3,6,6,71,2,6},
            {6,3,6,72,100,4,73,6,4,6},
            {6,2,11,3,6,74,2,3,1,6},
            {6,6,6,6,6,6,6,6,6,6}
        }; copyMap(m, 10, 10); startX = 1; startY = 1;
    }

public:
    Map(BaseUI* u, Hero* h) : ui(u), hero(h) {}
    void loadMap(int diff, int idx) {
        if (diff == 1) { idx == 1 ? mapEasy1() : idx == 2 ? mapEasy2() : mapEasy3(); }
        else if (diff == 2) { idx == 1 ? mapNormal1() : idx == 2 ? mapNormal2() : mapNormal3(); }
        else if (diff == 3) { idx == 1 ? mapHard1() : idx == 2 ? mapHard2() : mapHard3(); }
        curDiff = diff;
        curLv = idx;
    }
    void loadSecretMap(int secretLv) {
        if (secretLv == 1) mapSecret1();
        else if (secretLv == 2) mapSecret2();
        else if (secretLv == 3) mapSecret3();
        else if (secretLv == 4) mapSecret4();
        else if (secretLv == 5) mapSecret5();
        else if (secretLv == 6) mapSecret6();
        else if (secretLv == 7) mapSecret7();
        else if (secretLv == 8) mapSecret8();
        else if (secretLv == 9) mapSecret9();
    }
    void loadNormalMap() { loadMap(curDiff, curLv); }

    int getSecretLevelByDoor(int door) {
        return door - 50;
    }

    void show() {
        ui->clear();
        string diffStr;
        if (curDiff == 1) diffStr = "简单";
        else if (curDiff == 2) diffStr = "普通";
        else diffStr = "困难";
        string topLeft = "关卡：" + diffStr + to_string(curLv);
        string topRight = "生命:" + to_string(hero->hp) + "/" + to_string(hero->maxHp)
            + " 能量:" + to_string(hero->energy) + "/" + to_string(hero->maxEnergy);

        cout << "======================================================================" << endl;
        printf("||  %-25s %30s  ||\n", topLeft.c_str(), topRight.c_str());
        cout << "||==================================================================||" << endl;

        for (int i = 0; i < mapH; i++) {
            cout << "||";
            for (int j = 0; j < mapW; j++) {
                int g = data[i][j];
                if (j == hero->x && i == hero->y) {
                    cout << " " << hero->getSkinChar() << " ";
                    continue;
                }
                string s;
                if (g == 0)      s = "入";
                else if (g == 1) s = "出";
                else if (g == -1) s = "　";
                else if (g == 2) s = "草";
                else if (g == 3) s = "花";
                else if (g == 4) s = "丛";
                else if (g == 5) s = "　";
                else if (g == 6) s = "墙";
                else if (g >= 7 && g <= 10) s = "害";
                else if (g >= 11 && g <= 30) s = "怪";
                else if (g >= 31 && g <= 50) s = "人";
                else if (g >= 51 && g <= 59) s = "密";
                else if (g >= 61 && g <= 69) s = "钥";
                else if (g >= 71 && g <= 90) s = "药";
                else if (g == 100) s = "币";
                else s = "　";
                cout << " " << s << " ";
            }
            cout << "  ||" << endl;
        }

        cout << "||==================================================================||" << endl;
        cout << "||  背包：";
        int cnt = 0;
        for (int i = 0; i < 100; i++)
        {
            if (hero->bag.items[i] > 0 && cnt < 5)
            {
                string name;
                if (i >= 61 && i <= 69) name = "钥匙";
                else if (i >= 71 && i <= 90) name = "药水";
                else name = "道具";
                cout << name << "x" << hero->bag.items[i] << "  ";
                cnt++;
            }
        }
        if (cnt == 0) cout << "空空如也";
        cout << endl;
        cout << "======================================================================" << endl;
        cout << "\nW/A/S/D 移动  |  B 使用背包  |  Q 退出";
    }
    int getGrid(int x, int y) {
        if (x < 0 || x >= mapW || y < 0 || y >= mapH) return 6;
        return data[y][x];
    }
    void setGrid(int x, int y, int val) { if (x >= 0 && x < mapW && y >= 0 && y < mapH) data[y][x] = val; }
    int getStartX() { return startX; } int getStartY() { return startY; }
    int getWidth() { return mapW; } int getHeight() { return mapH; }
};

// ==============================
// 商城皮肤类
// ==============================
class Skin {
public:
    string name; int price; bool owned;
    Skin() : name(""), price(0), owned(false) {}
    Skin(string n, int p, bool o) : name(n), price(p), owned(o) {}
};

// ==============================
// NPC 系统
// ==============================
class UINPC {
public:
    virtual void showDialog(const string& content) = 0;
    virtual void showReward(const string& item) = 0;
    virtual void showHurt(int damage) = 0;
    virtual int waitChoice() = 0;
    virtual ~UINPC() = default;
};

class NPCSystem {
private:
    Hero* hero; UINPC* ui;
public:
    NPCSystem(Hero* h, UINPC* u) : hero(h), ui(u) {}
    void trigger(int npcId);  //在下面实现

    void storyOldMan() {
        ui->showDialog("老者：此间秘境妖兽横行，老夫行迹多年，留一瓶丹药予你傍身。");
        hero->bag.add(71);
        ui->showReward("获得【小型回血药】");
    }
    void storyInjuredHero() {
        ui->showDialog("负伤勇者：我已力竭难再前行，这瓶疗伤圣药，便托付于你继续征程。");
        hero->bag.add(76);
        ui->showReward("获得【中型回血药】");
    }
    void storyKnight() {
        ui->showDialog("落魄骑士：多谢少侠出手相救，无以为报，赠你一枚秘境古钥。");
        int keyId = 61 + rand() % 9;
        hero->bag.add(keyId);
        ui->showReward("获得【密室钥匙】");
    }
    void storyBlacksmith() {
        ui->showDialog("铸器匠人：我观你骨骼不凡，且替你淬炼兵刃，精进杀伐之力。");
        hero->atk += 2;
        ui->showReward("永久攻击 +2");
    }
    void storyPhysician() {
        ui->showDialog("隐世医者：红尘奔波皆为劳形，且静心片刻，我为你抚平周身伤势。");
        hero->hp = hero->maxHp;
        hero->energy = hero->maxEnergy;
        ui->showReward("生命值、能量已完全恢复");
    }
    void storyGuard() {
        ui->showDialog("秘境守将：长年镇守此地，深谙护身道法，赠你灵药强固体魄。");
        hero->bag.add(84);
        ui->showReward("获得【防御强化药】");
    }
    void storySage() {
        ui->showDialog("山野贤者：吸纳天地灵气，可拓宽肉身根骨，让你体魄更胜从前。");
        hero->bag.add(87);
        ui->showReward("获得【生命上限药】");
    }

    void storyTrap() {
        ui->showDialog("暗处暗藏机关陷阱！");
        hero->hp -= 2;
        if (hero->hp < 0) hero->hp = 0;
        ui->showHurt(2);
    }
    void storyKeeper() {
        ui->showDialog("秘境守护者：此乃密室之钥，赠予有缘之人。");
        hero->bag.add(60);
        ui->showReward("钥匙");
    }
};

class ConsoleNPC : public UINPC {
private: BaseUI* ui;
public:
    ConsoleNPC(BaseUI* u) : ui(u) {}
    void showDialog(const string& content) override { ui->clear(); ui->showMessage("===================="); ui->showMessage(content); ui->showMessage("===================="); system("pause"); }
    void showReward(const string& item) override { ui->showMessage("【获得】" + item); system("pause"); }
    void showHurt(int damage) override { ui->showMessage("【损失】" + to_string(damage) + "生命"); system("pause"); }
    int waitChoice() override { system("pause"); return 1; }
};

class GraphicNPC : public UINPC {
private:
    BaseUI* baseUi;
    string currentNpcPath;
    string currentItemPath;
public:
    GraphicNPC(BaseUI* u) : baseUi(u) {}

    // 辅助函数：根据NPC ID获取图片路径
    void setNpcAndItem(int npcId, int itemId = 0) {
        // NPC图片路径
        switch (npcId) {
        case 31: currentNpcPath = "D:\\1-2C++\\diLaoGame\\老者.png"; break;
        case 32: currentNpcPath = "D:\\1-2C++\\diLaoGame\\负伤勇者.png"; break;
        case 33: currentNpcPath = "D:\\1-2C++\\diLaoGame\\路人.png"; break;
        case 34: currentNpcPath = "D:\\1-2C++\\diLaoGame\\铸器匠人.png"; break;
        case 35: currentNpcPath = "D:\\1-2C++\\diLaoGame\\隐世医者.png"; break;
        case 36: currentNpcPath = "D:\\1-2C++\\diLaoGame\\秘境守将.png"; break;
        case 37: currentNpcPath = "D:\\1-2C++\\diLaoGame\\山野贤者.png"; break;
        default: currentNpcPath = "D:\\1-2C++\\diLaoGame\\路人.png";
        }
        // 道具图片路径
        if (itemId >= 71 && itemId <= 75) currentItemPath = "D:\\1-2C++\\diLaoGame\\小型回血药.png";
        else if (itemId >= 76 && itemId <= 80) currentItemPath = "D:\\1-2C++\\diLaoGame\\中型回血药.png";
        else if (itemId >= 81 && itemId <= 83) currentItemPath = "D:\\1-2C++\\diLaoGame\\攻击强化药.png";
        else if (itemId >= 84 && itemId <= 86) currentItemPath = "D:\\1-2C++\\diLaoGame\\防御强化药.png";
        else if (itemId >= 87 && itemId <= 90) currentItemPath = "D:\\1-2C++\\diLaoGame\\生命上限药.png";
        else if (itemId >= 61 && itemId <= 69) currentItemPath = "D:\\1-2C++\\diLaoGame\\钥匙1.png";
        else currentItemPath = ""; // 永久加属性的可能没图片
    }

    void showInteraction(const string& content, const string& rewardMsg) {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(baseUi);
        if (!gui) return;

        IMAGE bg, npcImg, itemImg;
        loadimage(&bg, _T("D:\\1-2C++\\diLaoGame\\主页背景图.png"), 1200, 750);

        while (true) {
            BeginBatchDraw();
            putimage(0, 0, &bg); // 绘制背景

            // 1. 绘制左侧 NPC (400x400 适当大小)
            loadimage(&npcImg, StrToWStr(currentNpcPath).c_str(), 400, 400);
            putimage(100, 150, &npcImg);

            // 2. 绘制右侧 道具 (如果存在)
            if (!currentItemPath.empty()) {
                loadimage(&itemImg, StrToWStr(currentItemPath).c_str(), 200, 200);
                putimage(850, 250, &itemImg);
            }

            // 3. 下方居中文字说明
            setbkmode(TRANSPARENT);
            settextcolor(WHITE);
            setfont(28, 0, L"黑体");
            wstring wContent = StrToWStr(content);
            wstring wReward = StrToWStr(rewardMsg);
            outtextxy(600 - textwidth(wContent.c_str()) / 2, 580, wContent.c_str());

            settextcolor(YELLOW);
            outtextxy(600 - textwidth(wReward.c_str()) / 2, 620, wReward.c_str());

            // 4. 返回按钮
            int btnX = 520, btnY = 670, btnW = 160, btnH = 50;
            setfillcolor(RGB(70, 70, 70));
            solidrectangle(btnX, btnY, btnX + btnW, btnY + btnH);
            settextcolor(WHITE);
            setfont(24, 0, L"黑体");
            outtextxy(btnX + 55, btnY + 12, L"返回");

            EndBatchDraw();

            if (MouseHit()) {
                ExMessage m = getmessage(EX_MOUSE);
                if (m.message == WM_LBUTTONDOWN) {
                    if (m.x >= btnX && m.x <= btnX + btnW && m.y >= btnY && m.y <= btnY + btnH) {
                        break; // 退出循环，返回地图
                    }
                }
            }
            Sleep(10);
        }
    }

    // 实现基类虚函数（图形版通过 showInteraction 统一处理，这些留空或简单调用）
    void showDialog(const string& content) override {}
    void showReward(const string& itemMsg) override {}
    void showHurt(int damage) override {}
    int waitChoice() override { return 1; }
};

// ==============================
// 战斗系统
// ==============================
string getDeathTip() {
    int r = rand() % 5;
    switch (r) {
    case 0: return "你倒在了冒险的路上...";
    case 1: return "勇者陨落，请重新出发！";
    case 2: return "体力耗尽，只好返回城镇...";
    case 3: return "太冒险了，先回去休整吧。";
    case 4: return "不敌强敌，暂避锋芒！";
    default: return "阵亡了，返回主菜单...";
    }
}

class UIBattle {
public:
    virtual void showBattleUI(Hero* hero, const string& monsterName, int mHp, int mAtk) = 0;
    virtual int showActionMenu() = 0;
    virtual void showMonsterAction(const string& act) = 0;
    virtual void showEffect(const string& msg) = 0;
    virtual void showWin(int coin) = 0;
    virtual void showLose() = 0;
    virtual ~UIBattle() = default;
};

class ConsoleBattle : public UIBattle {
private: BaseUI* ui; bool firstInput = true;
public:
    ConsoleBattle(BaseUI* u) : ui(u) {}
    void showBattleUI(Hero* hero, const string& monsterName, int mHp, int mAtk) override {
        ui->clear(); ui->showMessage("===== 战斗 ====="); ui->showMessage("怪物：" + monsterName);
        ui->showMessage("HP：" + to_string(mHp) + "  攻击：" + to_string(mAtk));
        ui->showMessage("------------------"); ui->showMessage("你 HP：" + to_string(hero->hp) + " / " + to_string(hero->maxHp));
        ui->showMessage("能量：" + to_string(hero->energy) + " / " + to_string(hero->maxEnergy));
        ui->showMessage("------------------"); ui->showMessage("请选择行动：");
        ui->showMessage("1. 普通攻击"); ui->showMessage("2. 技能攻击（消耗3能量）");
        ui->showMessage("3. 防御"); ui->showMessage("4. 逃跑"); ui->showMessage("------------------------------");
    }
    int showActionMenu() override {
        string prompt = firstInput ? "输入选项：" : "输入下一步："; firstInput = false; return ui->getChoice(prompt, 1, 4);
    }
    void showMonsterAction(const string& act) override { ui->showMessage(act); }
    void showEffect(const string& msg) override { ui->showMessage(msg); }
    void showWin(int coin) override {
        ui->clear(); ui->showMessage("===== 战斗胜利 ====="); ui->showMessage("你击败了怪物！");
        ui->showMessage("获得金币：" + to_string(coin)); ui->getChoice("按0返回地图", 0, 0);
    }
    void showLose() override {
        ui->clear(); ui->showMessage("===== 战斗失败 ====="); ui->showMessage(getDeathTip()); ui->getChoice("按0返回地图", 0, 0);
    }
};
class GraphicBattle : public UIBattle {
private:
    BaseUI* baseUi;
    string msg;

    // 统一管理按钮坐标，方便点击判定
    const int btnW = 300;
    const int btnH = 50;
    const int btnX = 450; // (1200-300)/2 居中
    const int startY = 460; // 按钮起始高度，上移避免出界
    const int gap = 15;   // 按钮间距

    void drawBattleBtn(int index, const wchar_t* text, bool disabled = false) {
        int y = startY + index * (btnH + gap);
        if (disabled) setfillcolor(RGB(80, 80, 80));
        else setfillcolor(RGB(60, 100, 180));

        solidrectangle(btnX, y, btnX + btnW, y + btnH);
        setlinecolor(WHITE);
        rectangle(btnX, y, btnX + btnW, y + btnH);

        settextcolor(WHITE);
        setfont(24, 0, L"黑体");
        // 文字居中处理
        outtextxy(btnX + (btnW - textwidth(text)) / 2, y + (btnH - 25) / 2, text);
    }

public:
    GraphicBattle(BaseUI* u) : baseUi(u) { msg = ""; }

    void showBattleUI(Hero* hero, const string& monsterName, int mHp, int mAtk) override {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(baseUi);
        if (!gui) return;

        BeginBatchDraw();
        gui->clear();

        settextcolor(YELLOW);
        setfont(40, 0, L"黑体");
        outtextxy(600 - textwidth(L"⚔ 决 战 ⚔") / 2, 30, L"⚔ 决 战 ⚔");

        // --- 怪物 (左) ---
        IMAGE mImg;
        wstring mPath = L"D:\\1-2C++\\diLaoGame\\小怪兽.png";
        if (monsterName == "最终BOSS") mPath = L"D:\\1-2C++\\diLaoGame\\最终BOSS.png";
        loadimage(&mImg, mPath.c_str(), 280, 280);
        putimage(180, 120, &mImg);

        settextcolor(LIGHTRED);
        setfont(26, 0, L"微软雅黑");
        wstring mInfo = StrToWStr(monsterName) + L" HP: " + to_wstring(mHp);
        outtextxy(320 - textwidth(mInfo.c_str()) / 2, 410, mInfo.c_str());

        // --- 勇者 (右) ---
        IMAGE hImg;
        wstring hPath = L"D:\\1-2C++\\diLaoGame\\人.png";
        loadimage(&hImg, hPath.c_str(), 280, 280);
        putimage(740, 120, &hImg);

        settextcolor(CYAN);
        wstring hInfo = L"勇者 HP: " + to_wstring(hero->hp) + L"/" + to_wstring(hero->maxHp);
        wstring eInfo = L"能量: " + to_wstring(hero->energy) + L"/" + to_wstring(hero->maxEnergy);
        outtextxy(880 - textwidth(hInfo.c_str()) / 2, 410, hInfo.c_str());
        outtextxy(880 - textwidth(eInfo.c_str()) / 2, 440, eInfo.c_str());

        // --- 战斗日志 (中) ---
        if (!msg.empty()) {
            settextcolor(WHITE);
            setfont(22, 0, L"微软雅黑");
            wstring wMsg = StrToWStr(msg);
            outtextxy(600 - textwidth(wMsg.c_str()) / 2, 380, wMsg.c_str());
        }

        // --- 绘制无序号按钮 ---
        drawBattleBtn(0, L"普通攻击");
        drawBattleBtn(1, L"技能攻击 (3能量)", hero->energy < 3);
        drawBattleBtn(2, L"防御姿态");
        drawBattleBtn(3, L"仓皇逃跑");

        EndBatchDraw();
    }

    int showActionMenu() override {
        ExMessage m;
        while (true) {
            // 使用 getmessage 会在这里等待鼠标消息，比 peekmessage 更稳定，不丢包
            m = getmessage(EX_MOUSE);

            // 只有当鼠标左键【按下】时才进行区域判定
            if (m.message == WM_LBUTTONDOWN) {
                // 检查 X 轴是否在按钮范围内 (450 到 750)
                if (m.x >= btnX && m.x <= btnX + btnW) {
                    for (int i = 0; i < 4; i++) {
                        int yTop = startY + i * (btnH + gap);
                        // 检查 Y 轴是否落在第 i 个按钮内
                        if (m.y >= yTop && m.y <= yTop + btnH) {
                            return i + 1; // 成功匹配，返回 1, 2, 3, 4
                        }
                    }
                }
            }
            Sleep(10); // 极其微小的延时，防止极端情况下的跑满单核
        }
    }

    void showEffect(const string& m) override { msg = m; }
    void showMonsterAction(const string& act) override { msg = "怪物" + act; }

    void showWin(int coin) override {
        msg = "胜利！获得金币 " + to_string(coin);
        // 此处不需要传真英雄，仅占位
        settextcolor(YELLOW);
        setfont(30, 0, L"黑体");
        outtextxy(600 - textwidth(L"点击任意处返回地图...") / 2, 300, L"点击任意处返回地图...");
        FlushBatchDraw();
        ExMessage m;
        while (true) { if (peekmessage(&m, EX_MOUSE) && m.message == WM_LBUTTONDOWN) break; Sleep(10); }
    }

    void showLose() override {
        msg = "你倒在了战斗中...";
        settextcolor(RED);
        setfont(30, 0, L"黑体");
        outtextxy(600 - textwidth(L"点击退出冒险...") / 2, 300, L"点击退出冒险...");
        FlushBatchDraw();
        ExMessage m;
        while (true) { if (peekmessage(&m, EX_MOUSE) && m.message == WM_LBUTTONDOWN) break; Sleep(10); }
    }
};
class BattleSystem {
private:
    Hero* hero; UIBattle* ui; Map* map;
    string monsterName; int mHp, mAtk, mEnergy, monsterId;

public:
    BattleSystem(Hero* h, UIBattle* u, Map* m) : hero(h), ui(u), map(m) {}

    void startBattle(int id) {
        monsterId = id; initMonster(id);
        hero->energy = 0; hero->tempAtk = 0; hero->tempDef = 0;

        bool isGraphic = (dynamic_cast<GraphicBattle*>(ui) != nullptr);

        while (true) {
            ui->showBattleUI(hero, monsterName, mHp, mAtk);
            int act = ui->showActionMenu();
            bool playerRun = playerAction(act);

            if (isGraphic) {
                ui->showBattleUI(hero, monsterName, mHp, mAtk);
            }

            // --- 情况 1：玩家主动逃跑 ---
            if (playerRun) {
                ui->showEffect("你仓皇逃跑了！怪物依然在原地...");
                // 注意：这里没有 setGrid，所以怪物图标会留在地图上
                if (isGraphic) Sleep(1000); else system("pause");
                return;
            }

            // --- 情况 2：怪物被击败 ---
            if (mHp <= 0) {
                win();
                // 击败之后，将格子改为 2 (草地/地面)，怪物消失
                map->setGrid(hero->x, hero->y, 5);
                break;
            }

            Sleep(600);

            ui->showEffect("===== 怪物反击 =====");
            if (isGraphic) ui->showBattleUI(hero, monsterName, mHp, mAtk);

            bool monsterRun = monsterAction();

            if (isGraphic) {
                ui->showBattleUI(hero, monsterName, mHp, mAtk);
                // 之前的点击确认逻辑
                settextcolor(YELLOW); setfont(20, 0, L"黑体");
                outtextxy(600 - textwidth(L"【点击确认】") / 2, 435, L"【点击确认】");
                FlushBatchDraw();
                ExMessage mNext;
                while (true) {
                    mNext = getmessage(EX_MOUSE);
                    if (mNext.message == WM_LBUTTONDOWN) break;
                    Sleep(10);
                }
            }
            else {
                system("pause");
            }

            // --- 情况 3：怪物逃跑 ---
            if (monsterRun) {
                ui->showEffect("怪物逃跑了！掉落了战利品！");
                hero->coin += 10;

                // 怪物逃跑后，不修改地图格子，怪物依然留在原地

                if (isGraphic) Sleep(1000); else system("pause");
                break;
            }

            if (hero->hp <= 0) { lose(); break; }
        }
    }

    bool playerAction(int act) {
        if (act == 1) {
            int dmg = hero->atk + hero->tempAtk;
            if (rand() % 100 < 25) { dmg = max(1, dmg / 2); mHp -= dmg; ui->showEffect("你造成了" + to_string(dmg) + "点伤害！(怪物防御减免)"); }
            else { mHp -= dmg; ui->showEffect("你造成了" + to_string(dmg) + "点伤害！"); }
            hero->energy++; if (hero->energy > hero->maxEnergy) hero->energy = hero->maxEnergy;
        }
        else if (act == 2) {
            if (hero->energy < 3) { ui->showEffect("能量不足！"); return false; }
            hero->energy -= 3; int dmg = (hero->atk + hero->tempAtk) * 2;
            if (rand() % 100 < 25) { dmg = max(1, dmg / 2); mHp -= dmg; ui->showEffect("技能爆发！造成" + to_string(dmg) + "伤害！(怪物防御减免)"); }
            else { mHp -= dmg; ui->showEffect("技能爆发！造成" + to_string(dmg) + "伤害！"); }
        }
        else if (act == 3) { hero->tempDef += 2; ui->showEffect("你摆出防御姿态！"); }
        else if (act == 4) { return true; }
        return false;
    }

    bool monsterAction() {
        int r = rand() % 100;
        if (r < 60) { int dmg = max(1, mAtk - hero->tempDef); hero->hp -= dmg; ui->showMonsterAction("发起攻击！你受到" + to_string(dmg) + "伤害！"); }
        else if (r < 95) { ui->showEffect("怪物竖起护盾防御，收到的伤害减少了！"); }
        else { ui->showEffect("怪物吓得转身逃跑了！"); return true; }
        return false;
    }

    void initMonster(int id) {
        if (id == 11) { monsterName = "小怪兽"; mHp = 15; mAtk = 2; mEnergy = 0; }
        else if (id == 12) { monsterName = "精英怪"; mHp = 25; mAtk = 4; mEnergy = 1; }
        else if (id == 14) { monsterName = "最终BOSS"; mHp = 40; mAtk = 6; mEnergy = 2; }
        else { monsterName = "未知怪物"; mHp = 10; mAtk = 1; mEnergy = 0; }
    }

    void win() { hero->coin += 10; ui->showWin(10); }
    void lose() {
        ui->showLose();
        hero->hp = hero->maxHp;
        hero->energy = 0;
        hero->tempAtk = 0;
        hero->tempDef = 0;
        hero->resetPos(map->getStartX(), map->getStartY());
    }
};
// ==============================
// 主菜单
// ==============================
class Menu {
public:

    BaseUI* ui; Hero hero; Map map;
    Skin skins[6] = { {"人",0,true},{"猪",30,false},{"鬼",50,false}, {"仙",50,false},{"神",150,false},{"佛",500,false} };
    ~Menu() {};

    // 根据道具ID获取道具名称的辅助函数
    string GetItemNameStr(int id) {
        if (id == 91) return "铁剑(攻击+2)";
        if (id == 92) return "钢剑(攻击+4)";
        if (id == 93) return "金剑(攻击+6)";
        if (id >= 71 && id <= 75) return "小型回血药";
        if (id >= 76 && id <= 80) return "中型回血药";
        if (id >= 81 && id <= 83) return "攻击强化药";
        if (id >= 84 && id <= 86) return "防御强化药";
        if (id >= 87 && id <= 90) return "生命上限药";
        if (id >= 61 && id <= 69) return "钥匙";
        return "未知道具";
    }

    void loadUserProgress() {
        UserData* d = getCurrentUser(); if (!d) return;
        hero.coin = d->coin;
        hero.skinId = 0;
        for (int i = 0; i < 6; i++) skins[i].owned = d->skinOwned[i];
        for (int i = 0; i < 100; i++) hero.bag.items[i] = d->backpack[i];
    }

    void saveUserProgress() {
        UserData* d = getCurrentUser(); if (!d) return;
        d->coin = hero.coin;
        for (int i = 0; i < 6; i++) d->skinOwned[i] = skins[i].owned;
        for (int i = 0; i < 100; i++) d->backpack[i] = hero.bag.items[i];
        saveAllUsers();
        // =======================================================
        // 按照【道具名，数量，顺序】格式持久化到独立文档
        // =======================================================
        ofstream docFile(currentUser + "_backpack_doc.txt");
        if (docFile) {
            int order = 1; // 顺序计数器

            // 1. 首先写入金币记录
            docFile << "金币," << hero.coin << "," << order++ << "\n";

            // 2. 遍历背包，按当前存储顺序写入拥有的道具
            for (int i = 1; i < 100; i++) {
                if (hero.bag.items[i] > 0) {
                    docFile << GetItemNameStr(i) << ","
                        << hero.bag.items[i] << ","
                        << order++ << "\n";
                }
            }
            docFile.close();
        }
    }

    Menu(BaseUI* u) : ui(u), map(u, &hero) {}

    void run() {
        loadAllUsers();
        while (true) {
            ui->showMenu("欢迎来到勇者冒险");
            ui->showMessage("1.登录  2.注册  0.退出");
            int c = ui->getChoice("选择：", 0, 2);

            if (c == 0) break;
            if (c == 2) registerUser();
            if (c == 1)
                if (login())
                    runMainMenu();
        }
    }

    bool login() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (gui) {
            return gui->loginUI();
        }

        ui->showMenu("登录");
        string name, pwd;
        cout << "用户名："; cin >> name;
        cout << "密码："; cin >> pwd;
        for (auto& u : userList) {
            if (u.username == name && u.password == pwd) {
                currentUser = name;
                loadUserProgress();
                ui->showMessage("登录成功！");
                system("pause");
                return true;
            }
        }
        ui->showMessage("账号或密码错误！");
        system("pause");
        return false;
    }

    void registerUser() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);

        // 图形界面：registerUI 已经自己做完一切了！
        if (gui) {
            gui->registerUI();  // 只需要调用，剩下什么都不用做
            return;
        }

        // 控制台注册（保持不动）
        ui->showMenu("注册");
        string name, pwd;
        cout << "用户名："; cin >> name;
        if (userExists(name)) {
            ui->showMessage("用户名已存在！");
            system("pause");
            return;
        }
        cout << "密码："; cin >> pwd;
        UserData d;
        d.username = name;
        d.password = pwd;
        d.coin = 50;
        for (int i = 0; i < 6; i++)
            d.skinOwned[i] = (i == 0);
        memset(d.backpack, 0, sizeof(d.backpack));
        userList.push_back(d);
        saveAllUsers();
        ui->showMessage("注册成功！赠送50金币！");
        system("pause");
    }

    //图形界面内的存档的展示
    void openSaveMenu() {
        SaveSystem saveSys;
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);

        // ========================
        // 适配 1200×750 大窗口
        // ========================
        const int screenW = 1200;   // 改成大窗口
        const int screenH = 750;
        const int centerX = screenW / 2;  // 新中心点 600

        // 按钮大小（更协调）
        const int btnW = 380;
        const int btnH = 70;

        // 自动居中计算
        const int btnLeft = centerX - btnW / 2;

        // 垂直位置（大窗口居中）
        const int titleY = 140;
        const int btn1Y = 240;
        const int btn2Y = 340;
        const int btn3Y = 440;

        // 背景图按 1200×750 加载
        IMAGE bg;
        loadimage(&bg, _T("D:\\1-2C++\\diLaoGame\\主页背景图.png"), screenW, screenH);

        while (true) {
            BeginBatchDraw();
            // 全屏铺满背景
            putimage(0, 0, screenW, screenH, &bg, 0, 0);

            setbkmode(TRANSPARENT);
            settextcolor(WHITE);

            // ========================
            // 标题（1200窗口居中）
            // ========================
            setfont(36, 0, _T("黑体"));
            int titleX = centerX - textwidth(_T("存档管理")) / 2;
            outtextxy(titleX, titleY, _T("存档管理"));

            // ========================
            // 按钮1：覆盖保存
            // ========================
            setfillcolor(RGB(50, 50, 80));
            solidrectangle(btnLeft, btn1Y, btnLeft + btnW, btn1Y + btnH);
            setfont(26, 0, _T("黑体"));
            int t1X = centerX - textwidth(_T("覆盖保存当前进度")) / 2;
            outtextxy(t1X, btn1Y + 22, _T("覆盖保存当前进度"));

            // ========================
            // 按钮2：读取存档
            // ========================
            solidrectangle(btnLeft, btn2Y, btnLeft + btnW, btn2Y + btnH);
            int t2X = centerX - textwidth(_T("读取上次存档")) / 2;
            outtextxy(t2X, btn2Y + 22, _T("读取上次存档"));

            // ========================
            // 按钮3：返回
            // ========================
            solidrectangle(btnLeft, btn3Y, btnLeft + btnW, btn3Y + btnH);
            int t3X = centerX - textwidth(_T("返回")) / 2;
            outtextxy(t3X, btn3Y + 22, _T("返回"));

            EndBatchDraw();

            // ========================
            // 鼠标点击（适配新位置）
            // ========================
            if (MouseHit()) {
                MOUSEMSG m = GetMouseMsg();
                if (m.uMsg == WM_LBUTTONDOWN) {
                    int mx = m.x, my = m.y;

                    // 保存
                    if (mx >= btnLeft && mx <= btnLeft + btnW && my >= btn1Y && my <= btn1Y + btnH) {
                        saveUserProgress();// 优先调用此函数同步内存并生成独立背包文档
                        saveSys.saveLastUser();
                        gui->showMessage("存档成功！");
                        Sleep(800);
                    }
                    // 读取
                    else if (mx >= btnLeft && mx <= btnLeft + btnW && my >= btn2Y && my <= btn2Y + btnH) {
                        if (saveSys.loadLastUser()) {
                            gui->showMessage("读档成功！");
                        }
                        else {
                            gui->showMessage("无存档记录！");
                        }
                        Sleep(800);
                    }
                    // 返回
                    else if (mx >= btnLeft && mx <= btnLeft + btnW && my >= btn3Y && my <= btn3Y + btnH) {
                        return;
                    }
                }
            }
            Sleep(10);
        }
    }

    // ==============================
    // 控制台存档菜单
    // ==============================
    void consoleSaveMenu() {
        SaveSystem saveSys;
        ui->showMenu("存档系统");
        ui->showMessage("1.保存当前进度  2.读取上次存档  0.返回");
        int c = ui->getChoice("选择：", 0, 2);
        if (c == 1) {
            saveUserProgress(); // 优先调用此函数同步内存并生成独立背包文档
            saveSys.saveLastUser();
            ui->showMessage("存档成功！");
            system("pause");
        }
        if (c == 2) {
            if (saveSys.loadLastUser())
                ui->showMessage("读档成功！");
            else
                ui->showMessage("无存档记录！");
            system("pause");
        }
    }

    void runMainMenu() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);

        if (gui != nullptr) {
            int cx = 600;
            int btnW = 240, btnH = 60;
            while (true) {
                BeginBatchDraw();
                gui->clear();

                gui->drawButton(cx, 80, "★ 主 菜 单 ★");

                gui->drawButton(cx, 220, "1. 开始冒险");
                gui->drawButton(cx, 300, "2. 商    店");
                gui->drawButton(cx, 380, "3. 背    包");
                gui->drawButton(cx, 460, "4. 存    档");
                gui->drawButton(cx, 560, "5. 退出登录");

                EndBatchDraw();

                if (MouseHit()) {
                    MOUSEMSG m = GetMouseMsg();
                    gui->mouseX = m.x;
                    gui->mouseY = m.y;

                    if (m.uMsg == WM_LBUTTONDOWN) {
                        if (gui->isClick(cx, 220)) {
                            startGame();
                        }
                        else if (gui->isClick(cx, 300)) {
                            openShop();
                        }
                        else if (gui->isClick(cx, 380)) {
                            openBag();
                        }
                        else if (gui->isClick(cx, 460)) {
                            openSaveMenu();
                        }
                        else if (gui->isClick(cx, 560)) {
                            SaveSystem().saveLastUser();
                            currentUser = "";
                            return;
                        }
                    }
                }
                Sleep(10);
            }
        }
        else {
            while (true) {
                ui->showMenu("主菜单");
                ui->showMessage("1.开始冒险 2.商店 3.背包 4.存档 5.退出登录");
                int c = ui->getChoice("选择：", 1, 5);
                if (c == 5) {
                    SaveSystem().saveLastUser();
                    currentUser = "";
                    break;
                }
                if (c == 1) startGame();
                if (c == 2) openShop();
                if (c == 3) openBag();
                if (c == 4) {
                    consoleSaveMenu(); // ← 控制台存档
                }
            }
        }
    }

    void startGame() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (gui != nullptr) {
            // ==============================
            // 图形版：选难度 + 选关界面
            // ==============================
            openLevelSelectUI();
        }
        else {
            // 你原来的控制台逻辑不动
            ui->showMenu("选择难度");
            int diff = ui->getChoice("1.简单 2.普通 3.困难:", 1, 3);

            UserData* d = getCurrentUser();
            if (!d) return;

            int unlockMax = 1;
            if (d->level[diff - 1][0]) unlockMax = 2;
            if (d->level[diff - 1][1]) unlockMax = 3;

            if (unlockMax == 1)
            {
                ui->showMessage("暂未解锁下一关，当前只能挑战第1关！");
                system("pause");
            }
            else if (unlockMax == 2)
            {
                ui->showMessage("已解锁：第1、2关，尚未解锁第3关");
                system("pause");
            }
            else
            {
                ui->showMessage("本难度全部关卡已解锁！");
                system("pause");
            }

            int lv = ui->getChoice("请选择关卡(1-" + to_string(unlockMax) + "):", 1, unlockMax);

            map.loadMap(diff, lv);
            bool isWin = playMode();

            if (isWin && hero.hp > 0)
            {
                if (!d->level[diff - 1][lv - 1])
                {
                    d->level[diff - 1][lv - 1] = true;
                    ui->showMessage("恭喜通关！已自动解锁下一关！");
                    system("pause");
                    saveUserProgress();
                }
            }
            else
            {
                ui->showMessage("已退出关卡，本次进度不保存！");
                system("pause");
            }
        }
    }
    // 原版控制台道具商店（完全保留）
    void openItemShop() {
        ui->showMenu("道具商店");
        hero.showStatus(ui);
        ui->showMessage("=== 武器 ===");
        ui->showMessage("1.铁剑(攻击+2) 价格:20");
        ui->showMessage("2.钢剑(攻击+4) 价格:50");
        ui->showMessage("3.金剑(攻击+6) 价格:100");
        ui->showMessage("=== 药水 ===");
        ui->showMessage("4.小型回血药 价格:10");
        ui->showMessage("5.中型回血药 价格:25");
        ui->showMessage("6.攻击强化药 价格:30");
        ui->showMessage("7.防御强化药 价格:30");
        ui->showMessage("8.生命上限药 价格:40");
        ui->showMessage("0.返回");

        int c = ui->getChoice("购买:", 0, 8);
        if (c == 0) return;

        bool ok = false;
        if (c == 1 && hero.coin >= 20) { hero.coin -= 20; hero.bag.add(91); ok = 1; }
        if (c == 2 && hero.coin >= 50) { hero.coin -= 50; hero.bag.add(92); ok = 1; }
        if (c == 3 && hero.coin >= 100) { hero.coin -= 100; hero.bag.add(93); ok = 1; }
        if (c == 4 && hero.coin >= 10) { hero.coin -= 10; hero.bag.add(71); ok = 1; }
        if (c == 5 && hero.coin >= 25) { hero.coin -= 25; hero.bag.add(76); ok = 1; }
        if (c == 6 && hero.coin >= 30) { hero.coin -= 30; hero.bag.add(81); ok = 1; }
        if (c == 7 && hero.coin >= 30) { hero.coin -= 30; hero.bag.add(84); ok = 1; }
        if (c == 8 && hero.coin >= 40) { hero.coin -= 40; hero.bag.add(87); ok = 1; }

        if (ok) ui->showMessage("购买成功！");
        else ui->showMessage("金币不足！");
        system("pause");
    }
    // ==============================
// 图形版 - 道具商店 最终布局版
// 1.返回改为"返回" 2.药水列纵向散开 3.不强制和左边对齐
// ==============================
    void openItemShopGraphic() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (!gui) return;

        // ========================
        // 适配 1200×750 大窗口布局
        // ========================
        int leftX = 220;    // 左侧武器列 X
        int rightX = 720;    // 右侧药水列 X
        int imgSize = 90;     // 道具图标大小
        int btnW = 75;     // 购买按钮宽
        int btnH = 38;     // 购买按钮高

        struct Item {
            string name;
            string desc;
            int price;
            int id;
            int x, y;
        };

        // 左侧武器（居中、间距均匀）
        vector<Item> weapons = {
            {"铁剑",     "攻击+2",        20, 91, leftX, 120},
            {"钢剑",     "攻击+4",        50, 92, leftX, 250},
            {"金剑",     "攻击+6",       100, 93, leftX, 380},
        };

        // 右侧药水（完全对齐大窗口）
        vector<Item> potions = {
            {"小型回血药",  "回血+3",      10, 71, rightX, 100},
            {"中型回血药",  "回半血",      25, 76, rightX, 225},
            {"攻击强化药",  "攻击+2",      30, 81, rightX, 350},
            {"防御强化药",  "防御+2",      30, 84, rightX, 475},
            {"生命上限药",  "生命上限+5",  40, 87, rightX, 600},
        };

        while (true) {
            BeginBatchDraw();
            gui->clear();

            // ========================
            // 标题（居中在 1200 窗口）
            // ========================
            settextcolor(WHITE);
            setfont(32, 0, L"黑体");
            outtextxy(500, 40, L"★ 道具商店 ★");

            // ========================
            // 右上角金币（适配大窗口）
            // ========================
            wstring coinTip = L"金币：" + StrToWStr(to_string(hero.coin));
            setfont(26, 0, L"黑体");
            outtextxy(950, 30, coinTip.c_str());

            // ========================
            // 绘制单个道具
            // ========================
            auto drawOneItem = [&](Item& it) {
                // 图标边框
                setlinecolor(RGB(180, 180, 180));
                rectangle(it.x, it.y, it.x + imgSize, it.y + imgSize);

                // 加载图片
                IMAGE img;
                string path = "D:\\1-2C++\\diLaoGame\\" + it.name + ".png";
                loadimage(&img, StrToWStr(path).c_str(), imgSize, imgSize);
                putimage(it.x, it.y, &img);

                // 文字信息
                int tx = it.x + imgSize + 20;
                int ty = it.y + 10;
                setfont(24, 0, L"黑体");
                settextcolor(WHITE);

                outtextxy(tx, ty, StrToWStr(it.name).c_str());    ty += 36;
                outtextxy(tx, ty, StrToWStr(it.desc).c_str());    ty += 36;
                outtextxy(tx, ty, (L"价格：" + StrToWStr(to_string(it.price))).c_str());

                // 购买按钮（位置重新适配）
                int bx = it.x - btnW - 15;
                int by = it.y + (imgSize - btnH) / 2;

                setfillcolor(RGB(60, 160, 80));
                solidrectangle(bx, by, bx + btnW, by + btnH);
                settextcolor(WHITE);
                setfont(22, 0, L"黑体");
                outtextxy(bx + 12, by + 6, L"购买");
                };

            // 绘制所有道具
            for (auto& w : weapons) drawOneItem(w);
            for (auto& p : potions) drawOneItem(p);

            // ========================
            // 返回按钮（大窗口左下角）
            // ========================
            int backX = 50;
            int backY = 650;
            int backW = 90;
            int backH = 45;
            setfillcolor(RGB(70, 70, 70));
            solidrectangle(backX, backY, backX + backW, backY + backH);
            settextcolor(WHITE);
            setfont(24, 0, L"黑体");
            outtextxy(backX + 20, backY + 8, L"返回");

            EndBatchDraw();

            // ========================
            // 鼠标点击判定（全部重写）
            // ========================
            if (MouseHit()) {
                MOUSEMSG m = GetMouseMsg();
                int mx = m.x;
                int my = m.y;

                auto isBuyBtn = [&](Item& it) {
                    int bx = it.x - btnW - 15;
                    int by = it.y + (imgSize - btnH) / 2;
                    return mx >= bx && mx <= bx + btnW && my >= by && my <= by + btnH;
                    };

                if (m.uMsg == WM_LBUTTONDOWN) {
                    // 返回按钮
                    if (mx >= backX && mx <= backX + backW && my >= backY && my <= backY + backH) {
                        return;
                    }

                    // 购买武器
                    for (auto& w : weapons) {
                        if (isBuyBtn(w)) {
                            if (hero.coin >= w.price) {
                                hero.coin -= w.price;
                                hero.bag.add(w.id);
                                gui->showMessage(("购买成功：" + w.name).c_str());
                            }
                            else {
                                gui->showMessage("金币不足！");
                            }
                            Sleep(600);
                        }
                    }

                    // 购买药水
                    for (auto& p : potions) {
                        if (isBuyBtn(p)) {
                            if (hero.coin >= p.price) {
                                hero.coin -= p.price;
                                hero.bag.add(p.id);
                                gui->showMessage(("购买成功：" + p.name).c_str());
                            }
                            else {
                                gui->showMessage("金币不足！");
                            }
                            Sleep(600);
                        }
                    }
                }
            }
            Sleep(10);
        }
    }

    void shop() {
        while (true)
        {
            ui->showMenu("勇者皮肤商城");
            cout << "当前金币：" << hero.coin << endl;
            cout << "========================================" << endl;
            cout << "【皮肤列表】" << endl;
            cout << " 0 - 人    免费   | " << (skins[0].owned ? "已拥有" : "未拥有") << endl;
            cout << " 1 - 猪    30金币 | " << (skins[1].owned ? "已拥有" : "未拥有") << endl;
            cout << " 2 - 鬼    50金币 | " << (skins[2].owned ? "已拥有" : "未拥有") << endl;
            cout << " 3 - 仙    50金币 | " << (skins[3].owned ? "未拥有" : "未拥有") << endl;
            cout << " 4 - 神   150金币 | " << (skins[4].owned ? "已拥有" : "未拥有") << endl;
            cout << " 5 - 佛   500金币 | " << (skins[5].owned ? "已拥有" : "未拥有") << endl;
            cout << "========================================" << endl;
            cout << "输入编号预览/购买/切换 | 按 00 返回" << endl;

            string input;
            cout << "请选择皮肤编号(0~5)：";
            cin >> input;

            if (input == "00") {
                break;
            }

            int c = atoi(input.c_str());
            if (c < 0 || c > 5) {
                ui->showMessage("输入无效！");
                system("pause");
                continue;
            }

            ui->clear();
            cout << "==============================" << endl;
            cout << "        皮肤预览：" << skins[c].name << endl;
            cout << "==============================" << endl;
            cout << "    形象：【" << hero.getSkinChar() << "】 → 【" << skins[c].name << "】" << endl;
            cout << "    价格：" << skins[c].price << " 金币" << endl;
            cout << "    状态：" << (skins[c].owned ? "已拥有，可直接穿戴" : "未拥有，可购买") << endl;
            cout << "==============================" << endl;

            if (skins[c].owned) {
                hero.skinId = c;
                cout << " 已成功切换为【" << skins[c].name << "】皮肤！" << endl;
                saveUserProgress();
            }
            else {
                if (hero.coin >= skins[c].price) {
                    hero.coin -= skins[c].price;
                    skins[c].owned = true;
                    hero.skinId = c;
                    cout << " 购买成功！自动穿戴【" << skins[c].name << "】" << endl;
                    saveUserProgress();
                }
                else {
                    cout << " 金币不足，无法购买！" << endl;
                }
            }
            system("pause");
        }
    }

    // 图形版 - 皮肤商城
    void openSkinShopGraphic()
    {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (!gui) return;

        const int imgW = 90;
        const int imgH = 90;
        const int btnW = 75;
        const int btnH = 28;

        // ========================
        // 全新布局：适配 1200×750 窗口
        // ========================
        int colLeft = 300;   // 左列
        int colMid = 550;   // 中列
        int colRight = 800;   // 右列
        int row1Y = 120;   // 第1行
        int row2Y = 270;   // 第2行
        int row3Y = 420;   // 第3行

        // 提示文字
        wstring tip = L"";
        int tipTimer = 0;

        while (true)
        {
            BeginBatchDraw();
            gui->clear();

            // 标题（居中）
            settextcolor(WHITE);
            setfont(32, 0, L"黑体");
            outtextxy(520, 50, L"★ 皮肤商城 ★");

            // 金币（右上角）
            wstring coinStr = L"金币：" + StrToWStr(to_string(hero.coin));
            setfont(26, 0, L"黑体");
            outtextxy(980, 30, coinStr.c_str());

            // 绘制6个皮肤
            auto drawOneSkin = [&](int index, int x, int y) {
                Skin& sk = skins[index];

                setlinecolor(RGB(160, 160, 160));
                rectangle(x, y, x + imgW, y + imgH);

                string path = "D:\\1-2C++\\diLaoGame\\" + sk.name + ".png";
                IMAGE img;
                loadimage(&img, StrToWStr(path).c_str(), imgW, imgH);
                putimage(x, y, &img);

                int tx = x + imgW + 18;
                int ty = y + 10;
                setfont(24, 0, L"黑体");
                settextcolor(WHITE);
                outtextxy(tx, ty, StrToWStr(sk.name).c_str());
                ty += 28;

                // 正在使用
                if (hero.skinId == index) {
                    settextcolor(RGB(0, 255, 0));
                    outtextxy(tx, ty, L"正在使用");
                }
                // 已拥有
                else if (sk.owned) {
                    settextcolor(RGB(100, 200, 255));
                    outtextxy(tx, ty, L"已拥有");

                    int bx = tx;
                    int by = ty + 28;
                    setfillcolor(RGB(0, 180, 0));
                    solidrectangle(bx, by, bx + btnW, by + btnH);
                    settextcolor(WHITE);
                    setfont(20, 0, L"黑体");
                    outtextxy(bx + 12, by + 3, L"穿戴");
                }
                // 未拥有
                else {
                    settextcolor(YELLOW);
                    outtextxy(tx, ty, (L"价格：" + StrToWStr(to_string(sk.price))).c_str());

                    int bx = tx;
                    int by = ty + 28;
                    setfillcolor(RGB(40, 140, 80));
                    solidrectangle(bx, by, bx + btnW, by + btnH);
                    settextcolor(WHITE);
                    setfont(20, 0, L"黑体");
                    outtextxy(bx + 12, by + 3, L"购买");
                }
                };

            // 新布局排版
            drawOneSkin(0, colMid, row1Y);
            drawOneSkin(1, colLeft, row2Y);
            drawOneSkin(2, colMid, row2Y);
            drawOneSkin(3, colRight, row2Y);
            drawOneSkin(4, colLeft, row3Y);
            drawOneSkin(5, colMid, row3Y);

            // 返回按钮（左下角）
            int backX = 80, backY = 650;
            setfillcolor(RGB(70, 70, 70));
            solidrectangle(backX, backY, backX + 90, backY + 45);
            settextcolor(WHITE);
            setfont(24, 0, L"黑体");
            outtextxy(backX + 25, backY + 10, L"返回");

            // 提示
            if (tipTimer > 0) {
                setfont(26, 0, L"黑体");
                settextcolor(YELLOW);
                outtextxy(520, 550, tip.c_str());
                tipTimer--;
            }

            EndBatchDraw();

            // 鼠标点击
            if (MouseHit()) {
                MOUSEMSG m = GetMouseMsg();
                if (m.uMsg == WM_LBUTTONDOWN) {
                    int mx = m.x, my = m.y;

                    // 返回
                    if (mx >= backX && mx <= backX + 90 && my >= backY && my <= backY + 45) {
                        saveUserProgress();
                        return;
                    }

                    // 检测按钮
                    auto checkBtn = [&](int index, int x, int y) -> bool {
                        Skin& sk = skins[index];
                        int tx = x + imgW + 18;
                        int ty = y + 10 + 28;
                        int bx = tx;
                        int by = ty + 28;

                        if (mx >= bx && mx <= bx + btnW && my >= by && my <= by + btnH)
                        {
                            if (!sk.owned) {
                                if (hero.coin >= sk.price) {
                                    hero.coin -= sk.price;
                                    sk.owned = true;
                                    tip = L"购买成功！";
                                }
                                else {
                                    tip = L"金币不足！";
                                }
                            }
                            else {
                                hero.skinId = index;
                                tip = L"穿戴成功！";
                            }
                            tipTimer = 60;
                            saveUserProgress();
                            return true;
                        }
                        return false;
                        };

                    checkBtn(0, colMid, row1Y);
                    checkBtn(1, colLeft, row2Y);
                    checkBtn(2, colMid, row2Y);
                    checkBtn(3, colRight, row2Y);
                    checkBtn(4, colLeft, row3Y);
                    checkBtn(5, colMid, row3Y);
                }
            }
            Sleep(10);
        }
    }

    void openShop() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (gui != nullptr) {
            // ==============================
            // 图形版 - 商店主界面 
            // ==============================
            while (true) {
                BeginBatchDraw();
                gui->clear();

                // 全部居中在 1200 窗口，新中心点 600
                gui->drawButton(600, 180, "★ 商 店 ★");
                gui->drawButton(600, 280, "道具商店");
                gui->drawButton(600, 380, "皮肤商城");
                gui->drawButton(600, 480, "返回");

                EndBatchDraw();

                if (MouseHit()) {
                    MOUSEMSG m = GetMouseMsg();
                    gui->mouseX = m.x;
                    gui->mouseY = m.y;

                    if (m.uMsg == WM_LBUTTONDOWN) {
                        if (gui->isClick(600, 280)) {
                            openItemShopGraphic();
                        }
                        if (gui->isClick(600, 380)) {
                            openSkinShopGraphic();
                        }
                        if (gui->isClick(600, 480)) {
                            return;
                        }
                    }
                }
                Sleep(10);
            }
        }
        else {
            // 控制台原版保留
            while (true) {
                ui->showMenu("商店");
                cout << "1. 道具商店\n2. 皮肤商城\n0. 返回\n";
                int ch = ui->getChoice("选择:", 0, 2);
                if (ch == 0) break;
                if (ch == 1) openItemShop();
                if (ch == 2) shop();
            }
        }
    }

    bool playMode() {
        // 1. 获取界面指针并初始化窗口大小
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        UINPC* nUi = nullptr;
        UIBattle* bUi = nullptr;

        bool isInSecretRoom = false; // 是否在密室中
        int savedMainX = 0, savedMainY = 0;  // 记录在大地图进门时的位置

        if (gui != nullptr) {
            SetWindowPos(GetHWnd(), NULL, 0, 0, 1200, 750, SWP_NOZORDER | SWP_NOMOVE);
            gui->hero = &hero;
            nUi = new GraphicNPC(ui);
            bUi = new GraphicBattle(ui);
        }
        else {
            nUi = new ConsoleNPC(ui);
            bUi = new ConsoleBattle(ui);
        }

        // 2. 统一定义逻辑系统
        BattleSystem battleSys(&hero, bUi, &map);
        NPCSystem npcSys(&hero, nUi);

        hero.resetPos(map.getStartX(), map.getStartY());

        while (true) {
            map.show();

            // 死亡处理
            if (hero.hp <= 0) {
                wstring dMsg = StrToWStr(getDeathTip());
                if (gui) {
                    gui->logMsg = dMsg;
                    gui->showMessage(WStrToStr(dMsg));
                    map.show();
                }
                else {
                    ui->showMessage(WStrToStr(dMsg));
                }

                flushmessage(EX_MOUSE);
                if (gui) {
                    ExMessage mDeath;
                    while (true) {
                        if (peekmessage(&mDeath, EX_MOUSE) && mDeath.message == WM_LBUTTONDOWN) break;
                        Sleep(10);
                    }
                }
                else {
                    system("pause");
                }

                hero.hp = hero.maxHp;
                hero.energy = 0; hero.tempAtk = 0; hero.tempDef = 0;
                if (gui) SetWindowPos(GetHWnd(), NULL, 0, 0, oriW, oriH, SWP_NOZORDER | SWP_NOMOVE);
                delete nUi; delete bUi;
                return false;
            }

            // --- A. 图形界面交互逻辑 ---

            // --- A. 图形界面交互逻辑 ---
            if (gui != nullptr) {
                ExMessage msg;
                while (peekmessage(&msg, EX_MOUSE)) {
                    if (msg.message == WM_LBUTTONDOWN) {
                        // 【核心修复1】：左上角【退出】按钮 (x: 30~130, y: 30~75)
                        if (msg.x >= 30 && msg.x <= 130 && msg.y >= 30 && msg.y <= 75) {
                            hero.bag.resetTemp(); // 清空临时密室道具
                            SetWindowPos(GetHWnd(), NULL, 0, 0, oriW, oriH, SWP_NOZORDER | SWP_NOMOVE);
                            delete nUi; delete bUi;
                            return false;
                        }

                        // 【核心修复2】：右侧面板【背包】按钮 (x: 980~1100, y: 50~95)
                        if (msg.x >= 980 && msg.x <= 1100 && msg.y >= 50 && msg.y <= 95) {
                            openBagInGame(); // 打开游戏内可使用物品背包
                            map.show();      // 关闭背包后立即重绘并刷新当前游戏视窗
                            continue;
                        }

                        int mapX = 150 + (800 - gui->mapWindowW) / 2;
                        int mapY = (750 - gui->mapWindowH) / 2;

                        if (msg.x >= mapX && msg.x < mapX + gui->mapWindowW && msg.y >= mapY && msg.y < mapY + gui->mapWindowH) {
                            int cx = (msg.x - mapX) / gui->gridSize;
                            int cy = (msg.y - mapY) / gui->gridSize;

                            if (abs(cx - hero.x) + abs(cy - hero.y) == 1) {
                                int g = map.getGrid(cx, cy);
                                if (g == 6) continue;

                                // 先更新坐标
                                hero.x = cx; hero.y = cy;

                                // --- 针对不同格子，手动更新日志内容 ---
                                if (g == 1) { // 终点/返回
                                    if (isInSecretRoom) {
                                        isInSecretRoom = false;
                                        map.switchToMain(); // 改为恢复动态主图缓冲区
                                        hero.x = savedMainX; hero.y = savedMainY;
                                        gui->logMsg = L"离开了密室。";
                                    }
                                    else {
                                        ui->showMessage("恭喜通关！"); hero.bag.resetTemp(); saveUserProgress(); Sleep(800);
                                        SetWindowPos(GetHWnd(), NULL, 0, 0, oriW, oriH, SWP_NOZORDER | SWP_NOMOVE);
                                        delete nUi; delete bUi; return true;
                                    }
                                }
                                else if (g >= 7 && g <= 10) { // 陷阱
                                    npcSys.storyTrap();
                                    gui->logMsg = L"哎呀！踩到了隐蔽的陷阱！";
                                }
                                else if (g >= 11 && g <= 30) { // 战斗
                                    gui->logMsg = L"遭遇了凶猛的怪物！";
                                    map.show(); // 战斗前先刷出这一句
                                    battleSys.startBattle(g);
                                    gui->logMsg = L"战斗结束，回到了地牢。";
                                }
                                else if (g >= 31 && g <= 50) { // NPC
                                    gui->logMsg = L"遇到了一位神秘的旅人。";
                                    map.show();
                                    npcSys.trigger(g);
                                    map.setGrid(cx, cy, 2);
                                    gui->logMsg = L"交谈结束，继续前进。";
                                }
                                else if (g >= 51 && g <= 59) { // 密室门
                                    int reqKey = g + 10;
                                    if (hero.bag.hasItem(reqKey)) {
                                        savedMainX = hero.x; savedMainY = hero.y;
                                        isInSecretRoom = true;
                                        map.switchToSecret(g - 50);
                                        hero.resetPos(map.getStartX(), map.getStartY());
                                        gui->logMsg = L"钥匙契合！密室门开启了。";
                                    }
                                    else {
                                        gui->logMsg = L"门锁着，需要钥匙 " + to_wstring(reqKey);
                                    }
                                }
                                else if (g >= 61 && g <= 69) { // 拾取钥匙
                                    hero.bag.add(g);
                                    map.setGrid(cx, cy, 2);
                                    gui->logMsg = L"捡到了钥匙" + to_wstring(g - 60) + L"。";
                                }
                                else if (g >= 71 && g <= 90) { // 拾取药水
                                    hero.bag.add(g);
                                    map.setGrid(cx, cy, 2);
                                    gui->logMsg = L"发现了一瓶药水，已收入背包。";
                                }
                                else if (g == 100) { // 金币
                                    hero.coin += 10;
                                    map.setGrid(cx, cy, 2);
                                    gui->logMsg = L"捡到了 10 枚闪亮的金币。";
                                }
                                else { // 普通草地
                                    gui->logMsg = L"正在探索地牢深处...";
                                }

                                // 动作处理完后，立即手动调用 show 刷新画面
                                map.show();
                            }
                        }
                    }
                }
            }
            // --- B. 控制台模式交互逻辑 ---
            else {
                char key = ui->getMoveKey();
                if (key == 0) { Sleep(15); continue; }
                if (key == 'q') { delete nUi; delete bUi; return false; }
                if (key == 'b') { openBagInGame(); continue; }

                int nx = hero.x, ny = hero.y;
                if (key == 'w') ny--; if (key == 's') ny++; if (key == 'a') nx--; if (key == 'd') nx++;

                int g = map.getGrid(nx, ny);
                if (g == 6) continue;

                // 关键逻辑：控制台进出门
                if (g == 1) {
                    if (isInSecretRoom) {
                        isInSecretRoom = false;
                        map.switchToMain(); // 改为恢复动态主图缓冲区
                        hero.x = savedMainX; hero.y = savedMainY;
                        ui->showMessage("你回到了地牢主层。");
                        system("pause");
                        continue;
                    }
                    else {
                        ui->showMessage("恭喜通关！"); hero.bag.resetTemp(); saveUserProgress(); Sleep(800);
                        delete nUi; delete bUi; return true;
                    }
                }

                if (g >= 51 && g <= 59) {
                    int reqKey = g + 10;
                    if (hero.bag.hasItem(reqKey)) {
                        savedMainX = hero.x; savedMainY = hero.y;
                        isInSecretRoom = true;
                        map.switchToSecret(g - 50); // 改为切换到带有状态保持的密室层
                        hero.resetPos(map.getStartX(), map.getStartY());
                        ui->showMessage("密室的门开启了！");
                    }
                    else {
                        ui->showMessage("门被锁住了，你需要一把钥匙 (ID: " + to_string(reqKey) + ")");
                    }
                    system("pause");
                    continue;
                }

                // 常规移动
                hero.x = nx; hero.y = ny;
                if (g >= 7 && g <= 10) npcSys.storyTrap();
                else if (g == 100) { hero.coin += 10; map.setGrid(nx, ny, 2); }
                else if (g >= 11 && g <= 30) battleSys.startBattle(g);
                else if (g >= 31 && g <= 50) { npcSys.trigger(g); map.setGrid(nx, ny, 2); }
                else if (g >= 61 && g <= 90) { hero.bag.add(g); map.setGrid(nx, ny, 2); }
            }
            Sleep(10);
        }
    }

    // ==============================
// 游戏外背包（仅查看）
// ==============================
    void openBag() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (gui != nullptr)
        {
            const int COL = 7;
            const int ROW = 5;
            const int CELL_W = 125;
            const int CELL_H = 105;
            const int GAP = 16;
            const int START_X = 178;
            const int START_Y = 145;

            wstring tip = L"";
            int tipTimer = 0;

            IMAGE bgBag;
            loadimage(&bgBag, _T("D:\\1-2C++\\diLaoGame\\背包空间.png"), 1200, 750);

            while (true)
            {
                BeginBatchDraw();
                putimage(0, 0, 1200, 750, &bgBag, 0, 0);

                // 返回按钮
                int backX = 20, backY = 20;
                setfillcolor(RGB(60, 60, 60));
                solidrectangle(backX, backY, backX + 100, backY + 35);
                settextcolor(WHITE);
                setfont(22, 0, L"黑体");
                outtextxy(backX + 20, backY + 5, L"返回");

                // 绘制金币
                int goldX = START_X + 0 * (CELL_W + GAP);
                int goldY = START_Y + 0 * (CELL_H + GAP);
                setlinecolor(RGB(150, 150, 150));
                rectangle(goldX, goldY, goldX + CELL_W, goldY + CELL_H);

                IMAGE goldImg;
                loadimage(&goldImg, _T("D:\\1-2C++\\diLaoGame\\金币.png"), CELL_W - 14, CELL_H - 14);
                putimage(goldX + 7, goldY + 7, &goldImg);

                settextcolor(YELLOW);
                setfont(18, 0, L"黑体");
                wstring goldCnt = L"×" + StrToWStr(to_string(hero.coin));
                outtextxy(goldX + CELL_W - 40, goldY + CELL_H - 25, goldCnt.c_str());

                // 【核心修正】实时动态收集真正拥有的物品列表
                vector<int> ownedItems;
                for (int i = 1; i < 100; i++) {
                    if (hero.bag.items[i] > 0) {
                        ownedItems.push_back(i);
                    }
                }

                // 绘制格子
                int slotIndex = 0;
                for (int r = 0; r < ROW; r++)
                {
                    for (int c = 0; c < COL; c++)
                    {
                        if (r == 0 && c == 0) continue; // 跳过金币格子

                        int x = START_X + c * (CELL_W + GAP);
                        int y = START_Y + r * (CELL_H + GAP);
                        setlinecolor(RGB(150, 150, 150));
                        rectangle(x, y, x + CELL_W, y + CELL_H);

                        // 如果该格子里有物品
                        if (slotIndex < ownedItems.size()) {
                            int id = ownedItems[slotIndex];
                            int cnt = hero.bag.items[id];

                            wstring imgPath;
                            bool hasImg = true;

                            if (id >= 61 && id <= 69) imgPath = StrToWStr("D:\\1-2C++\\diLaoGame\\钥匙" + to_string(id - 60) + ".png");
                            else if (id == 91) imgPath = L"D:\\1-2C++\\diLaoGame\\铁剑.png";
                            else if (id == 92) imgPath = L"D:\\1-2C++\\diLaoGame\\钢剑.png";
                            else if (id == 93) imgPath = L"D:\\1-2C++\\diLaoGame\\金剑.png";
                            else if (id >= 71 && id <= 75) imgPath = L"D:\\1-2C++\\diLaoGame\\小型回血药.png";
                            else if (id >= 76 && id <= 80) imgPath = L"D:\\1-2C++\\diLaoGame\\中型回血药.png";
                            else if (id >= 81 && id <= 83) imgPath = L"D:\\1-2C++\\diLaoGame\\攻击强化药.png";
                            else if (id >= 84 && id <= 86) imgPath = L"D:\\1-2C++\\diLaoGame\\防御强化药.png";
                            else if (id >= 87 && id <= 90) imgPath = L"D:\\1-2C++\\diLaoGame\\生命上限药.png";
                            else hasImg = false;

                            if (hasImg) {
                                IMAGE itemImg;
                                loadimage(&itemImg, imgPath.c_str(), CELL_W - 14, CELL_H - 14);
                                putimage(x + 7, y + 7, &itemImg);
                            }

                            settextcolor(YELLOW);
                            setfont(18, 0, L"黑体");
                            wstring cntStr = L"×" + StrToWStr(to_string(cnt));
                            outtextxy(x + CELL_W - 40, y + CELL_H - 25, cntStr.c_str());

                            slotIndex++;
                        }
                    }
                }

                if (tipTimer > 0) {
                    settextcolor(RGB(255, 230, 100));
                    setfont(24, 0, L"黑体");
                    outtextxy(500, 600, tip.c_str());
                    tipTimer--;
                }

                EndBatchDraw();

                if (MouseHit()) {
                    MOUSEMSG m = GetMouseMsg();
                    int mx = m.x, my = m.y;
                    if (m.uMsg == WM_LBUTTONDOWN) {
                        if (mx >= backX && mx <= backX + 100 && my >= backY && my <= backY + 35) {
                            return;
                        }
                        tip = L"地图内才可点击使用此道具";
                        tipTimer = 80;
                    }
                }
                Sleep(10);
            }
        }
        else
        {
            ui->showMenu("背包(游戏外仅查看)");
            ui->showItem(1000, hero.coin);
            bool empty = true;
            for (int i = 0; i < 100; i++) {
                if (hero.bag.items[i] > 0) {
                    empty = false; ui->showItem(i, hero.bag.items[i]);
                }
            }
            if (empty) ui->showMessage("背包空空如也");
            ui->showMessage("提示：仅游戏内可使用道具");
            ui->getChoice("0返回:", 0, 0);
        }
    }


    // ==============================
// 游戏内背包（可使用道具）- 最终对齐版
// ==============================
    void openBagInGame() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (gui != nullptr)
        {
            const int COL = 7;
            const int ROW = 5;
            const int CELL_W = 125;
            const int CELL_H = 105;
            const int GAP = 16;
            const int START_X = 178;
            const int START_Y = 130;

            wstring tip = L"";
            int tipTimer = 0;

            IMAGE bgBag;
            loadimage(&bgBag, _T("D:\\1-2C++\\diLaoGame\\背包空间.png"), 1200, 750);

            while (true)
            {
                BeginBatchDraw();
                putimage(0, 0, 1200, 750, &bgBag, 0, 0);

                int backX = 20, backY = 20;
                setfillcolor(RGB(60, 60, 60));
                solidrectangle(backX, backY, backX + 100, backY + 35);
                settextcolor(WHITE);
                setfont(22, 0, L"黑体");
                outtextxy(backX + 20, backY + 5, L"返回");

                int goldX = START_X + 0 * (CELL_W + GAP);
                int goldY = START_Y + 0 * (CELL_H + GAP);
                setlinecolor(RGB(150, 150, 150));
                rectangle(goldX, goldY, goldX + CELL_W, goldY + CELL_H);

                IMAGE goldImg;
                loadimage(&goldImg, _T("D:\\1-2C++\\diLaoGame\\金币.png"), CELL_W - 14, CELL_H - 14);
                putimage(goldX + 7, goldY + 7, &goldImg);

                settextcolor(YELLOW);
                setfont(18, 0, L"黑体");
                wstring goldCnt = L"×" + StrToWStr(to_string(hero.coin));
                outtextxy(goldX + CELL_W - 40, goldY + CELL_H - 25, goldCnt.c_str());

                // 【核心修正】实时动态收集真正拥有的物品列表
                vector<int> ownedItems;
                for (int i = 1; i < 100; i++) {
                    if (hero.bag.items[i] > 0) {
                        ownedItems.push_back(i);
                    }
                }

                int slotIndex = 0;
                for (int r = 0; r < ROW; r++)
                {
                    for (int c = 0; c < COL; c++)
                    {
                        if (r == 0 && c == 0) continue;

                        int x = START_X + c * (CELL_W + GAP);
                        int y = START_Y + r * (CELL_H + GAP);
                        setlinecolor(RGB(150, 150, 150));
                        rectangle(x, y, x + CELL_W, y + CELL_H);

                        if (slotIndex < ownedItems.size()) {
                            int id = ownedItems[slotIndex];
                            int cnt = hero.bag.items[id];

                            wstring imgPath;
                            bool hasImg = true;

                            if (id >= 61 && id <= 69) imgPath = StrToWStr("D:\\1-2C++\\diLaoGame\\钥匙" + to_string(id - 60) + ".png");
                            else if (id == 91) imgPath = L"D:\\1-2C++\\diLaoGame\\铁剑.png";
                            else if (id == 92) imgPath = L"D:\\1-2C++\\diLaoGame\\钢剑.png";
                            else if (id == 93) imgPath = L"D:\\1-2C++\\diLaoGame\\金剑.png";
                            else if (id >= 71 && id <= 75) imgPath = L"D:\\1-2C++\\diLaoGame\\小型回血药.png";
                            else if (id >= 76 && id <= 80) imgPath = L"D:\\1-2C++\\diLaoGame\\中型回血药.png";
                            else if (id >= 81 && id <= 83) imgPath = L"D:\\1-2C++\\diLaoGame\\攻击强化药.png";
                            else if (id >= 84 && id <= 86) imgPath = L"D:\\1-2C++\\diLaoGame\\防御强化药.png";
                            else if (id >= 87 && id <= 90) imgPath = L"D:\\1-2C++\\diLaoGame\\生命上限药.png";
                            else hasImg = false;

                            if (hasImg) {
                                IMAGE itemImg;
                                loadimage(&itemImg, imgPath.c_str(), CELL_W - 14, CELL_H - 14);
                                putimage(x + 7, y + 7, &itemImg);
                            }

                            settextcolor(YELLOW);
                            setfont(18, 0, L"黑体");
                            wstring cntStr = L"×" + StrToWStr(to_string(cnt));
                            outtextxy(x + CELL_W - 40, y + CELL_H - 25, cntStr.c_str());

                            slotIndex++;
                        }
                    }
                }

                if (tipTimer > 0) {
                    settextcolor(RGB(255, 230, 100));
                    setfont(24, 0, L"黑体");
                    outtextxy(500, 600, tip.c_str());
                    tipTimer--;
                }

                EndBatchDraw();

                if (MouseHit()) {
                    MOUSEMSG m = GetMouseMsg();
                    int mx = m.x, my = m.y;
                    if (m.uMsg == WM_LBUTTONDOWN) {
                        if (mx >= backX && mx <= backX + 100 && my >= backY && my <= backY + 35) {
                            return;
                        }

                        // 【核心修正】判定鼠标是否落在了网格区域
                        if (mx >= START_X && my >= START_Y) {
                            int c = (mx - START_X) / (CELL_W + GAP);
                            int r = (my - START_Y) / (CELL_H + GAP);

                            // 获取在单个格子里的局部偏移，避免点在 GAP 缝隙里也触发
                            int offsetX = (mx - START_X) % (CELL_W + GAP);
                            int offsetY = (my - START_Y) % (CELL_H + GAP);

                            if (c >= 0 && c < COL && r >= 0 && r < ROW && offsetX <= CELL_W && offsetY <= CELL_H) {
                                if (r == 0 && c == 0) {
                                    tip = L"金币无法使用";
                                    tipTimer = 60;
                                }
                                else {
                                    int clickedSlot = r * COL + c - 1; // 减去金币位

                                    // 根据被点击的槽位，去 ownedItems 里查找对应的真实物品 ID
                                    if (clickedSlot < ownedItems.size()) {
                                        int itemId = ownedItems[clickedSlot];

                                        if (hero.bag.useItemById(itemId, &hero)) {
                                            tip = L"使用成功！";
                                        }
                                        else {
                                            tip = L"无法使用！";
                                        }
                                        tipTimer = 80;
                                    }
                                    else {
                                        tip = L"空道具栏";
                                        tipTimer = 60;
                                    }
                                }
                            }
                        }
                    }
                }
                Sleep(10);
            }
        }
        else
        {
            ui->showMenu("背包(游戏内可使用)");
            ui->showItem(1000, hero.coin);
            vector<int> valid;
            for (int i = 0; i < 100; i++) if (hero.bag.items[i] > 0) valid.push_back(i);
            if (valid.empty()) { ui->showMessage("无道具"); system("pause"); return; }
            for (int i = 0; i < valid.size(); i++) {
                cout << i + 1 << ". "; ui->showItem(valid[i], hero.bag.items[valid[i]]);
            }
            int c = ui->getChoice("使用(0返回):", 0, valid.size());
            if (c == 0) return;
            int id = valid[c - 1];
            if (hero.bag.useItemById(id, &hero)) {
                ui->showMessage("使用成功！");
            }
            else {
                ui->showMessage("无法使用！");
            }
            system("pause");
        }
    }
    // ==============================
// 图形版 - 难度 + 关卡选择界面
// ==============================
    void openLevelSelectUI() {
        GraphicUI* gui = dynamic_cast<GraphicUI*>(ui);
        if (!gui) return;

        UserData* d = getCurrentUser();
        if (!d) return;

        IMAGE bg;
        loadimage(&bg, _T("D:\\1-2C++\\diLaoGame\\主页背景图.png"), 1200, 750);

        const int screenW = 1200;
        const int screenH = 750;
        const int centerX = 600;

        // 按钮尺寸
        const int diffW = 340;
        const int diffH = 65;
        const int lvW = 150;
        const int lvH = 50;

        // 6行布局
        const int y1 = 110;  // 简单
        const int y2 = 180;  // 关卡1 2 3
        const int y3 = 270;  // 普通
        const int y4 = 340;  // 关卡1 2 3
        const int y5 = 430;  // 困难
        const int y6 = 500;  // 关卡1 2 3
        const int yBack = 620;

        wstring tip = L"";
        int tipTimer = 0;

        while (true) {
            BeginBatchDraw();
            putimage(0, 0, 1200, 750, &bg, 0, 0);

            // 标题
            setbkmode(TRANSPARENT);
            settextcolor(WHITE);
            setfont(32, 0, _T("黑体"));
            outtextxy(centerX - textwidth(_T("选择关卡")) / 2, 30, _T("选择关卡"));

            // ==================================
            // 第1行：简单
            // ==================================
            int diff1X = centerX - diffW / 2;
            setfillcolor(RGB(80, 140, 80));
            solidrectangle(diff1X, y1, diff1X + diffW, y1 + diffH);
            settextcolor(WHITE);
            setfont(28, 0, _T("黑体"));
            outtextxy(centerX - textwidth(_T("简单")) / 2, y1 + 12, _T("简单"));

            // 第2行：简单 - 关卡1 2 3
            int gap = 85;
            int lv11X = centerX - lvW - gap;
            int lv12X = centerX - lvW / 2;
            int lv13X = centerX + gap;

            // 关卡1 永远解锁
            setfillcolor(RGB(70, 130, 180));
            solidrectangle(lv11X, y2, lv11X + lvW, y2 + lvH);
            outtextxy(lv11X + 40, y2 + 10, _T("第1关"));

            // 关卡2
            if (d->level[0][0]) {
                setfillcolor(RGB(70, 130, 180));
            }
            else {
                setfillcolor(RGB(80, 80, 80));
            }
            solidrectangle(lv12X, y2, lv12X + lvW, y2 + lvH);
            outtextxy(lv12X + 40, y2 + 10, _T("第2关"));

            // 关卡3
            if (d->level[0][1]) {
                setfillcolor(RGB(70, 130, 180));
            }
            else {
                setfillcolor(RGB(80, 80, 80));
            }
            solidrectangle(lv13X, y2, lv13X + lvW, y2 + lvH);
            outtextxy(lv13X + 40, y2 + 10, _T("第3关"));

            // ==================================
            // 第3行：普通
            // ==================================
            int diff2X = centerX - diffW / 2;
            setfillcolor(RGB(180, 140, 60));
            solidrectangle(diff2X, y3, diff2X + diffW, y3 + diffH);
            settextcolor(WHITE);
            outtextxy(centerX - textwidth(_T("普通")) / 2, y3 + 12, _T("普通"));

            // 第4行：普通 - 关卡1 2 3
            int lv21X = centerX - lvW - gap;
            int lv22X = centerX - lvW / 2;
            int lv23X = centerX + gap;

            setfillcolor(RGB(70, 130, 180));
            solidrectangle(lv21X, y4, lv21X + lvW, y4 + lvH);
            outtextxy(lv21X + 40, y4 + 10, _T("第1关"));

            if (d->level[1][0])
                setfillcolor(RGB(70, 130, 180));
            else
                setfillcolor(RGB(80, 80, 80));
            solidrectangle(lv22X, y4, lv22X + lvW, y4 + lvH);
            outtextxy(lv22X + 40, y4 + 10, _T("第2关"));

            if (d->level[1][1])
                setfillcolor(RGB(70, 130, 180));
            else
                setfillcolor(RGB(80, 80, 80));
            solidrectangle(lv23X, y4, lv23X + lvW, y4 + lvH);
            outtextxy(lv23X + 40, y4 + 10, _T("第3关"));

            // ==================================
            // 第5行：困难
            // ==================================
            int diff3X = centerX - diffW / 2;
            setfillcolor(RGB(160, 70, 70));
            solidrectangle(diff3X, y5, diff3X + diffW, y5 + diffH);
            settextcolor(WHITE);
            outtextxy(centerX - textwidth(_T("困难")) / 2, y5 + 12, _T("困难"));

            // 第6行：困难 - 关卡1 2 3
            int lv31X = centerX - lvW - gap;
            int lv32X = centerX - lvW / 2;
            int lv33X = centerX + gap;

            setfillcolor(RGB(70, 130, 180));
            solidrectangle(lv31X, y6, lv31X + lvW, y6 + lvH);
            outtextxy(lv31X + 40, y6 + 10, _T("第1关"));

            if (d->level[2][0])
                setfillcolor(RGB(70, 130, 180));
            else
                setfillcolor(RGB(80, 80, 80));
            solidrectangle(lv32X, y6, lv32X + lvW, y6 + lvH);
            outtextxy(lv32X + 40, y6 + 10, _T("第2关"));

            if (d->level[2][1])
                setfillcolor(RGB(70, 130, 180));
            else
                setfillcolor(RGB(80, 80, 80));
            solidrectangle(lv33X, y6, lv33X + lvW, y6 + lvH);
            outtextxy(lv33X + 35, y6 + 8, _T("第3关"));

            // ==================================
            // 返回按钮
            // ==================================
            setfillcolor(RGB(70, 70, 70));
            solidrectangle(centerX - 80, yBack, centerX + 80, yBack + 50);
            settextcolor(WHITE);
            setfont(26, 0, _T("黑体"));
            outtextxy(centerX - 35, yBack + 10, _T("返回"));

            // 提示
            if (tipTimer > 0) {
                settextcolor(YELLOW);
                setfont(26, 0, _T("黑体"));
                outtextxy(centerX - textwidth(tip.c_str()) / 2, 570, tip.c_str());
                tipTimer--;
            }

            EndBatchDraw();

            // ==============================
            // 鼠标点击拦截与结果判定
            // ==============================
            if (MouseHit()) {
                MOUSEMSG m = GetMouseMsg();
                if (m.uMsg == WM_LBUTTONDOWN) {
                    int mx = m.x;
                    int my = m.y;

                    auto inRect = [&](int x, int y, int w, int h) {
                        return mx >= x && mx <= x + w && my >= y && my <= y + h;
                        };

                    // 返回按钮
                    if (inRect(centerX - 80, yBack, 160, 50)) {
                        return;
                    }

                    // 核心闭包：处理点击进入关卡及通关更新逻辑
                    auto tryPlayLevel = [&](int diff, int lv, int xCoord, int yCoord) {
                        if (inRect(xCoord, yCoord, lvW, lvH)) {
                            // 判定是否已解锁
                            if (lv == 1 || d->level[diff - 1][lv - 2]) {
                                map.loadMap(diff, lv);
                                bool win = playMode();
                                // 【核心修复】：如果游戏返回通关并且尚未被标注，就开启解锁并落盘
                                if (win && !d->level[diff - 1][lv - 1]) {
                                    d->level[diff - 1][lv - 1] = true;
                                    saveUserProgress(); // 写入 users.txt
                                    tip = L"恭喜通关！下一关已解锁。";
                                }
                                else if (win) {
                                    tip = L"通关成功！";
                                }
                                else {
                                    tip = L"已退出关卡，进度未保存。";
                                }
                            }
                            else {
                                tip = L"请先通关前置关卡";
                            }
                            tipTimer = 60;
                            // 强行恢复关卡界面所需的窗口状态
                            SetWindowPos(GetHWnd(), NULL, 0, 0, 1200, 750, SWP_NOZORDER | SWP_NOMOVE);
                        }
                        };

                    // 映射点击区域
                    tryPlayLevel(1, 1, lv11X, y2);
                    tryPlayLevel(1, 2, lv12X, y2);
                    tryPlayLevel(1, 3, lv13X, y2);

                    tryPlayLevel(2, 1, lv21X, y4);
                    tryPlayLevel(2, 2, lv22X, y4);
                    tryPlayLevel(2, 3, lv23X, y4);

                    tryPlayLevel(3, 1, lv31X, y6);
                    tryPlayLevel(3, 2, lv32X, y6);
                    tryPlayLevel(3, 3, lv33X, y6);
                }
            }
            Sleep(10);
        }
    }


};

void NPCSystem::trigger(int npcId) {
    // 尝试转换 UI 指针为图形版
    GraphicNPC* gNpc = dynamic_cast<GraphicNPC*>(ui);

    if (gNpc) {
        int mockItemId = 0;
        if (npcId == 31)      mockItemId = 71;
        else if (npcId == 32) mockItemId = 76;
        else if (npcId == 33) mockItemId = 61;
        else if (npcId == 36) mockItemId = 84;
        else if (npcId == 37) mockItemId = 87;
        gNpc->setNpcAndItem(npcId, mockItemId);
    }

    switch (npcId) {
    case 31:
        hero->bag.add(71);
        if (gNpc) gNpc->showInteraction("老者：此间秘境妖兽横行，老夫行迹多年，留一瓶丹药予你傍身。", "获得【小型回血药】");
        else storyOldMan();
        break;
    case 32:
        hero->bag.add(76);
        if (gNpc) gNpc->showInteraction("负伤勇者：我已力竭难再前行，这瓶疗伤圣药，便托付于你继续征程。", "获得【中型回血药】");
        else storyInjuredHero();
        break;
    case 33: {
        int keyId = 61 + rand() % 9;
        hero->bag.add(keyId);
        if (gNpc) gNpc->showInteraction("落魄骑士：多谢少侠出手相救，无以为报，赠你一枚秘境古钥。", "获得【秘境钥匙】");
        else storyKnight();
        break;
    }
    case 34:
        hero->atk += 2;
        if (gNpc) gNpc->showInteraction("铸器匠人：我观你骨骼不凡，且替你淬炼兵刃，精进杀伐之力。", "永久攻击力 +2");
        else storyBlacksmith();
        break;
    case 35:
        hero->hp = hero->maxHp;
        hero->energy = hero->maxEnergy;
        if (gNpc) gNpc->showInteraction("隐世医者：红尘奔波皆为劳形，且静心片刻，我为你抚平周身伤势。", "生命值与能量已完全恢复");
        else storyPhysician();
        break;
    case 36:
        hero->bag.add(84);
        if (gNpc) gNpc->showInteraction("秘境守将：长年镇守此地，深谙护身道法，赠你灵药强固体魄。", "获得【防御强化药】");
        else storyGuard();
        break;
    case 37:
        hero->bag.add(87);
        if (gNpc) gNpc->showInteraction("山野贤者：吸纳天地灵气，可拓宽肉身根骨，让你体魄更胜从前。", "获得【生命上限药】");
        else storySage();
        break;
    default:
        if (gNpc) gNpc->showInteraction("路人：前路凶险迷雾重重，愿君步步安然。", "祝你好运！");
        else ui->showDialog("路人：前路凶险迷雾重重，愿君步步安然。");
        break;
    }
}

// ==============================
// 主函数
// ==============================
int main() {
    srand(time(0));

    cout << "======================================" << endl;
    cout << "          请选择游戏展示方式" << endl;
    cout << "======================================" << endl;
    cout << "1. 控制台模式（文字冒险）" << endl;
    cout << "2. 图形界面模式" << endl;
    cout << "======================================" << endl;

    int uiChoice;
    while (true) {
        cout << "请输入选择(1-2)：";
        cin >> uiChoice;
        if (uiChoice == 1 || uiChoice == 2) break;
        cout << "输入无效，请重新输入！" << endl;
    }

    // 根据选择创建对应界面
    BaseUI* ui = nullptr;
    if (uiChoice == 1) {
        ui = new ConsoleUI();
    }
    else {
        ui = new GraphicUI();
    }

    // 传入选择好的界面启动游戏
    Menu menu(ui);
    menu.run();

    ui->showMessage("游戏已保存，再见！");
    delete ui;  // 释放内存
    return 0;
}