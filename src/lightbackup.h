// OnePad - the stick lights' settings as they were before OnePad or probe.exe first changed them. Kept in %LOCALAPPDATA%\OnePad\lights-backup.ini,
// written once and never overwritten, so there is a way back even after a crash. Shared by onepad.exe and probe.exe.
#pragma once
#include <windows.h>
#include <shlobj.h>
#include <cstdint>
#include <cstring>
#include <string>

namespace onepad {

struct Rgb { uint8_t r, g, b; bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; } };
// SAPJOY_LIGHTEFFECTPARAM of the vendor SDK, field order as in the maker's own settings app
struct LightEffect {
    uint8_t effect = 0; Rgb color{0, 0, 0}; int8_t brightness = 0, speed = 0; uint8_t profile = 0;
    bool operator==(const LightEffect& o) const { return memcmp(this, &o, sizeof o) == 0; }
};
static_assert(sizeof(LightEffect) == 7, "SAPJOY_LIGHTEFFECTPARAM layout");

inline std::wstring LightBackupPath() {
    wchar_t p[MAX_PATH] = L""; if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, p))) return L"";
    std::wstring dir = std::wstring(p) + L"\\OnePad"; CreateDirectoryW(dir.c_str(), nullptr); return dir + L"\\lights-backup.ini";
}
inline bool LoadLightBackup(bool right, LightEffect& e) {
    wchar_t b[64] = L""; int v[7], n = 0; GetPrivateProfileStringW(L"lights", right ? L"right" : L"left", L"", b, 64, LightBackupPath().c_str());
    if (swscanf(b, L"%d,%d,%d,%d,%d,%d,%d%n", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, &n) != 7 || b[n]) return false;
    e.effect = (uint8_t)v[0]; e.color = Rgb{(uint8_t)v[1], (uint8_t)v[2], (uint8_t)v[3]}; e.brightness = (int8_t)v[4]; e.speed = (int8_t)v[5]; e.profile = (uint8_t)v[6]; return true;
}
// Keeps `now` unless there is a backup already. False = nothing is saved: then the light must not be changed.
inline bool KeepLightBackup(bool right, const LightEffect& now) {
    LightEffect old; if (LoadLightBackup(right, old)) return true;
    wchar_t b[64]; swprintf(b, 64, L"%d,%d,%d,%d,%d,%d,%d", now.effect, now.color.r, now.color.g, now.color.b, now.brightness, now.speed, now.profile);
    if (LightBackupPath().empty() || !WritePrivateProfileStringW(L"lights", right ? L"right" : L"left", b, LightBackupPath().c_str())) return false;
    return LoadLightBackup(right, old) && old == now;   // read back from disk
}

} // namespace onepad
