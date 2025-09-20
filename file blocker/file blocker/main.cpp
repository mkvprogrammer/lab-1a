#include <iostream>
#include <vector>
#include <locale>
#include <fstream>
#include <string>

#include "file_blocker.h"
#include "file_names_handler.h"
#include "password_handler.h"
#include "stdio.h"
#include "conio.h"


int authorithation(std::wstring &password_hash, std::vector<std::wstring> &file_names, const std::wstring& save_file_name = SAVE_FILE_NAME)
{
    std::wstring file_path = get_full_path_to_file(save_file_name);

    std::wstring sddl = L"D:(A;;FA;;;OW)"; // доступ только владельцу файла

    try
    {
        // разблокируем файл
        unblock_file(sddl, file_path);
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
    read_data_from_file(password_hash, file_names, save_file_name);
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


int main(int argc, char** argv)
{
    std::locale::global(std::locale(""));  // взять системную локаль
    std::wcin.imbue(std::locale());
    std::wcout.imbue(std::locale());


    std::wstring password_hash;
    std::vector<std::wstring> file_names;
    std::wstring save_file_name = SAVE_FILE_NAME;
    int res;
    // aутентификация и авторизация
    while (true)
    {
        res = authorithation(password_hash, file_names, save_file_name);

        if (res == 1)
        {
            std::cout << "You have successfully logged into the program!\n";
            break;
        }
        else if (res == -1)
        {
            return 0;
        }
        else if (res == 2)
        {
            std::cout << "You have successfully logged into the program!\n";
            break;
        }
        else
        {
            std::cout << "Incorrect password! You can try again.\n";
        }
    }

    // после авторизации

    if (res == 1)
    {
        //menu();
        for (size_t i = 0; i < file_names.size(); ++i)
            std::wcout << file_names[i] << std::endl;
    }
    else if (res == 2)
    {
        //start_menu();
        entering_file_names(file_names);
        write_data_to_file(password_hash, file_names);
    }

    std::cout << "end\n";

    return 0;
}


void test_func()
{
    std::wstring sddl;

    std::wstring file_path = L"F:/ФАЙЛЫ/4.txt";
    std::vector<std::wstring> file_names;
    std::wstring password_hash = generate_hash(L"абвг");


    entering_file_names(file_names);
    write_data_to_file(password_hash, file_names);

    file_names.clear();

    read_data_from_file(password_hash, file_names);

    std::cout << "Input password: ";
    std::wstring password;
    std::wcin >> password;

    if (check_pasword(password, password_hash))
        std::cout << "OK!\n";
    else
        std::cout << "Incorrect password!";

    while (true)
    {
        printf(
            "\n"
            "1 - заблокировать доступ\n"
            "2 - разблокировать доступ\n"
        );

        switch (_getwch())
        {
        case '1':
            sddl = save_sddl(file_path);
            block_file(file_path);
            std::cout << "доступ заблокирован!\n";
            break;
        case '2':
            unblock_file(sddl, file_path);
            std::cout << "доступ разблокирован!\n";
            break;
        default:
            std::cout << "неизветсная команда!\n";
            break;
        }
    }
}
