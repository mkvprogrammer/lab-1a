#include <iostream>
#include <vector>
#include "file_blocker.h"
#include "file_names_handler.h"
#include "stdio.h"
#include "conio.h"

int main(int argc, char** argv)
{
    std::wstring sddl;

    std::wstring file_path = L"F:/ФАЙЛЫ/4.txt";
    std::vector<std::wstring> file_names;
    std::wstring password_hash = L"";

    entering_file_names(file_names);
    write_data_to_file(password_hash, file_names);

    file_names.clear();

    read_data_from_file(password_hash, file_names);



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

