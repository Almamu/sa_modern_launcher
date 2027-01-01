#include "adapters/platform/windows_files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
using namespace sa::win;
int main() {
    auto root =
        fs::temp_directory_path() / (L"launcher test " + std::to_wstring(GetCurrentProcessId()));
    if (!fs::create_directory(root))
        return 1;
    try {
        auto base = openRoot(root.wstring());
        auto stage = directory(base.get(), L"stage", true);
        auto live = directory(base.get(), L"live", true);
        {
            auto f = create(stage.get(), L"game");
            DWORD n = 0;
            if (!WriteFile(f.get(), "game", 4, &n, nullptr) || n != 4 || !FlushFileBuffers(f.get()))
                return 2;
        }
        move(stage.get(), L"game", live.get(), L"player");
        if (fs::file_size(root / "live/player") != 4 || fs::exists(root / "stage/game"))
            return 3;
        create(stage.get(), L"game");
        try {
            move(stage.get(), L"game", live.get(), L"player");
            return 4;
        } catch (const Error &) {
        }
        if (fs::file_size(root / "live/player") != 4 || !fs::exists(root / "stage/game"))
            return 5;
        try {
            create(stage.get(), L"game");
            return 6;
        } catch (const Error &) {
        }
        try {
            directory(base.get(), L"..", false);
            return 7;
        } catch (const Error &) {
        }
    } catch (const Error &e) {
        std::cerr << "Windows file error " << std::hex << e.code << "\n";
        return 8;
    }
    fs::remove_all(root);
}
