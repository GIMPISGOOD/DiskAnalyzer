#pragma once
#include "Common.h"

namespace ReportExporter {
    void ExportCSV(const std::wstring& filename, 
                   const std::vector<DuplicateGroup>& dups, 
                   const std::vector<LargeFileInfo>& large);
}