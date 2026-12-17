#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;
constexpr std::array<char, 8> marker{{'T', 'R', 'S', 'F', 'X', '0', '0', '1'}};

void showError(const wchar_t* message) {
    MessageBoxW(nullptr, message, L"Take it Easy", MB_OK | MB_ICONERROR);
}

bool unpackPayload(const fs::path& self, const fs::path& zip) {
    std::ifstream input(self, std::ios::binary | std::ios::ate);
    if (!input) return false;
    const auto end = static_cast<std::uint64_t>(input.tellg());
    if (end < 16) return false;
    input.seekg(static_cast<std::streamoff>(end - 16), std::ios::beg);
    std::array<char, 8> actual{};
    std::uint64_t bytes = 0;
    input.read(actual.data(), static_cast<std::streamsize>(actual.size()));
    input.read(reinterpret_cast<char*>(&bytes), sizeof(bytes));
    if (!input || actual != marker || bytes == 0 || bytes > end - 16) return false;

    input.seekg(static_cast<std::streamoff>(end - 16 - bytes), std::ios::beg);
    std::ofstream output(zip, std::ios::binary);
    if (!output) return false;
    std::array<char, 64 * 1024> buffer{};
    while (bytes != 0) {
        const auto count = static_cast<std::streamsize>(std::min<std::uint64_t>(bytes, buffer.size()));
        input.read(buffer.data(), count);
        if (input.gcount() != count) return false;
        output.write(buffer.data(), count);
        if (!output) return false;
        bytes -= static_cast<std::uint64_t>(count);
    }
    return true;
}

bool launchAndWait(const fs::path& application, const std::wstring& command,
                   const fs::path& directory, DWORD& exitCode) {
    std::vector<wchar_t> mutableCommand(command.begin(), command.end());
    mutableCommand.push_back(L'\0');
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const std::wstring executable = application.wstring();
    const std::wstring cwd = directory.wstring();
    if (!CreateProcessW(executable.c_str(), mutableCommand.data(), nullptr, nullptr,
                        FALSE, CREATE_NO_WINDOW, nullptr, cwd.c_str(), &startup, &process)) return false;
    WaitForSingleObject(process.hProcess, INFINITE);
    const bool okay = GetExitCodeProcess(process.hProcess, &exitCode) != 0;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return okay;
}

fs::path tarExecutable() {
    std::array<wchar_t, MAX_PATH> windows{};
    const DWORD length = GetWindowsDirectoryW(windows.data(), static_cast<UINT>(windows.size()));
    if (length == 0 || length >= windows.size()) return {};
    const fs::path root(windows.data());
    const fs::path sysnative = root / L"Sysnative" / L"tar.exe";
    if (fs::exists(sysnative)) return sysnative;
    const fs::path system32 = root / L"System32" / L"tar.exe";
    if (fs::exists(system32)) return system32;
    return {};
}
} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    std::array<wchar_t, 32768> module{};
    const DWORD length = GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
    if (length == 0 || length >= module.size()) {
        showError(L"Cannot locate the game package.");
        return 1;
    }

    std::array<wchar_t, MAX_PATH> tempRoot{};
    const DWORD rootLength = GetTempPathW(static_cast<DWORD>(tempRoot.size()), tempRoot.data());
    std::array<wchar_t, MAX_PATH> tempName{};
    if (rootLength == 0 || rootLength >= tempRoot.size() ||
        !GetTempFileNameW(tempRoot.data(), L"TRS", 0, tempName.data())) {
        showError(L"Cannot create a temporary game directory.");
        return 2;
    }
    DeleteFileW(tempName.data());
    if (!CreateDirectoryW(tempName.data(), nullptr)) {
        showError(L"Cannot create a temporary game directory.");
        return 2;
    }
    const fs::path tempDir(tempName.data());
    const fs::path zip = tempDir / L"game.zip";
    const fs::path gameDir = tempDir / L"game";
    DWORD result = 1;
    if (!unpackPayload(fs::path(module.data()), zip)) {
        showError(L"The game package is incomplete or damaged.");
    } else if (!CreateDirectoryW(gameDir.c_str(), nullptr)) {
        showError(L"Cannot prepare the game directory.");
    } else {
        const fs::path tar = tarExecutable();
        if (tar.empty()) {
            showError(L"Windows tar.exe is unavailable. Use the ZIP distribution instead.");
        } else {
            const std::wstring command = L"\"" + tar.wstring() + L"\" -xf \"" + zip.wstring() +
                                         L"\" -C \"" + gameDir.wstring() + L"\"";
            DWORD tarResult = 1;
            if (!launchAndWait(tar, command, tempDir, tarResult) || tarResult != 0) {
                showError(L"Cannot unpack the game. Use the ZIP distribution instead.");
            } else {
                const fs::path game = gameDir / L"TakeItEasy.exe";
                if (!launchAndWait(game, L"\"" + game.wstring() + L"\"", gameDir, result)) {
                    showError(L"Cannot launch the game. Check Windows and graphics drivers.");
                    result = 1;
                }
            }
        }
    }
    std::error_code ignored;
    fs::remove_all(tempDir, ignored);
    return static_cast<int>(result);
}
