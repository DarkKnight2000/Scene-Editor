#pragma once

#include <filesystem>
#include <optional>
#include <string>

// Asks the user for a folder with the system's folder picker, starting in `start` (if it
// exists). `owner` is the native window to keep it on top of (raylib's GetWindowHandle()), or
// nullptr. Blocks until it's closed. Empty if it was cancelled, or if there's no picker:
// Windows has one; Linux needs zenity or kdialog; macOS uses osascript.
std::optional<std::filesystem::path> pickFolder(const std::string& title, const std::filesystem::path& start,
                                                void* owner);

// Moves a file to the Recycle Bin (Windows), the trash (Linux: gio; macOS: the Finder), so it
// can be restored. Never deletes it outright: false, with `error`, if it couldn't be moved.
bool moveToTrash(const std::filesystem::path& file, std::string& error);
