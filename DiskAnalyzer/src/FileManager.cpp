#include "FileManager.h"
#include <shobjidl.h>
#include <combaseapi.h>

namespace FileManager {
    bool MoveToRecycleBin(const std::wstring& path) {
        std::wstring longPath = path;
        if (longPath.substr(0, 4) != L"\\\\?\\") longPath = L"\\\\?\\" + longPath;

        IFileOperation* pfo = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_FileOperation, NULL, CLSCTX_ALL, IID_PPV_ARGS(&pfo)))) {
            pfo->SetOperationFlags(FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI);
            IShellItem* psi = nullptr;
            if (SUCCEEDED(SHCreateItemFromParsingName(longPath.c_str(), NULL, IID_PPV_ARGS(&psi)))) {
                pfo->DeleteItem(psi, NULL);
                psi->Release();
            }
            HRESULT hr = pfo->PerformOperations();
            pfo->Release();
            return SUCCEEDED(hr);
        }
        return false;
    }
}