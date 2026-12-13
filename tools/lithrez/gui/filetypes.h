// Windows file associations for LithRez Studio (Settings, "File types").
//
// The keys go under HKEY_CURRENT_USER\Software\Classes, so no administrator
// rights are necessary, and they apply only to the current user. For each
// type, Register writes:
//   <root>\<progid>                        (Default) = description
//   <root>\<progid>\DefaultIcon            (Default) = "<exe>",0
//   <root>\<progid>\shell\open\command     (Default) = "<exe>" "%1"
//   <root>\<ext>                           (Default) = <progid>
//   <root>\<ext>\OpenWithProgids           <progid>  = ""
// Unregister removes the <progid> key, the OpenWithProgids value, and the
// default value of <ext> only when that value is still <progid>; it keeps
// what other programs wrote. If the user chose another program for the type
// in Windows' "Open with" dialog, that choice stays first: Windows protects
// it from programs.
//
// Plain Win32 (no Qt), so tests/filetypes_test.cpp can link it alone.
#pragma once

#ifdef _WIN32
#include <string>
#include <vector>

namespace filetypes {

struct Type {
    const wchar_t* ext;          // ".rez"
    const wchar_t* progid;       // "LithRezStudio.Rez"
    const wchar_t* description;  // "LithTech Resource File"
};

// The types that Settings offers.
const std::vector<Type>& types();

constexpr const wchar_t* kClassesRoot = L"Software\\Classes";

// root: a key under HKEY_CURRENT_USER (kClassesRoot; a test uses another).
// exe: the full path of lithrez-studio.exe. Both functions tell the shell
// that the associations changed. On failure they return false and put the
// reason in *error (if not null).
bool registerType(const Type& t, const std::wstring& exe, const std::wstring& root = kClassesRoot,
                  std::wstring* error = nullptr);
bool unregisterType(const Type& t, const std::wstring& root = kClassesRoot, std::wstring* error = nullptr);

// True when <ext>'s default value is our <progid> and the ProgID's open
// command exists.
bool isRegistered(const Type& t, const std::wstring& root = kClassesRoot);

}  // namespace filetypes
#endif
