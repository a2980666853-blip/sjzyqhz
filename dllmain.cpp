#include<Windows.h>
#include<iostream>
#include"CppSDK/SDK.hpp"
using namespace SDK;
static HWND hWnd = FindWindowA("UnrealWindow", NULL);
HMODULE Base = nullptr;
DWORD64 VTable = 0;
DWORD64 GName = 0;
DWORD64 GWorld = 0;
void* (*OPostRender)(void* View, UCanvas* Canvas); // 原函数指针
DWORD64 ReadLong(const DWORD64 address)
{
    DWORD64 value = -1;
    __try
    {
        value = *(DWORD64*)address;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        value = -1;
    }
    return value;
}
bool WriteLong(const DWORD64 address, DWORD64 value)
{
    __try
    {
        *(long long*)address = value;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        // 写入失败，不做任何处理
        return false;
    }
}
namespace LCGUI
{
    // 移除extern关键字，添加实际定义
    UCanvas* Canvas = nullptr;
    FVector2D MenuPos = FVector2D{ 0.0f, 0.0f };
    FVector2D MenuSize = FVector2D{ 520.0f, 250.0f };
    FVector2D dragPos = FVector2D{ 0.0f, 0.0f };
    bool isDraw = false, isFewer = false, isDragging = false;

    namespace Input
    {
        // 移除extern关键字，添加实际定义
        bool mouseDownAlready[256] = { false };
        bool keysDownAlready[256] = { false };

        inline bool IsMouseClicked(int button, int element_id, bool repeat)
        {
            if (GetAsyncKeyState(button) & 0x8000)
            {
                if (!mouseDownAlready[element_id])
                {
                    mouseDownAlready[element_id] = true;
                    return true;
                }
                if (repeat)
                    return true;
            }
            else
            {
                mouseDownAlready[element_id] = false;
            }
            return false;
        }

        inline bool IsKeyPressed(int key, bool repeat)
        {
            if (GetAsyncKeyState(key) & 0x8000)
            {
                if (!keysDownAlready[key])
                {
                    keysDownAlready[key] = true;
                    return true;
                }
                if (repeat)
                    return true;
            }
            else
            {
                keysDownAlready[key] = false;
            }
            return false;
        }

        inline bool IsAnyMouseDown()
        {
            if (IsMouseClicked(VK_LBUTTON, 0, false)) return true;
            if (IsMouseClicked(VK_RBUTTON, 0, false)) return true;
            if (IsMouseClicked(VK_MBUTTON, 0, false)) return true;
            if (IsMouseClicked(VK_XBUTTON1, 0, false)) return true;
            if (IsMouseClicked(VK_XBUTTON2, 0, false)) return true;

            return false;
        }
    }

    inline void InitCanvas(UCanvas* Canvas)
    {
        LCGUI::Canvas = Canvas;
    }

