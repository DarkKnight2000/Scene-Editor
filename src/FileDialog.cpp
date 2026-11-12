#include "FileDialog.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <shobjidl.h>
#include <windows.h>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "uuid.lib")
#else
#include <cstdio>
#endif

#include <system_error>

#ifdef _WIN32

namespace {
std::wstring toWide(const std::string& utf8) {
    return std::filesystem::path(std::u8string(utf8.begin(), utf8.end())).wstring();
}
} // namespace

std::optional<std::filesystem::path> pickFolder(const std::string& title, const std::filesystem::path& start,
                                                void* owner) {
    // COM may already be set up on this thread, in either mode; both are fine for the dialog.
    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    const bool uninitialize = SUCCEEDED(init);

    std::optional<std::filesystem::path> result;
    IFileOpenDialog* dialog = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog,
                                   reinterpret_cast<void**>(&dialog)))) {
        DWORD options = 0;
        dialog->GetOptions(&options);
        dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        dialog->SetTitle(toWide(title).c_str());
        // Start in `start`, or the closest folder above it that exists.
        std::error_code ec;
        std::filesystem::path from = start.empty() ? start : std::filesystem::absolute(start, ec);
        while (!from.empty() && !std::filesystem::is_directory(from, ec) && from.has_relative_path()) {
            from = from.parent_path();
        }
        if (!from.empty() && std::filesystem::is_directory(from, ec)) {
            IShellItem* folder = nullptr;
            if (SUCCEEDED(SHCreateItemFromParsingName(from.c_str(), nullptr, IID_IShellItem,
                                                      reinterpret_cast<void**>(&folder)))) {
                dialog->SetFolder(folder);
                folder->Release();
            }
        }
        if (SUCCEEDED(dialog->Show(static_cast<HWND>(owner)))) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dialog->GetResult(&item))) {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                    result = std::filesystem::path(path);
                    CoTaskMemFree(path);
                }
                item->Release();
            }
        }
        dialog->Release();
    }
    if (uninitialize) {
        CoUninitialize();
    }
    return result;
}

#else

namespace {
// Single quotes for a POSIX shell.
std::string quoted(const std::string& text) {
    std::string out = "'";
    for (const char c : text) {
        out += c == '\'' ? std::string("'\\''") : std::string(1, c);
    }
    return out + "'";
}

// The first line `command` prints, if it succeeds.
std::optional<std::string> run(const std::string& command) {
    FILE* pipe = popen((command + " 2>/dev/null").c_str(), "r");
    if (pipe == nullptr) {
        return std::nullopt;
    }
    std::string out;
    char buffer[512];
    while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        out += buffer;
    }
    if (pclose(pipe) != 0) {
        return std::nullopt;
    }
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == '/')) {
        out.pop_back();
    }
    return out.empty() ? std::nullopt : std::optional<std::string>(out);
}
} // namespace

std::optional<std::filesystem::path> pickFolder(const std::string& title, const std::filesystem::path& start, void*) {
    const std::string from = start.empty() ? std::string(".") : start.string();
#ifdef __APPLE__
    std::string prompt; // an AppleScript string: backslashes and quotes escaped
    for (const char c : title) {
        prompt += c == '"' || c == '\\' ? std::string("\\") + c : std::string(1, c);
    }
    const std::string script = "POSIX path of (choose folder with prompt \"" + prompt + "\")";
    if (const auto path = run("osascript -e " + quoted(script))) {
        return std::filesystem::path(*path);
    }
#else
    if (const auto path =
            run("zenity --file-selection --directory --title=" + quoted(title) + " --filename=" + quoted(from + "/"))) {
        return std::filesystem::path(*path);
    }
    if (const auto path = run("kdialog --getexistingdirectory " + quoted(from) + " --title " + quoted(title))) {
        return std::filesystem::path(*path);
    }
#endif
    return std::nullopt;
}

#endif
