#include "Windows.h"
#include <sddl.h>
#include <aclapi.h>
#include <iostream>
#include <vector>
#include <string>

// принимает путь до дирректории, где лежат файлы и имена данных файлов
/*int block_files(std::wstring path_to_folder, std::vector<std::wstring>& files_names)
{


    return 0;
}*/

// сохранить текущий SDDL в файл
std::wstring save_sddl(const std::wstring& path)
{
    PSECURITY_DESCRIPTOR pSD = nullptr;
    DWORD res = GetNamedSecurityInfoW(
        path.c_str(),
        SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
        nullptr, nullptr, nullptr, nullptr, &pSD
    );
    if (res != ERROR_SUCCESS) return L"";

    LPWSTR strSDDL = nullptr;
    if (!ConvertSecurityDescriptorToStringSecurityDescriptorW(
        pSD,
        SDDL_REVISION_1,
        OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
        &strSDDL,
        nullptr))
    {
        LocalFree(pSD);
        return L"";
    }

    std::wstring result(strSDDL); // конвертация LPWSTR → std::wstring
    LocalFree(strSDDL);
    LocalFree(pSD);
    std::cout << "Good!\n";
    return result;
}


// минимальный прототип
void block_files()
{
    try
    {
        // настраиваем имя файла
        std::wstring f_path = L"F:/ФАЙЛЫ/4.txt";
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
            throw std::exception("Failed to create Everyone SID!");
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
        PACL pDacl = nullptr;
        if (SetEntriesInAclW(1, &ea, nullptr, &pDacl) != ERROR_SUCCESS)
        {
            throw std::exception("Can't create ACL!");
        }
        // применяем ACL к файлу + отключаем наследование
        DWORD result = SetNamedSecurityInfoW(
            obj_name,
            SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
            nullptr, nullptr,
            pDacl,
            nullptr);

        /*// указатель на security identifier для группы "администраторы"
        PSID pSidAdmin = nullptr;
        // структура предоставления полномочий верхнего уровня для SID
        // SECURITY_NT_AUTHORITY (S-1-5) означает, что SID относится к NT Authority
        // — стандартному источнику идентификаторов безопасности в Windows. 
        SID_IDENTIFIER_AUTHORITY SIDAuthNT = SECURITY_NT_AUTHORITY;

        // создаём SID для администраторов
        if (!AllocateAndInitializeSid(
            &SIDAuthNT,
            2,
            SECURITY_BUILTIN_DOMAIN_RID,    // указываем части SID
            DOMAIN_ALIAS_RID_ADMINS,        // для создания полного SID группы администраторов
            0, 0, 0, 0, 0, 0,
            &pSidAdmin))
        {
            throw std::exception("Failed to get Admin SID!");
        }


        // создаём DACL, разрешающий только админам доступ к файлу
        PACL pDacl = nullptr;
        EXPLICIT_ACCESSW ea = { 0 };

        // настраиваем ACE
        ea.grfAccessPermissions = GENERIC_ALL;
        ea.grfAccessMode = SET_ACCESS;
        ea.grfInheritance = NO_INHERITANCE;
        ea.Trustee.TrusteeForm = TRUSTEE_IS_SID; // Форма структуры - строка
        ea.Trustee.TrusteeType = TRUSTEE_IS_GROUP; // группа админов
        ea.Trustee.ptstrName = (LPWSTR)pSidAdmin;

        // создаём ACL
        if (SetEntriesInAclW(1, &ea, nullptr, &pDacl) != ERROR_SUCCESS)
        {
            throw std::exception("Can't reate ACL!");
        }


        DWORD result = SetNamedSecurityInfoW(
            obj_name,
            SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, // 2-й флаг отключает наследование
            nullptr, nullptr,
            pDacl,
            nullptr);
        */
        if (result != ERROR_SUCCESS)
        {
            throw std::exception("Can't add ACL!");;
        }
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cout << ex.what() << std::endl;
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cout << "Unhandled exception!" << std::endl;
    }

    //!! не забыть закрыть дескрипторы и очистить память!
}

