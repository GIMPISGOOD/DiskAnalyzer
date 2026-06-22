#include "UI.h"
#include "CommandHandler.h"
#include <windows.h>
#include <iostream>

int main() {
    UI::EnableVirtualTerminal();
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    UI::PrintBanner();
    
    CommandHandler handler;
    handler.Run();

    CoUninitialize();
    return 0;
}