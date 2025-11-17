#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <iostream>
#include <vector>
#include <locale>
#include <fstream>
#include <string>
#include <windows.h>
#include <winreg.h>
#include <ntstatus.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#include <openssl/pem.h>
#include <openssl/evp.h>
#include <stdio.h>

#define APR_DECLARE_NONSTD(type)    type
#include <openssl/applink.c>


#include "file_blocker.h"
#include "file_names_handler.h"
#include "password_handler.h"
#include "conio.h"

const std::wstring SDDL_FOR_OWNER = L"D:(A;;FA;;;OW)";

#ifndef NT_SUCCESS
#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)
#endif


int authorithation(std::wstring &password_hash, std::vector<std::wstring> &file_names, std::vector<std::wstring>& file_sddls, const std::wstring& save_file_name = SAVE_FILE_NAME)
{
    std::wstring file_path = get_full_path_to_file(save_file_name);


    try
    {
        // разблокируем файл
        unblock_file(SDDL_FOR_OWNER, file_path);
    }
    catch (...)
    {
        // не смогли разблокировать файл => его нет или у нас нет прав
        // считаем, что пользователь 1й раз запустил программу
        std::cout << "Thank you for installing our program!\n";
        std::cout << "For security purposes, please create a password.\n";
        std::cout << "Create a password: ";
        std::getline(std::wcin, password_hash);
        password_hash = generate_hash(password_hash);
        std::cout << "Password set successfully!\n";
        
        return 2; // код, что пользователь 1й раз запустил программу
    }

    
    // открываем на чтение файл save_file_name
    std::ifstream file(file_path.c_str());
    
    // если файл невозможно открыть => он не доступен или не существует
    if (!file.is_open())
    {
        // считаем, что пользователь 1й раз запустил программу
        std::cout << "Thank you for installing our program!\n";
        std::cout << "For security purposes, please create a password.\n";
        std::cout << "Create a password: ";
        std::getline(std::wcin, password_hash);
        password_hash = generate_hash(password_hash);
        std::cout << "Password set successfully!\n";
        return 2; // код, что пользователь 1й раз запустил программу
    }

    // читаем данные из файла
    read_data_from_file(password_hash, file_names, file_sddls, save_file_name);
    file.close();

    // блокируем файл
    block_file(file_path);

    std::cout << "Input password: ";
    std::wstring password;
    std::getline(std::wcin, password);

    if (check_pasword(password, password_hash))
        return 1;
    
    if (password == L"")
        // специальный код выхода, означающий, что пользователь хочет завершить программу
        return -1; 

    return 0;
}


// чтение файла как байтов
std::vector<unsigned char> read_file(const std::wstring& filename)
{
    // открываем файл
    std::ifstream file(filename/*utf8_filename"F:\\УЧЁБА\\ИНСТИТУТ\\3 курс\\1 семестр\\ТиМП\\Новая папка\\sys.tat"*/, std::ios::binary);
    if (!file.is_open())
    {
        throw std::runtime_error("[!]: Failed to open data file!");
    }

    return std::vector<unsigned char>(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    );
}



// чтение подписи из реестра Windows
bool read_signature_from_registry(const std::wstring reg_name, std::vector<BYTE>& out_signature)
{
    HKEY hKey;
    std::vector<unsigned char> signature;

    const std::wstring reg_path = L"SOFTWARE\\" + reg_name;

    // открываем ключ: HKEY_CURRENT_USER\SOFTWARE\Mateykovich
    LONG result = RegOpenKeyEx(HKEY_CURRENT_USER,
        reg_path.c_str(),
        0, KEY_READ, &hKey);

    if (result != ERROR_SUCCESS)
    {
        std::cerr << "[!]: Failed to open registry key!\n";
        std::cerr << "[*]: Make sure it exists and contains a value 'signature'.\n";
        return false;
        //return {};
    }

    // получаем размер данных
    DWORD type, size = 0;
    result = RegQueryValueEx(hKey, L"signature", nullptr, &type, nullptr, &size);
    if (result != ERROR_SUCCESS || type != REG_BINARY)
    {
        std::cerr << "[!]: The value 'signature' was not found or is not binary!\n";
        RegCloseKey(hKey);
        return false;
        //return {};
    }

    // выделяем память и читаем подпись
    signature.resize(size);
    result = RegQueryValueEx(hKey, L"signature", nullptr, nullptr, signature.data(), &size);
    RegCloseKey(hKey);

    if (result != ERROR_SUCCESS)
    {
        std::cerr << "[!]: Error reading value of 'signature'..\n";
        return false;
        //return {};
    }

    std::cout << "The signature was successfully read from the registry (" << signature.size() << " bytes)\n";
    out_signature = signature;
    return true;
    //return signature;
}


