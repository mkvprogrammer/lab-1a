#include "Windows.h"
#include <sddl.h>
#include <aclapi.h>
#include <iostream>
#include <vector>
#include <string>

#include "file_blocker.h"

// принимает путь до дирректории, где лежат файлы и имена данных файлов
/*int block_files(std::wstring path_to_folder, std::vector<std::wstring>& files_names)
{


    return 0;
}*/

// сохранить текущий SDDL в файл
std::wstring save_sddl(const std::wstring& path)
{
    PSECURITY_DESCRIPTOR pSD = nullptr;
    LPWSTR strSDDL = nullptr;
    try
    {
        //PSECURITY_DESCRIPTOR pSD = nullptr;
        DWORD res = GetNamedSecurityInfoW(
            path.c_str(),
            SE_FILE_OBJECT,
            OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
            nullptr, nullptr, nullptr, nullptr, &pSD
        );
        if (res != ERROR_SUCCESS)
            throw std::exception("[!]: Error getting pointer to security descriptor!");

        //LPWSTR strSDDL = nullptr;
        if (!ConvertSecurityDescriptorToStringSecurityDescriptorW(
            pSD,
            SDDL_REVISION_1,
            OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
            &strSDDL,
            nullptr))
        {
            throw std::exception("[!]: Error convert security descriptor to string!");
        }

        std::wstring result(strSDDL); // конвертация LPWSTR -> std::wstring
        
        // очистка ресурсов
        if (strSDDL) LocalFree(strSDDL);
        if (pSD) LocalFree(pSD);
        
        //std::wcout << result << std::endl;
        
        return result;
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        // очистка ресурсов
        if (strSDDL) LocalFree(strSDDL);
        if (pSD) LocalFree(pSD);

        throw std::exception("Error in file_blocker.save_sddl");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while getting SDLL!" << std::endl;

        // очистка ресурсов
        if (strSDDL) LocalFree(strSDDL);
        if (pSD) LocalFree(pSD);

        throw std::exception("Error in file_blocker.save_sddl");
    }
}


// блокировщик файла
int block_file(std::wstring f_path)
{
    PACL pDacl = nullptr;

    try
    {
        // настраиваем имя файла
        //std::wstring f_path = L"F:/ФАЙЛЫ/4.txt";
        std::vector<wchar_t> f_path_buf(f_path.begin(), f_path.end());
        f_path_buf.push_back(L'\0');
        // получаем wchar_t*
        wchar_t* obj_name = f_path_buf.data();
        

        // создаём SID для группы "Все" (Everyone)
        BYTE sidBuffer[SECURITY_MAX_SID_SIZE];
        PSID pEveryoneSID = (PSID)&sidBuffer;
        DWORD cbSid = sizeof(sidBuffer);
        if (!CreateWellKnownSid(WinWorldSid, nullptr, pEveryoneSID, &cbSid))
        {
            throw std::exception("[!]: Failed to create Everyone SID!");
        }

        // создаём ACE, который запрещает всё для Everyone
        EXPLICIT_ACCESSW ea = { 0 };
        ea.grfAccessPermissions = GENERIC_ALL;   // полный доступ
        ea.grfAccessMode = DENY_ACCESS;          // запретить
        ea.grfInheritance = NO_INHERITANCE;
        ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
        ea.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
        ea.Trustee.ptstrName = (LPWSTR)pEveryoneSID;
        
        // создаём новый DACL
        //PACL pDacl = nullptr;
        if (SetEntriesInAclW(1, &ea, nullptr, &pDacl) != ERROR_SUCCESS)
        {
            throw std::exception("[!]: Can't create ACL!");
        }

        // применяем ACL к файлу + отключаем наследование
        DWORD result = SetNamedSecurityInfoW(
            obj_name,
            SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
            nullptr, nullptr,
            pDacl,
            nullptr);

        if (result != ERROR_SUCCESS)
        {
            throw std::exception("[!]: Can't add ACL!");;
        }

        // очистка ресурсов
        if (pDacl) LocalFree(pDacl);
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        // очистка ресурсов
        if (pDacl) LocalFree(pDacl);

        throw std::exception("Error in file_blocker.block_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while blocking file!" << std::endl;
        
        // очистка ресурсов
        if (pDacl) LocalFree(pDacl);

        throw std::exception("Error in file_blocker.block_file");
    }

    return 1;
}



// блокировка списка файлов
int block_files(const std::vector<std::wstring>& file_paths)
{
    try
    {
        for (size_t i = 0; i < file_paths.size(); ++i)
            block_file(file_paths[i]);
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_blocker.block_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while blocking files!" << std::endl;

        throw std::exception("Error in file_blocker.block_files");
    }

    return 1;
}



// разблокировщик файла
int unblock_file(const std::wstring sddl, std::wstring f_path)
{
    if (sddl.empty())
        std::exception("SDDL string is empty!");
    
    PSECURITY_DESCRIPTOR pSD = nullptr;

    try
    {
        // настраиваем имя файла
        //std::wstring f_path = L"F:/ФАЙЛЫ/4.txt";
        std::vector<wchar_t> f_path_buf(f_path.begin(), f_path.end());
        f_path_buf.push_back(L'\0');
        // получаем wchar_t*
        wchar_t* obj_name = f_path_buf.data();

        // Конвертируем SDDL в security descriptor
        // PSECURITY_DESCRIPTOR pSD = nullptr;
        if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
            sddl.c_str(),
            SDDL_REVISION_1,
            &pSD,
            nullptr))
        {
            throw std::exception("[!]: Failed to convert SDDL to security descriptor!");
        }
        
        // буферы для владельца и DACL
        PSID pOwner = nullptr;
        PACL pDacl = nullptr;
        BOOL bDaclPresent = FALSE;
        BOOL bDaclDefaulted = FALSE;
        
        // надо сделать ещё GetSecurityDescriptorOwner, но pSD может содержать нулевое поле владельца
        // и из-за этого может возникать ошика (в общем надо смотреть)


        if (!GetSecurityDescriptorDacl(pSD, &bDaclPresent, &pDacl, &bDaclDefaulted))
        {
            LocalFree(pSD);
            throw std::exception("[!]: Failed to get DACL from SD!");
        }

        DWORD result = SetNamedSecurityInfoW(
            const_cast<LPWSTR>(f_path.c_str()),
            SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION,
            pOwner,
            nullptr,    // группа
            pDacl,
            nullptr     // SACL
        );

        //std::cout << "Access restored successfully." << std::endl;

        // очистка ресурсов
        if (pSD) LocalFree(pSD);
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;
        
        // очистка ресурсов
        if (pSD) LocalFree(pSD);

        throw std::exception("Error in file_blocker.unblock_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while unblocking file!" << std::endl;
        
        // очистка ресурсов
        if (pSD) LocalFree(pSD);

        throw std::exception("Error in file_blocker.unblock_file");
    }

    return 1;
}


// разблокировка списка файлов
int unblock_files(const std::vector<std::wstring>& file_paths, const std::vector<std::wstring>& file_sddls)
{
    try
    {
        for (size_t i = 0; i < file_paths.size(); ++i)
            unblock_file(file_sddls[i], file_paths[i]);
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_blocker.unblock_files");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while unblocking files!" << std::endl;

        throw std::exception("Error in file_blocker.unblock_files");
    }

    return 1;
}