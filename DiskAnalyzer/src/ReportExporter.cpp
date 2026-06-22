// ReportExporter.cpp
#include "ReportExporter.h"
#include <fstream>
namespace ReportExporter {
    void ExportCSV(const std::wstring& filename, const std::vector<DuplicateGroup>& dups, const std::vector<LargeFileInfo>& large) {
        std::ofstream file(Utils::WStringToUTF8(filename), std::ios::binary);
        if (!file) return;
        char bom[] = { '\xEF', '\xBB', '\xBF' };
        file.write(bom, 3);
        file << "Type,Path,Size,ModifiedTime\n";
        for (const auto& lf : large) file << "LargeFile,\"" << Utils::WStringToUTF8(lf.path) << "\"," << lf.size << "," << Utils::FileTimeToUTF8(lf.lastWriteTime) << "\n";
        for (const auto& group : dups) for (const auto& f : group.files) file << "Duplicate,\"" << Utils::WStringToUTF8(f.path) << "\"," << f.size << "," << Utils::FileTimeToUTF8(f.lastWriteTime) << "\n";
    }
}