    inline void DrawLine(FVector2D pos1, FVector2D pos2, float thickness, FLinearColor color)
    {
        Canvas->K2_DrawLine(pos1, pos2, thickness, color);
    }
    inline void DrawBox(FVector2D pos, FVector2D size, float thickness, FLinearColor color)
    {
        Canvas->K2_DrawBox(pos, size, thickness, color);
    }
    inline void DrawRect(FVector2D pos, FVector2D size, FLinearColor color)
    {
        Canvas->K2_DrawLine(FVector2D{ pos.X, pos.Y }, FVector2D{ pos.X + size.X, pos.Y }, 1.0f, color); // 上边线
        Canvas->K2_DrawLine(FVector2D{ pos.X, pos.Y }, FVector2D{ pos.X, pos.Y + size.Y }, 1.0f, color); // 左边线
        Canvas->K2_DrawLine(FVector2D{ pos.X, pos.Y + size.Y }, FVector2D{ pos.X + size.X, pos.Y + size.Y }, 1.0f, color); // 下边线
        Canvas->K2_DrawLine(FVector2D{ pos.X + size.X, pos.Y }, FVector2D{ pos.X + size.X, pos.Y + size.Y }, 1.0f, color); // 右边线
    }
    inline void DrawFillRect(FVector2D pos, FVector2D size, FLinearColor color)
    {
        for (float i = 0; i < size.Y; i++)
        {
            Canvas->K2_DrawLine(FVector2D{ pos.X, pos.Y + i }, FVector2D{ pos.X + size.X, pos.Y + i }, 1.0f, color);
        }
    }
    inline void DrawFillCircle(FVector2D pos, float r, FLinearColor color)
    {
        float smooth = 0.07f;
        double PI = 3.14159265359;
        int size = (int)(2.0f * PI / smooth) + 1;
        float angle = 0.0f;
        int i = 0;
        for (; angle < 2 * PI; angle += smooth, i++) Canvas->K2_DrawLine(FVector2D{ pos.X, pos.Y }, FVector2D{ pos.X + cosf(angle) * r, pos.Y + sinf(angle) * r }, 1.0f, color);
    }
    inline void DrawCircle(FVector2D pos, int radius, int numSides, FLinearColor Color)
    {
        float PI = 3.1415927f;
        float Step = PI * 2.0 / numSides;
        int Count = 0;
        FVector2D V[128];
        for (float a = 0; a < PI * 2.0; a += Step) {
            float X1 = radius * cos(a) + pos.X;
            float Y1 = radius * sin(a) + pos.Y;
            float X2 = radius * cos(a + Step) + pos.X;
            float Y2 = radius * sin(a + Step) + pos.Y;
            V[Count].X = X1;
            V[Count].Y = Y1;
            V[Count + 1].X = X2;
            V[Count + 1].Y = Y2;
            //Canvas->K2_DrawLine(FVector2D{ pos.X, pos.Y }, FVector2D{ X2, Y2 }, 1.0f, Color); // 从中心点向四周均匀扩散分布的线条
            Canvas->K2_DrawLine(FVector2D{ V[Count].X, V[Count].Y }, FVector2D{ X2, Y2 }, 1.0f, Color); // 画圆
        }
    }
    inline void DrawTexts(const wchar_t* text, FVector2D pos, float fontSize)
    {
        // 设置字体缩放比例
        FVector2D scale = { fontSize / 16.0f, fontSize / 16.0f };
        Canvas->K2_DrawText(UEngine::GetEngine()->MediumFont, FString { text }, pos, scale, FLinearColor(1, 1, 1, 1), 1.0f, FLinearColor(0, 0, 0, 1), scale, true, true, true, FLinearColor(0, 0, 0, 1));
    }

    //【按钮】返回 true 表示按钮被点击
    inline bool DrawButton(const wchar_t* text, FVector2D pos, FVector2D size)
    {
        if (!isDraw || isFewer)
            return false;

        // 计算按钮背景
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(GetForegroundWindow(), &p);
        FVector2D cursorPos{ static_cast<float>(p.x), static_cast<float>(p.y) };

        bool isHovered = (cursorPos.X > pos.X &&
            cursorPos.X < pos.X + size.X &&
            cursorPos.Y > pos.Y &&
            cursorPos.Y < pos.Y + size.Y);
        FLinearColor btnColor = isHovered ? FLinearColor(0.3f, 0.3f, 0.3f, 1.0f)
            : FLinearColor(0.2f, 0.2f, 0.2f, 1.0f);
        // 绘制按钮背景（含边框）
        LCGUI::DrawFillRect(pos, size, btnColor);

        // 动态计算字号
        int textLength = (int)wcslen(text);
        float margin = 10.0f; // 按钮左右留出的边距
        float avgCharWidthFactor = 0.6f; // 每个字符大约宽度占字号的比例
        // 根据按钮宽度和文字长度计算一个合适的字号
        float dynamicFontSize = (size.X - margin * 2) / (textLength * avgCharWidthFactor);
        // 可以设置一个上限（例如 20）避免字号过大
        if (dynamicFontSize > 20.0f)
            dynamicFontSize = 20.0f;

        // 根据计算的字号估算文本宽度
        float textWidth = dynamicFontSize * textLength * avgCharWidthFactor;
        // 假设文本高度大约等于字号
        float textHeight = dynamicFontSize;

        // 计算文本绘制位置，使其水平、垂直居中
        float textPosX = pos.X + (size.X - textWidth / 2) / 2.0f;
        float textPosY = pos.Y + (size.Y - textHeight / 2) / 2.0f;
        FVector2D textPos = { textPosX, textPosY };

        // 绘制文本
        DrawTexts(text, textPos, dynamicFontSize);

        // 使用唯一的元素ID（此处为 10）检测点击
        if (isHovered && Input::IsMouseClicked(VK_LBUTTON, 10, false))
        {
            return true;
        }
        return false;
    }

