#include "UI.h"
#include "CommandHandler.h"
#include <windows.h>
#include <iostream>

int main() {
    // 1. 启用 UTF-8 和 ANSI 颜色支持
    UI::EnableVirtualTerminal();
    
    // 2. 初始化 COM (用于回收站操作)
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    // 3. 渲染 Banner 并启动 REPL
    UI::PrintBanner();
    
    CommandHandler handler;
    handler.Run();

    // 4. 清理
    CoUninitialize();
    return 0;
}