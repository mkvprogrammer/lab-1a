#include <iostream>
#include "file_blocker.h"
#include "stdio.h"
#include "conio.h"

int main(int argc, char** argv)
{
    std::cout << "Hello world!";
    
    while (true)
    {
        printf(
            "\n"
            "1 - Заблокировать доступ\n"
            "2 - Разблокировать доступ\n"
        );

        switch (_getwch())
        {
        case '1':
            block_files();
            std::cout << "Доступ заблокирован!\n";
            break;
        case '2':
            unblock_files();
            std::cout << "Доступ разблокирован!\n";
            break;
        default:
            std::cout << "Неизветсная команда!\n";
            break;
        }
    }
}

