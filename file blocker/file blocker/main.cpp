#include <iostream>
#include <vector>
#include <locale>
#include "file_blocker.h"
#include "file_names_handler.h"
#include "password_handler.h"
#include "stdio.h"
#include "conio.h"

int main(int argc, char** argv)
{
    std::locale::global(std::locale(""));  // взять системную локаль
    std::wcin.imbue(std::locale());
    std::wcout.imbue(std::locale());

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