    //【复选框】checked 为引用，内部切换选中状态
    inline bool DrawCheckBox(const wchar_t* label, FVector2D pos, FVector2D size, bool& checked)
    {
        if (!isDraw || isFewer)
            return false;

        // 绘制复选框边框
        DrawRect(pos, size, FLinearColor(1, 1, 1, 1));
        if (checked)
        {
            // 填充表示选中（内边距 2 像素）
            DrawFillRect(FVector2D{ pos.X + 2, pos.Y + 2 },
                FVector2D{ size.X - 4, size.Y - 4 },
                FLinearColor(0, 1, 0, 1));
        }
        // 绘制标签，放置在复选框右侧
        FVector2D labelPos = { pos.X + size.X + 5, pos.Y };
        DrawTexts(label, labelPos, 20.0f);

        POINT p;
        GetCursorPos(&p);
        ScreenToClient(GetForegroundWindow(), &p);
        FVector2D cursorPos{ static_cast<float>(p.x), static_cast<float>(p.y) };

        bool isHovered = (cursorPos.X > pos.X &&
            cursorPos.X < pos.X + size.X &&
            cursorPos.Y > pos.Y &&
            cursorPos.Y < pos.Y + size.Y);
        if (isHovered && Input::IsMouseClicked(VK_LBUTTON, 11, false))
        {
            checked = !checked;
            return true;
        }
        return false;
    }

    //【单选按钮】单选按钮本身只返回是否被点击，分组逻辑需要在外部处理
    inline bool DrawRadioButton(const wchar_t* label, FVector2D pos, float radius, bool selected)
    {
        if (!isDraw || isFewer)
            return false;

        FVector2D size = { radius * 2, radius * 2 };
        DrawRect(pos, size, FLinearColor(1, 1, 1, 1));
        if (selected)
        {
            DrawFillRect(FVector2D{ pos.X + 2, pos.Y + 2 },
                FVector2D{ size.X - 4, size.Y - 4 },
                FLinearColor(0, 1, 0, 1));
        }
        FVector2D labelPos = { pos.X + size.X + 5, pos.Y };
        DrawTexts(label, labelPos, 16.0f);

        POINT p;
        GetCursorPos(&p);
        ScreenToClient(GetForegroundWindow(), &p);
        FVector2D cursorPos{ static_cast<float>(p.x), static_cast<float>(p.y) };

        bool isHovered = (cursorPos.X > pos.X &&
            cursorPos.X < pos.X + size.X &&
            cursorPos.Y > pos.Y &&
            cursorPos.Y < pos.Y + size.Y);
        if (isHovered && Input::IsMouseClicked(VK_LBUTTON, 12, false))
        {
            return true;
        }
        return false;
    }

