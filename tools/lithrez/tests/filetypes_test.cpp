// LithRez Studio's Windows file associations (gui/filetypes.cpp), on the real
// registry under a test key of HKEY_CURRENT_USER, not Software\Classes: so
// it changes no association. Windows only (also runs under wine).
#include "filetypes.h"

#include <windows.h>

#include <cstdio>
#include <string>

namespace {

const std::wstring kRoot = L"Software\\lithtools-filetypes-test\\Classes";
int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

bool get(const std::wstring& key, const wchar_t* name, std::wstring& out) {
    wchar_t buf[1024];
    DWORD size = sizeof buf;
    if (RegGetValueW(HKEY_CURRENT_USER, (kRoot + L"\\" + key).c_str(), name, RRF_RT_REG_SZ, nullptr, buf, &size) !=
        ERROR_SUCCESS)
        return false;
    out = buf;
    return true;
}

bool has(const std::wstring& key, const wchar_t* name) {
    std::wstring s;
    return get(key, name, s);
}

bool keyExists(const std::wstring& key) {
    HKEY h;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, (kRoot + L"\\" + key).c_str(), 0, KEY_READ, &h) != ERROR_SUCCESS)
        return false;
    RegCloseKey(h);
    return true;
}

void set(const std::wstring& key, const wchar_t* name, const std::wstring& value) {
    HKEY h;
    RegCreateKeyExW(HKEY_CURRENT_USER, (kRoot + L"\\" + key).c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &h,
                    nullptr);
    RegSetValueExW(h, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                   DWORD((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
}

void clean() { RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\lithtools-filetypes-test"); }

}  // namespace

int main() {
    clean();
    const filetypes::Type& rez = filetypes::types().at(0);
    check(std::wstring(rez.ext) == L".rez", "the first type is .rez");
    const std::wstring exe = L"C:\\Program Files\\LithRez Studio\\lithrez-studio.exe";
    std::wstring s, err;

    // 1. A type that no program has: registered, then removed completely.
    check(!filetypes::isRegistered(rez, kRoot), "not registered at the start");
    check(filetypes::registerType(rez, exe, kRoot, &err), "register");
    check(filetypes::isRegistered(rez, kRoot), "registered");
    check(get(L".rez", nullptr, s) && s == L"LithRezStudio.Rez", ".rez default is our ProgID");
    check(has(L".rez\\OpenWithProgids", L"LithRezStudio.Rez"), "OpenWithProgids has our ProgID");
    check(get(L"LithRezStudio.Rez", nullptr, s) && s == L"LithTech Resource File", "description");
    check(get(L"LithRezStudio.Rez\\shell\\open\\command", nullptr, s) &&
              s == L"\"C:\\Program Files\\LithRez Studio\\lithrez-studio.exe\" \"%1\"",
          "open command, the exe path quoted (it has spaces)");
    check(get(L"LithRezStudio.Rez\\DefaultIcon", nullptr, s) &&
              s == L"\"C:\\Program Files\\LithRez Studio\\lithrez-studio.exe\",0",
          "icon");
    check(filetypes::unregisterType(rez, kRoot, &err), "unregister");
    check(!filetypes::isRegistered(rez, kRoot), "not registered after unregister");
    check(!keyExists(L"LithRezStudio.Rez"), "our ProgID key is gone");
    check(!keyExists(L".rez"), "the .rez key that we made is gone");
    check(filetypes::unregisterType(rez, kRoot, &err), "unregister again: nothing to do, no error");

    // 2. A type that another program had: we become its default; on
    //    unregister, the other program's entries stay.
    set(L".rez", nullptr, L"Other.Rez");
    set(L".rez\\OpenWithProgids", L"Other.Rez", L"");
    check(filetypes::registerType(rez, exe, kRoot, &err), "register over another program");
    check(get(L".rez", nullptr, s) && s == L"LithRezStudio.Rez", "we are the default");
    check(has(L".rez\\OpenWithProgids", L"Other.Rez"), "the other program stays in Open with");
    check(filetypes::unregisterType(rez, kRoot, &err), "unregister");
    check(has(L".rez\\OpenWithProgids", L"Other.Rez"), "the other program is still in Open with");
    check(!has(L".rez\\OpenWithProgids", L"LithRezStudio.Rez"), "we are not in Open with");
    check(!has(L".rez", nullptr), "the default was ours, so it is removed");

    // 3. Another program took the default after us: unregister keeps it.
    check(filetypes::registerType(rez, exe, kRoot, &err), "register again");
    set(L".rez", nullptr, L"Other.Rez");
    check(!filetypes::isRegistered(rez, kRoot), "not ours while another program is the default");
    check(filetypes::unregisterType(rez, kRoot, &err), "unregister");
    check(get(L".rez", nullptr, s) && s == L"Other.Rez", "the other program's default stays");

    // 4. Every type that Settings offers registers and unregisters.
    for (const filetypes::Type& t : filetypes::types()) {
        check(filetypes::registerType(t, exe, kRoot, &err) && filetypes::isRegistered(t, kRoot), "register each type");
        check(filetypes::unregisterType(t, kRoot, &err) && !filetypes::isRegistered(t, kRoot), "unregister each type");
    }

    clean();
    if (failures == 0) std::printf("filetypes_test: all checks pass\n");
    return failures ? 1 : 0;
}
