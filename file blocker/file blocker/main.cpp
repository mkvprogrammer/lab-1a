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

const std::wstring SDDL_FOR_OWNER = L"D:(A;;FA;;;OW)";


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


int main(int argc, char** argv)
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
        bool flag = true;
        while (flag)
        {
            printf(
                "\n"
                "1 - Add files to the block list\n"
                "2 - Remove file from the block list\n"
                "3 - Show block list\n"
                "4 - Clear block list\n"
                "5 - Change password\n"
                "0 - Exit"
            );
            std::cout << "\n   Count of blocked files: " << file_names.size() << std::endl;

            switch (_getwch())
            {
            case '0':
                // открываем доступ к файлу
                unblock_file(SDDL_FOR_OWNER, save_file_path);
                write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
                block_files(file_names);
                // блокируем файл
                block_file(save_file_path);
                flag = false;
                break;

            case '1':
            {
                std::cout << std::endl;
                //std::vector<std::wstring> tmp_file_names;
                //entering_file_names(tmp_file_names);
                //file_names.insert(file_names.end(), tmp_file_names.begin(), tmp_file_names.end());
                entering_file_names(file_names);

                // получаем sddl всех файлов
                for (size_t i = file_sddls.size(); i < file_names.size(); ++i)
                {
                    file_sddls.push_back(save_sddl(file_names[i]));
                    //std::wcout << L"  * sddl: " << file_sddls[i] << std::endl;
                }
                // открываем доступ к файлу
                unblock_file(SDDL_FOR_OWNER, save_file_path);
                write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
                block_files(file_names);
                // блокируем файл
                block_file(save_file_path);
                std::cout << "\nThe file(s) were successfully added to the block list!" << std::endl;
                break;
            }
            case '2':
            {
                std::cout << "\nIndex of the file you want to delete: ";
                int index = 0;
                std::cin >> index;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                if (index < 0 || index >= file_names.size())
                {
                    std::cout << "Invalid index!" << std::endl;
                    break;
                }
                // разблокируем указанный файл
                unblock_file(file_sddls[index], file_names[index]);
                // уберём этот файл из списка
                auto iter_fn = file_names.cbegin();
                auto iter_fs = file_sddls.cbegin();
                iter_fn += index;
                iter_fs += index;
                file_names.erase(iter_fn);
                file_sddls.erase(iter_fs);
                // открываем доступ к файлу
                unblock_file(SDDL_FOR_OWNER, save_file_path);
                write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
                // блокируем файл
                block_file(save_file_path);
                std::cout << "\nFile was saccessfully deleted!" << std::endl;
                break;
            }
            case '3':
                std::cout << "\n=======List of blocked files=======\n";
                for (size_t i = 0; i < file_names.size(); ++i)
                {
                    std::wcout << "   " << i + 1 << ": " << file_names[i] << std::endl;//<< ";" << file_sddls[i] << std::endl;
                }
                std::cout << "===================================" << std::endl;
                break;

            case '4':
                unblock_files(file_names, file_sddls);
                // очищаем список заблокированных файлов
                file_names.clear();
                file_sddls.clear();
                // открываем доступ к файлу
                unblock_file(SDDL_FOR_OWNER, save_file_path);
                write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
                // блокируем файл
                block_file(save_file_path);
                std::cout << "\nThe block list has been successfully cleared!" << std::endl;
                break;

            case '5':
            {
                std::wstring password;
                std::cout << "\nEnter new password: ";
                std::getline(std::wcin, password);
                password_hash = generate_hash(password);
                // открываем доступ к файлу
                unblock_file(SDDL_FOR_OWNER, save_file_path);
                write_data_to_file(password_hash, file_names, file_sddls, save_file_name);
                // блокируем файл
                block_file(save_file_path);
                std::cout << "\nThe password has been successfully changed!" << std::endl;
                break;
            }
            default:
                std::cout << "\nUnknow choise!" << std::endl;
                break;
            }
        }

        /*if (res == 1)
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
        }*/
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        return -1; // код ошибки
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while unblocking file!" << std::endl;
        
        return -1; // код ошибки
    }

    std::cout << "Successfully end!\n";

    return 0;
}


//void test_func()
//{
//    std::wstring sddl;
//
//    std::wstring file_path = L"F:/ФАЙЛЫ/4.txt";
//    std::vector<std::wstring> file_names;
//    std::wstring password_hash = generate_hash(L"абвг");
//
//
//    entering_file_names(file_names);
//    write_data_to_file(password_hash, file_names);
//
//    file_names.clear();
//
//    read_data_from_file(password_hash, file_names);
//
//    std::cout << "Input password: ";
//    std::wstring password;
//    std::wcin >> password;
//
//    if (check_pasword(password, password_hash))
//        std::cout << "OK!\n";
//    else
//        std::cout << "Incorrect password!";
//
//    while (true)
//    {
//        printf(
//            "\n"
//            "1 - заблокировать доступ\n"
//            "2 - разблокировать доступ\n"
//        );
//
//        switch (_getwch())
//        {
//        case '1':
//            sddl = save_sddl(file_path);
//            block_file(file_path);
//            std::cout << "доступ заблокирован!\n";
//            break;
//        case '2':
//            unblock_file(sddl, file_path);
//            std::cout << "доступ разблокирован!\n";
//            break;
//        default:
//            std::cout << "неизветсная команда!\n";
//            break;
//        }
//    }
//}
