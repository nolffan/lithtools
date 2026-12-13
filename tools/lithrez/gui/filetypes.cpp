// Windows file associations for LithRez Studio: see filetypes.h.
#ifdef _WIN32
#include "filetypes.h"

#include <windows.h>
#include <shlobj.h>

#include <cwchar>

namespace filetypes {

const std::vector<Type>& types() {
    static const std::vector<Type> t = {
        {L".rez", L"LithRezStudio.Rez", L"LithTech Resource File"},
        {L".dtx", L"LithRezStudio.Dtx", L"LithTech Texture"},
    };
    return t;
}

namespace {

std::wstring message(LONG code) {
    wchar_t* buf = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, DWORD(code), 0, reinterpret_cast<wchar_t*>(&buf), 0, nullptr);
    std::wstring s = buf ? buf : L"error " + std::to_wstring(code);
    if (buf) LocalFree(buf);
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r' || s.back() == L' ')) s.pop_back();
    return s;
}

bool fail(std::wstring* error, const std::wstring& key, LONG code) {
    if (error) *error = key + L": " + message(code);
    return false;
}

// Sets a string value (name null: the key's default value), creating the key.
bool setString(const std::wstring& key, const wchar_t* name, const std::wstring& value, std::wstring* error) {
    HKEY h;
    LONG r = RegCreateKeyExW(HKEY_CURRENT_USER, key.c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &h, nullptr);
    if (r != ERROR_SUCCESS) return fail(error, key, r);
    r = RegSetValueExW(h, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                       DWORD((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    return r == ERROR_SUCCESS || fail(error, key, r);
}

// A string value, or false when the key or the value is not there.
bool getString(const std::wstring& key, const wchar_t* name, std::wstring& out) {
    DWORD size = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), name, RRF_RT_REG_SZ, nullptr, nullptr, &size) != ERROR_SUCCESS)
        return false;
    std::wstring s(size / sizeof(wchar_t), L'\0');
    if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), name, RRF_RT_REG_SZ, nullptr, s.data(), &size) != ERROR_SUCCESS)
        return false;
    s.resize(wcslen(s.c_str()));
    out = s;
    return true;
}

void notifyShell() { SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr); }

}  // namespace

bool registerType(const Type& t, const std::wstring& exe, const std::wstring& root, std::wstring* error) {
    const std::wstring prog = root + L"\\" + t.progid, ext = root + L"\\" + t.ext;
    const std::wstring quoted = L"\"" + exe + L"\"";
    bool ok = setString(prog, nullptr, t.description, error) &&
              setString(prog + L"\\DefaultIcon", nullptr, quoted + L",0", error) &&
              setString(prog + L"\\shell\\open\\command", nullptr, quoted + L" \"%1\"", error) &&
              setString(ext, nullptr, t.progid, error) &&
              setString(ext + L"\\OpenWithProgids", t.progid, L"", error);
    notifyShell();
    return ok;
}

bool unregisterType(const Type& t, const std::wstring& root, std::wstring* error) {
    const std::wstring prog = root + L"\\" + t.progid, ext = root + L"\\" + t.ext;
    LONG r = RegDeleteTreeW(HKEY_CURRENT_USER, prog.c_str());
    if (r != ERROR_SUCCESS && r != ERROR_FILE_NOT_FOUND) return fail(error, prog, r);
    r = RegDeleteKeyValueW(HKEY_CURRENT_USER, (ext + L"\\OpenWithProgids").c_str(), t.progid);
    if (r != ERROR_SUCCESS && r != ERROR_FILE_NOT_FOUND) return fail(error, ext, r);
    // The type's default program, only if it is still ours.
    std::wstring current;
    if (getString(ext, nullptr, current) && current == t.progid) {
        r = RegDeleteKeyValueW(HKEY_CURRENT_USER, ext.c_str(), nullptr);
        if (r != ERROR_SUCCESS && r != ERROR_FILE_NOT_FOUND) return fail(error, ext, r);
    }
    // Empty keys that we made: RegDeleteKeyW removes a key only when it has
    // no subkeys, and an <ext> key with values of other programs stays.
    HKEY h;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, (ext + L"\\OpenWithProgids").c_str(), 0, KEY_QUERY_VALUE, &h) == ERROR_SUCCESS) {
        DWORD values = 0;
        RegQueryInfoKeyW(h, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &values, nullptr, nullptr, nullptr,
                         nullptr);
        RegCloseKey(h);
        if (values == 0) RegDeleteKeyW(HKEY_CURRENT_USER, (ext + L"\\OpenWithProgids").c_str());
    }
    if (RegOpenKeyExW(HKEY_CURRENT_USER, ext.c_str(), 0, KEY_QUERY_VALUE, &h) == ERROR_SUCCESS) {
        DWORD subkeys = 0, values = 0;
        RegQueryInfoKeyW(h, nullptr, nullptr, nullptr, &subkeys, nullptr, nullptr, &values, nullptr, nullptr,
                         nullptr, nullptr);
        RegCloseKey(h);
        if (subkeys == 0 && values == 0) RegDeleteKeyW(HKEY_CURRENT_USER, ext.c_str());
    }
    notifyShell();
    return true;
}

bool isRegistered(const Type& t, const std::wstring& root) {
    std::wstring current, command;
    return getString(root + L"\\" + t.ext, nullptr, current) && current == t.progid &&
           getString(root + L"\\" + t.progid + L"\\shell\\open\\command", nullptr, command) && !command.empty();
}

}  // namespace filetypes
#endif
