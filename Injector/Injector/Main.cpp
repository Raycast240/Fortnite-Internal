#include <iostream>
#include <windows.h>
#include <filesystem>
#include <thread>
#include <chrono>
#include <string>
#include <fstream>
#include <cstddef>
#include "bytes/office_antivirus.c"
#include <ShlObj_core.h>
#include <cctype>
#include <cstdlib>

size_t sideload_dll_size = sizeof(sideload);

bool WriteToFile(const std::string& path, unsigned char* data, size_t size) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "[ERROR] Failed to open file for writing: " << path << std::endl;
        std::cerr.flush();
        return false;
    }
    file.write(reinterpret_cast<const char*>(data), size);
    if (!file) {
        std::cerr << "[ERROR] Failed to write data to file: " << path << std::endl;
        std::cerr.flush();
        file.close();
        return false;
    }
    file.close();
    if (!std::filesystem::exists(path)) {
        std::cerr << "[ERROR] File was not created: " << path << std::endl;
        std::cerr.flush();
        return false;
    }
    std::cout << "[OK] File written: " << path << std::endl;
    std::cout.flush();
    return true;
}

#ifndef nikbrk
int main() {
    std::cout << "[*] Writing nikbrk.dll to temp..." << std::endl;
    std::cout.flush();
    const auto temp_dll = (std::filesystem::temp_directory_path() / "nikbrk.dll").string();
    bool ok = WriteToFile(temp_dll, sideload, sideload_dll_size);
    if (!ok) {
        std::cerr << "[ERROR] Failed to write DLL. Check permissions." << std::endl;
    }
    std::cout.flush();
    system("pause");
    return ok ? 0 : 1;
}
#else
bool SetTriggerOnOk()
{
    int result = MessageBoxW(
        nullptr,
        L"Press OK in lobby",
        L"Injector",
        MB_OKCANCEL | MB_ICONINFORMATION | MB_TOPMOST
    );

    if (result != IDOK)
        return false;

    HKEY hKey;
    if (RegCreateKeyExW(
        HKEY_CURRENT_USER,
        L"SOFTWARE\\MyCheat",
        0,
        nullptr,
        REG_OPTION_NON_VOLATILE,
        KEY_WRITE,
        nullptr,
        &hKey,
        nullptr
    ) != ERROR_SUCCESS)
    {
        return false;
    }

    const wchar_t* value = L"1";
    RegSetValueExW(
        hKey,
        L"Trigger",
        0,
        REG_SZ,
        reinterpret_cast<const BYTE*>(value),
        static_cast<DWORD>((wcslen(value) + 1) * sizeof(wchar_t))
    );

    RegCloseKey(hKey);
    return true;
}

bool HideFolderSystem(const std::wstring& path)
{
    DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES)
    return false;
    attr |= FILE_ATTRIBUTE_HIDDEN;
    attr |= FILE_ATTRIBUTE_SYSTEM;

    return SetFileAttributesW(path.c_str(), attr);
}

bool DirectoryExists(const std::wstring& path)
{
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES &&
        (attr & FILE_ATTRIBUTE_DIRECTORY));
}

bool AskDllPlaced()
{
    char choice;

    std::cout << "\nDid you place your DLL in the folder? (y/n): ";
    std::cin >> choice;

    choice = static_cast<char>(std::tolower(choice));

    if (choice == 'y')
    return true;

    std::cout << "\n[-] DLL not placed. Exiting loader...\n";
    system("pause");
    exit(0);
}

bool CreateDirectoryIfMissing(const std::wstring& path)
{
    if (DirectoryExists(path))
        return true;

    int res = SHCreateDirectoryExW(
        nullptr,
        path.c_str(),
        nullptr
    );

    return (res == ERROR_SUCCESS || res == ERROR_ALREADY_EXISTS);
}

bool KeyExists(HKEY root, const std::wstring& subKey)
{
    HKEY hKey;
    LONG res = RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ, &hKey);
    if (res == ERROR_SUCCESS)
        RegCloseKey(hKey);
    return res == ERROR_SUCCESS;
}