void unblock_files(std::wstring sddl=L"")
{
    if (sddl.empty()) {
        std::cout << "SDDL string is empty!" << std::endl;
        return;
    }

    try
    {
        // настраиваем имя файла
        std::wstring f_path = L"F:/ФАЙЛЫ/4.txt";
        std::vector<wchar_t> f_path_buf(f_path.begin(), f_path.end());
        f_path_buf.push_back(L'\0');
        // получаем wchar_t*
        wchar_t* obj_name = f_path_buf.data();


        // Конвертируем SDDL в security descriptor
        PSECURITY_DESCRIPTOR pSD = nullptr;
        if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
            sddl.c_str(),
            SDDL_REVISION_1,
            &pSD,
            nullptr))
        {
            throw std::exception("Failed to convert SDDL to security descriptor!");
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
            throw std::exception("Failed to get DACL from SD!");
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

        std::cout << "Access restored successfully." << std::endl;

        /*// создаём SID для группы "Все" (Everyone)
        BYTE sidBuffer[SECURITY_MAX_SID_SIZE];
        PSID pEveryoneSID = (PSID)&sidBuffer;
        DWORD cbSid = sizeof(sidBuffer);
        if (!CreateWellKnownSid(WinWorldSid, nullptr, pEveryoneSID, &cbSid))
        {
            throw std::exception("Failed to create Everyone SID!");
        }
        // создаём ACE, который запрещает всё для Everyone
        EXPLICIT_ACCESSW ea = { 0 };
        ea.grfAccessPermissions = GENERIC_ALL;   // полный доступ
        ea.grfAccessMode = SET_ACCESS;          // запретить
        ea.grfInheritance = NO_INHERITANCE;
        ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
        ea.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
        ea.Trustee.ptstrName = (LPWSTR)pEveryoneSID;
        // создаём новый DACL
        PACL pDacl = nullptr;
        if (SetEntriesInAclW(1, &ea, nullptr, &pDacl) != ERROR_SUCCESS)
        {
            throw std::exception("Can't create ACL!");
        }
        // применяем ACL к файлу + отключаем наследование
        DWORD result = SetNamedSecurityInfoW(
            obj_name,
            SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
            nullptr, nullptr,
            pDacl,
            nullptr);
        */
        /*// указатель на security identifier для группы "администраторы"
        PSID pSidAdmin = nullptr;
        // структура предоставления полномочий верхнего уровня для SID
        // SECURITY_NT_AUTHORITY (S-1-5) означает, что SID относится к NT Authority
        // — стандартному источнику идентификаторов безопасности в Windows.
        SID_IDENTIFIER_AUTHORITY SIDAuthNT = SECURITY_NT_AUTHORITY;

        // создаём SID для администраторов
        if (!AllocateAndInitializeSid(
            &SIDAuthNT,
            2,
            SECURITY_BUILTIN_DOMAIN_RID,    // указываем части SID
            DOMAIN_ALIAS_RID_ADMINS,        // для создания полного SID группы администраторов
            0, 0, 0, 0, 0, 0,
            &pSidAdmin))
        {
            throw std::exception("Failed to get Admin SID!");
        }


        // создаём DACL, разрешающий только админам доступ к файлу
        PACL pDacl = nullptr;
        EXPLICIT_ACCESSW ea = { 0 };

        // настраиваем ACE
        ea.grfAccessPermissions = GENERIC_ALL;
        ea.grfAccessMode = SET_ACCESS;
        ea.grfInheritance = NO_INHERITANCE;
        ea.Trustee.TrusteeForm = TRUSTEE_IS_SID; // Форма структуры - строка
        ea.Trustee.TrusteeType = TRUSTEE_IS_GROUP; // группа админов
        ea.Trustee.ptstrName = (LPWSTR)pSidAdmin;

        // создаём ACL
        if (SetEntriesInAclW(1, &ea, nullptr, &pDacl) != ERROR_SUCCESS)
        {
            throw std::exception("Can't reate ACL!");
        }


        DWORD result = SetNamedSecurityInfoW(
            obj_name,
            SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, // 2-й флаг отключает наследование
            nullptr, nullptr,
            pDacl,
            nullptr);
        */
        /*if (result != ERROR_SUCCESS)
        {
            throw std::exception("Can't add ACL!");;
        }*/
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cout << ex.what() << std::endl;
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cout << "Unhandled exception!" << std::endl;
    }

    //!! не забыть закрыть дескрипторы и очистить память!
}