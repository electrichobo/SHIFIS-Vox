#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
bool writeResource(int id, const std::filesystem::path& target)
{
    const auto module = GetModuleHandleW(nullptr);
    const auto resource = FindResourceW(module, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
    if (!resource) return false;
    const auto bytes = SizeofResource(module, resource);
    const auto data = LockResource(LoadResource(module, resource));
    if (!data || bytes == 0) return false;
    const auto file = CreateFileW(target.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const auto okay = WriteFile(file, data, bytes, &written, nullptr) && written == bytes;
    CloseHandle(file);
    return okay;
}

bool extract(const std::filesystem::path& folder)
{
    std::filesystem::create_directories(folder);
    return writeResource(101, folder / L"SHIFIS-Vox.vst3.zip")
        && writeResource(102, folder / L"payload.json")
        && writeResource(103, folder / L"Install-Test.ps1");
}
}

int wmain(int argc, wchar_t** argv)
{
    try {
        if (argc == 3 && std::wstring(argv[1]) == L"--extract") {
            const auto folder = std::filesystem::absolute(argv[2]);
            if (!extract(folder)) throw std::runtime_error("Could not extract the installer payload.");
            std::wcout << L"Extracted payload to " << folder << L'\n';
            return 0;
        }
        const auto testTarget = argc == 3 && std::wstring(argv[1]) == L"--test-target";
        if (argc != 1 && !(argc == 2 && std::wstring(argv[1]) == L"--user") && !testTarget) {
            std::wcerr << L"Usage: setup.exe [--user | --extract <folder> | --test-target <bundle path>]\n";
            return 2;
        }
        wchar_t temporary[MAX_PATH + 1]{};
        if (GetTempPathW(MAX_PATH, temporary) == 0)
            throw std::runtime_error("Could not find the temporary directory.");
        wchar_t unique[MAX_PATH + 1]{};
        if (GetTempFileNameW(temporary, L"SVX", 0, unique) == 0)
            throw std::runtime_error("Could not reserve a temporary path.");
        DeleteFileW(unique);
        const std::filesystem::path folder(unique);
        if (!extract(folder)) throw std::runtime_error("Could not extract the installer payload.");

        const std::wstring scope = argc == 2 ? L"User" : L"Machine";
        const auto script = folder / L"Install-Test.ps1";
        wchar_t systemDirectory[MAX_PATH + 1]{};
        if (GetSystemDirectoryW(systemDirectory, MAX_PATH) == 0)
            throw std::runtime_error("Could not find the Windows system directory.");
        const auto powershell = std::filesystem::path(systemDirectory) / L"WindowsPowerShell\\v1.0\\powershell.exe";
        auto command = L"\"" + powershell.wstring()
            + L"\" -NoProfile -ExecutionPolicy Bypass -File \"" + script.wstring()
            + L"\" -Mode Install -Scope " + scope;
        if (testTarget)
            command += L" -TargetPath \"" + std::filesystem::absolute(argv[2]).wstring() + L"\"";
        std::vector<wchar_t> mutableCommand(command.begin(), command.end());
        mutableCommand.push_back(0);
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        const auto launched = CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr,
                                             FALSE, 0, nullptr, folder.c_str(), &startup, &process);
        if (!launched) throw std::runtime_error("Could not launch the install step.");
        WaitForSingleObject(process.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        std::filesystem::remove_all(folder);
        if (code != 0) {
            std::wcerr << L"Installation failed with code " << code << L".\n";
            if (argc == 1)
                MessageBoxW(nullptr, L"SHIFIS-Vox was not installed. Check the install window for the error.",
                            L"SHIFIS-Vox test setup", MB_OK | MB_ICONERROR);
        } else if (argc == 1) {
            MessageBoxW(nullptr, L"SHIFIS-Vox was installed. Restart your VST3 host to rescan plugins.",
                        L"SHIFIS-Vox test setup", MB_OK | MB_ICONINFORMATION);
        }
        return static_cast<int>(code);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