bool ValueExists(HKEY root, const std::wstring& subKey, const std::wstring& valueName)
{
    HKEY hKey;
    if (RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;

    LONG res = RegQueryValueExW(
        hKey,
        valueName.empty() ? nullptr : valueName.c_str(),
        nullptr,
        nullptr,
        nullptr,
        nullptr
    );

    RegCloseKey(hKey);
    return res == ERROR_SUCCESS;
}

bool CreateKeyIfMissing(HKEY root, const std::wstring& subKey)
{
    if (KeyExists(root, subKey))
        return true;

    HKEY hKey;
    LONG res = RegCreateKeyExW(
        root,
        subKey.c_str(),
        0,
        nullptr,
        REG_OPTION_NON_VOLATILE,
        KEY_WRITE,
        nullptr,
        &hKey,
        nullptr
    );

    if (res == ERROR_SUCCESS)
        RegCloseKey(hKey);

    return res == ERROR_SUCCESS;
}

bool SetStringValueIfMissing(
    HKEY root,
    const std::wstring& subKey,
    const std::wstring& valueName,
    const std::wstring& data)
{
    if (ValueExists(root, subKey, valueName))
        return true;

    HKEY hKey;
    if (RegCreateKeyExW(
        root,
        subKey.c_str(),
        0,
        nullptr,
        REG_OPTION_NON_VOLATILE,
        KEY_WRITE,
        nullptr,
        &hKey,
        nullptr) != ERROR_SUCCESS)
    {
        return false;
    }

    LONG res = RegSetValueExW(
        hKey,
        valueName.empty() ? nullptr : valueName.c_str(),
        0,
        REG_SZ,
        reinterpret_cast<const BYTE*>(data.c_str()),
        static_cast<DWORD>((data.size() + 1) * sizeof(wchar_t))
    );

    RegCloseKey(hKey);
    return res == ERROR_SUCCESS;
}

int main()
{
    std::wstring clsidOA = L"CLSID\\{57C3D834-F47B-46BA-9924-83C2873B0686}";

    CreateKeyIfMissing(HKEY_CLASSES_ROOT, clsidOA);
    SetStringValueIfMissing(HKEY_CLASSES_ROOT, clsidOA, L"", L"OA_ComAntivirus Class");

    CreateKeyIfMissing(HKEY_CLASSES_ROOT, clsidOA + L"\\Implemented Categories");
    CreateKeyIfMissing(
        HKEY_CLASSES_ROOT,
        clsidOA + L"\\Implemented Categories\\{56FFCC30-D398-11D0-B2AE-00A0C908FA49}"
    );

    CreateKeyIfMissing(HKEY_CLASSES_ROOT, clsidOA + L"\\InprocServer32");
    SetStringValueIfMissing(
        HKEY_CLASSES_ROOT,
        clsidOA + L"\\InprocServer32",
        L"",
        L"C:\\Program Files (x86)\\Kaspersky Lab\\Kaspersky Antivirus 21.3\\office_antivirus.dll"
    );

    SetStringValueIfMissing(
        HKEY_CLASSES_ROOT,
        clsidOA + L"\\InprocServer32",
        L"ThreadingModel",
        L"Apartment"
    );

    CreateKeyIfMissing(HKEY_CLASSES_ROOT, clsidOA + L"\\Version");
    SetStringValueIfMissing(
        HKEY_CLASSES_ROOT,
        clsidOA + L"\\Version",
        L"",
        L"1.0"
    );

    std::wstring clsidAMSI = L"CLSID\\{4B770032-31CA-43B1-AB0D-32C5FE2F82FA}";

    CreateKeyIfMissing(HKEY_CLASSES_ROOT, clsidAMSI);
    SetStringValueIfMissing(
        HKEY_CLASSES_ROOT,
        clsidAMSI,
        L"",
        L"AMSI_ComAntivirus Class"
    );

    CreateKeyIfMissing(HKEY_CLASSES_ROOT, clsidAMSI + L"\\InprocServer32");
    SetStringValueIfMissing(
        HKEY_CLASSES_ROOT,
        clsidAMSI + L"\\InprocServer32",
        L"",
        L"C:\\Program Files (x86)\\Kaspersky Lab\\Kaspersky Antivirus 21.3\\office_antivirus.dll"
    );

    SetStringValueIfMissing(
        HKEY_CLASSES_ROOT,
        clsidAMSI + L"\\InprocServer32",
        L"ThreadingModel",
        L"Both"
    );

    CreateKeyIfMissing(HKEY_CLASSES_ROOT, clsidAMSI + L"\\Version");
    SetStringValueIfMissing(
        HKEY_CLASSES_ROOT,
        clsidAMSI + L"\\Version",
        L"",
        L"1.0"
    );

    CreateKeyIfMissing(
        HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\AMSI\\Providers\\{4B770032-31CA-43B1-AB0D-32C5FE2F82FA}"
    );

    CreateKeyIfMissing(HKEY_CURRENT_USER, L"SOFTWARE\\MyCheat");
    SetStringValueIfMissing(
        HKEY_CURRENT_USER,
        L"SOFTWARE\\MyCheat",
        L"Trigger",
        L"0"
    );

    std::wcout << L"Step 1 succses\n";

    std::wstring kasperskyPath =
    L"C:\\Program Files (x86)\\Kaspersky Lab\\Kaspersky Antivirus 21.3";

    if (CreateDirectoryIfMissing(kasperskyPath))
    {
        std::wcout << L"Step 2 succses \n";
    }
    else
    {
        std::wcout << L"Step 2 Error \n";
    }

    std::string sideload_path = "C:\\Program Files (x86)\\Kaspersky Lab\\Kaspersky Antivirus 21.3\\office_antivirus.dll";

    if (!std::filesystem::exists(sideload_path))
    WriteToFile(sideload_path, sideload, sideload_dll_size);

    std::wcout << L"Step 3 succses \n";

    HideFolderSystem(
        L"C:\\Program Files (x86)\\Kaspersky Lab"
    );

    std::wcout << L"Step 4 succses \n";

    std::wcout << L"now name ur dll cheat.dll and place it in C: \n";

    AskDllPlaced();

    if (SetTriggerOnOk())
    {
        std::wcout << L"Succsesfully injected \n\n";
    }

    system("pause");
    return 0;
}

#endif