    //【选项卡】绘制一系列选项卡，返回新的选中索引
    inline int DrawTabs(const wchar_t** tabNames, int tabCount, FVector2D pos, FVector2D tabSize, int selectedTab)
    {
        if (!isDraw || isFewer)
            return false;

        int newSelected = selectedTab;
        for (int i = 0; i < tabCount; i++)
        {
            FVector2D tabPos = { pos.X + i * (tabSize.X + 5), pos.Y };
            bool isSelected = (i == selectedTab);
            FLinearColor tabColor = isSelected ? FLinearColor(0.2f, 0.3f, 0.8f, 1.0f)
                : FLinearColor(0.1f, 0.1f, 0.1f, 1.0f);
            DrawFillRect(tabPos, tabSize, tabColor);
            FVector2D textPos = { tabPos.X + tabSize.X / 2 - 30, tabPos.Y + tabSize.Y / 2 - 8 };
            DrawTexts(tabNames[i], textPos, 16.0f);

            POINT p;
            GetCursorPos(&p);
            ScreenToClient(GetForegroundWindow(), &p);
            FVector2D cursorPos{ static_cast<float>(p.x), static_cast<float>(p.y) };

            bool isHovered = (cursorPos.X > tabPos.X &&
                cursorPos.X < tabPos.X + tabSize.X &&
                cursorPos.Y > tabPos.Y &&
                cursorPos.Y < tabPos.Y + tabSize.Y);
            // 使用唯一元素ID（20 + i）检测每个选项卡的点击
            if (isHovered && Input::IsMouseClicked(VK_LBUTTON, 20 + i, false))
            {
                newSelected = i;
            }
        }
        return newSelected;
    }