// проверка подписи файла
int check_file_signature(
    const std::wstring reg_name, const std::wstring file_path,
    const std::wstring pub_key_path
)
{
    // чтение файла с данными (подпись которого проверяется)
    std::vector<unsigned char> data;
    try
    {
        data = read_file(file_path);
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return -1;
    }

    // чтение публичного ключа из PEM
    FILE* fp = _wfopen(pub_key_path.c_str(), L"r");
    if (!fp)
    {
        std::cerr << "[!]: Public key file not found!\n";
        return -1;
    }

    EVP_PKEY* pubkey = PEM_read_PUBKEY(fp, nullptr, nullptr, nullptr);
    fclose(fp);

    if (!pubkey)
    {
        std::cerr << "[!]: Failed to load public key!\n";
        return -1;
    }

    // чтение подписи
    std::vector<unsigned char> signature;
    read_signature_from_registry(reg_name, signature);
    if (signature.empty())
    {
        std::cerr << "[!]: Signature missing!\n";
        return -1;
    }

    // проверка подписи
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx)
    {
        std::cerr << "[!]: Failed to create context!\n";
        EVP_PKEY_free(pubkey);
        return -1;
    }

    int result = 0;

    if (EVP_DigestVerifyInit(ctx, nullptr, EVP_sha256(), nullptr, pubkey) <= 0 ||
        (result = EVP_DigestVerify(ctx,
            signature.data(),
            signature.size(),
            data.data(),
            data.size())) <= 0)
    {
       //std::cout << "Подпись НЕ действительна!" << std::endl;
       result = 0;
    }
    else
    {
        //std::cout << "Подпись действительна!" << std::endl;
        result = 1;
    }

    // очистка
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pubkey);

    return result;
}

// UTF-8 байты в строку
std::wstring utf8_to_wstring(const std::vector<unsigned char>& utf8_bytes) {
    if (utf8_bytes.empty()) return L"";

    int size = MultiByteToWideChar(CP_UTF8, 0, (const char*)utf8_bytes.data(), (int)utf8_bytes.size(), nullptr, 0);
    if (size <= 0) return L"";

    std::wstring wstr(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, (const char*)utf8_bytes.data(), (int)utf8_bytes.size(), &wstr[0], size);
    return wstr;
}


int wmain(int argc, wchar_t** argv)
{
    std::locale::global(std::locale(""));  // взять системную локаль
    std::wcin.imbue(std::locale());
    std::wcout.imbue(std::locale());
    ;
    std::wstring password_hash;
    std::vector<std::wstring> file_names, file_sddls;
    std::wstring save_file_name = SAVE_FILE_NAME;
    std::wstring save_file_path = get_full_path_to_file(save_file_name);
    int res;


    if (argc != 2) {
        std::wcerr << L"Write: secur.exe <путь_к_sys.tat>" << std::endl;
        return 1;
    }
    std::wstring folder_path = argv[1];
    std::wstring sys_tat_path = folder_path + std::wstring(L"\\sys.tat");
    std::wstring pub_key_path = folder_path + std::wstring(L"\\public_key.pem");

    //std::wcout << folder_path << std::endl;
    //std::wcout << sys_tat_path << std::endl;
    //std::wcout << pub_key_path << std::endl;

    try
    {
        // aутентификация и авторизация
        while (true)
        {
            res = authorithation(password_hash, file_names, file_sddls, save_file_name);

            if (res == 1)
            {
                std::cout << "\nYou have successfully logged into the program!\n";
                break;
            }
            else if (res == -1)
            {
                return 0;
            }
            else if (res == 2)
            {
                std::cout << "\nYou have successfully logged into the program!\n";
                // сохраняем пароль в файл
                write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
                // блокируем файл
                block_file(save_file_path);
                break;
            }
            else
            {
                std::cout << "Incorrect password! You can try again.\n";
            }
        }

        // после авторизации
        // программа работает первый раз
        if (res == 2)
        {
            file_names.push_back(sys_tat_path);
            // получаем sddl файла .tat
            file_sddls.push_back(save_sddl(sys_tat_path));
            // открываем доступ к файлу .tbl
            unblock_file(SDDL_FOR_OWNER, save_file_path);
            write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
            // блокируем файл .tat
            block_files(file_names);
            // блокируем файл .tbl
            block_file(save_file_path);
            
            std::cout << "File sys.tat successfully protected!" << std::endl;
            std::cin.get();
            system("pause");
            return 0;
        }

        // если вход повторный
        // 1. Запрос имени раздела реестра
        std::wcout << L"Enter the registry key name (student family): ";
        std::wstring reg_key_name;
        std::getline(std::wcin, reg_key_name);
        if (reg_key_name.empty()) {
            std::wcerr << L"[!]: The name cannot be empty!" << std::endl;
            return 1;
        }

        // надо разблокировать sys.tat
        unblock_file(file_sddls[0], file_names[0]);

        std::vector<BYTE> signature;

        if (check_file_signature(reg_key_name, sys_tat_path, pub_key_path) == 1)
        {
            std::cout << "The signature is correct!" << std::endl;
            std::cout << std::endl << "===========================" << std::endl;
            std::vector<unsigned char> data;
            data = read_file(sys_tat_path);

            // Преобразуем байты в строку и выводим
            std::wstring content = utf8_to_wstring(data);
            std::wcout << content;
            std::cout << "===========================" << std::endl;
        }
        else
        {
            std::cout << "The signature is NOT correct!" << std::endl;
            std::cout << "Access denied!" << std::endl;
        }


        // открываем доступ к файлу .tbl
        unblock_file(SDDL_FOR_OWNER, save_file_path);
        write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
        // блокируем файл .tat
        block_files(file_names);
        // блокируем файл .tbl
        block_file(save_file_path);

        std::cin.get();
        system("pause");

        return 0;
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        return -1; // код ошибки
    }
    catch (...)
    {
        std::cerr << "[!]: Unhandled exception while unblocking file!" << std::endl;

        return -1; // код ошибки
    }

    std::cout << "Successfully end!\n";

    return 0;
}