    inline bool DrawMenu(const wchar_t* name, FVector2D* menuPos, FVector2D size, HWND hWnd)
    {
        if (!isDraw)
            return false;

        POINT p;
        GetCursorPos(&p);
        ScreenToClient(GetForegroundWindow(), &p);
        FVector2D cursorPos{ static_cast<float>(p.x), static_cast<float>(p.y) };
        //Printf("menuPos: %.2f, %.2f\n", menuPos->X, menuPos->Y);
        // 判断鼠标是否在菜单区域内
        bool isHovered = (cursorPos.X > menuPos->X && // 鼠标坐标大于菜单左边缘
            cursorPos.X < menuPos->X + size.X && // 鼠标坐标小于菜单右边缘
            cursorPos.Y > menuPos->Y && // 鼠标坐标大于菜单上边缘
            cursorPos.Y < menuPos->Y + 25); // 鼠标坐标小于菜单标题栏

        // 仅在未开始拖动时，且鼠标点击发生在菜单区域内时启动拖动（只触发一次）
        if (!isDragging && isHovered && Input::IsKeyPressed(VK_LBUTTON, false))
        {
            isDragging = true;
            dragPos = FVector2D{ cursorPos.X - menuPos->X, cursorPos.Y - menuPos->Y };
        }

        // 如果已经处于拖动状态，则只要左键持续按下就更新位置
        if (isDragging)
        {
            if (Input::IsKeyPressed(VK_LBUTTON, true)) // 持续检测左键是否按下
            {
                //Printf("menuPos1: %.2f, %.2f\n", menuPos->X, menuPos->Y);
                menuPos->X = cursorPos.X - dragPos.X;
                menuPos->Y = cursorPos.Y - dragPos.Y;
                //Printf("menuPos2: %.2f, %.2f\n", menuPos->X, menuPos->Y);
            }
            else
            {
                isDragging = false; // 左键松开，停止拖动
            }
        }

        RECT clientRect;
        GetClientRect(hWnd, &clientRect);
        // 注意：GetClientRect返回的区域通常以(0,0)为左上角，所以clientRect.left和clientRect.top一般为0
        if (menuPos->X < clientRect.left) // 限制菜单左边缘
            menuPos->X = clientRect.left;
        if (menuPos->Y < clientRect.top) // 限制菜单上边缘
            menuPos->Y = clientRect.top;
        if (menuPos->X + size.X > clientRect.right) // 限制菜单右边缘
            menuPos->X = clientRect.right - size.X;
        if (isFewer) // 限制菜单下边缘
        {
            if (menuPos->Y + 25.0f > clientRect.bottom) menuPos->Y = clientRect.bottom - 25.0f;
        }
        else
            if (menuPos->Y + size.Y > clientRect.bottom) menuPos->Y = clientRect.bottom - size.Y;

        // 绘制菜单
        if (!isFewer) // 菜单是否收起
            DrawFillRect(*menuPos, size, FLinearColor(0.1f, 0.1f, 0.1f, 1.0f)); // 绘制菜单背景
        DrawFillRect(FVector2D{ menuPos->X, menuPos->Y }, FVector2D{ size.X, 25 }, FLinearColor(0.2f, 0.3f, 0.8f, 1.0f)); // 绘制标题栏
        DrawTexts(name, FVector2D{ menuPos->X + size.X / 2 - 30, menuPos->Y + 10 }, 16.0f); // 绘制标题

        // 绘制复选框边框
        FVector2D pos2 = (*menuPos + FVector2D{ size.X - 24.0f, 3.0f });
        DrawFillRect(pos2, FVector2D{ 19.0f, 19.0f }, FLinearColor(0.8f, 0.8f, 0.8f, 1.0f)); // 白底
        if (isFewer)
        {
            // 填充表示选中（内边距 2 像素）
            DrawFillRect(FVector2D{ pos2.X + 2, pos2.Y + 2 },
                FVector2D{ 15.0f, 15.0f }, FLinearColor(0.5f, 0.5f, 0.5f, 1.0f));
        }
        else
        {
            // 未填充时显示图标倒三角▽▼
            DrawTexts(L"▼", FVector2D{ pos2.X + 9.5f, pos2.Y + 9.5f }, 16.0f);
        }
        isHovered = (cursorPos.X > pos2.X &&
            cursorPos.X < pos2.X + 19.0f &&
            cursorPos.Y > pos2.Y &&
            cursorPos.Y < pos2.Y + 19.0f);
        if (isHovered && Input::IsMouseClicked(VK_LBUTTON, 11, false))
        {
            isFewer = !isFewer;
        }

        return true;
    }
}
bool isKunkunDraw = false;
bool isKunkunAim = false;
static void LCGUIDrawMenu()
{
    LCGUI::DrawMenu(L"UEngineHook Menu --LCGUI", &LCGUI::MenuPos, LCGUI::MenuSize, hWnd); // 绘制菜单
    LCGUI::DrawCheckBox(L"绘制总开关", LCGUI::MenuPos + FVector2D{ 20.0f, 50.0f }, FVector2D{ 50.0f, 50.0f }, isKunkunDraw); // 绘制复选框
    LCGUI::DrawCheckBox(L"自瞄总开关", LCGUI::MenuPos + FVector2D{ 100.0f, 50.0f }, FVector2D{ 50.0f, 50.0f }, isKunkunAim); // 绘制复选框
}
void Tick(UCanvas* Canvas)
{
    LCGUI::InitCanvas(Canvas); // 初始化画布
    LCGUIDrawMenu(); // 绘制菜单
}
auto PostRender(void* View, UCanvas* Canvas)
{
    auto Engine = UEngine::GetEngine();
    if (!Engine)
        return OPostRender(View, Canvas);
    Tick(Canvas);
    return OPostRender(View, Canvas);
}

void Initialize()
{
    AllocConsole();
    auto freopenResult = freopen(("CONOUT$"), ("w"), stdout);
    system("cls");
    auto GameViewportClientEx = UEngine::GetEngine()->GameViewport;
    VTable = (__int64)UEngine::GetEngine()->GameViewport->VTable;
    printf("VTable : 0x%llX\n", VTable);
    OPostRender = reinterpret_cast<decltype(OPostRender)>(ReadLong(VTable + 0x2F8));
	DWORD protecc;
	VirtualProtect((void*)(VTable + 0x2F8), 0x8, PAGE_EXECUTE_READWRITE, &protecc);
	WriteLong(VTable + 0x2F8, reinterpret_cast<DWORD64>(&PostRender)); // 0x5f : 95
	VirtualProtect((void*)(VTable + 0x2F8), 0x8, protecc, &protecc);
}

BOOL APIENTRY DllMain(HMODULE hModule,
    DWORD  ul_reason_for_call,
    LPVOID lpReserved
)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)(Initialize), NULL, 0, 0);
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

