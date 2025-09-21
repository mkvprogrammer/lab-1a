#include <iostream>
#include <vector>
#include <fstream>
#include <Windows.h>
#include <string>
#include <codecvt>

#include "file_names_handler.h"


static bool check_file(std::wstring file_name)
{
    std::ifstream file(file_name.c_str());

    // если файл невозможно открыть
    if (!file.is_open())
    {
        return false;
    }

    file.close();

    return true;
}


static std::wstring get_full_file_name(const std::wstring &file_name)
{
    wchar_t exe_path[MAX_PATH];
    // получаем полный путь к .exe
    DWORD len = GetModuleFileNameW(nullptr, exe_path, MAX_PATH);
    if (len == 0 || len == MAX_PATH)
    {
        throw std::exception("[!]: Error getting path to executable file");
    }

    std::wstring path_exe(exe_path);

    // убираем имя exe, оставляем только папку
    size_t pos = path_exe.find_last_of(L"\\/");
    std::wstring dir;
    // если нашли \/ в пути
    if (pos != std::wstring::npos)
        dir = path_exe.substr(0, pos);
    else
        dir = L"."; // текущая папка

    // добавляем имя файла
    std::wstring file_path = dir + std::wstring(L"\\") + file_name;

    return file_path;
}


std::wstring get_full_path_to_file(const std::wstring& file_name)
{
    try
    {
        return get_full_file_name(file_name);
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_names_handler.get_full_path_to_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while entering file names!" << std::endl;

        throw std::exception("Error in file_names_handler.get_full_path_to_file");
    }
}


int entering_file_names(std::vector<std::wstring>& file_names)
{
    std::wcout << L"Enter the names of the files you want to block: \n";
    std::wcout << L"-----------------------------------------------\n";

    std::wstring input_name = L"";
    unsigned int i = 0;

    try
    {
        std::wstring end = get_full_file_name(L"");
        do
        {
            std::cout << i << ": ";
            i += 1;
            //std::wcin >> file_name;
            std::getline(std::wcin, input_name); // читает всю строку, включая пустую

            std::wstring full_pattern = get_full_file_name(input_name);

            if (full_pattern == end) // пустой ввод — конец
                break;

            WIN32_FIND_DATAW find_data;
            HANDLE hFind = FindFirstFileW(full_pattern.c_str(), &find_data);

            if (hFind == INVALID_HANDLE_VALUE)
            {
                std::wcerr << L"[*]: No files matching pattern: " << input_name << std::endl;
            }
            else
            {
                do
                {
                    // если найденный файл не является директорией
                    if (!(find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                    {
                        std::wstring dir = full_pattern.substr(0, full_pattern.find_last_of(L"\\/"));
                        std::wstring file_path = dir + L"\\" + find_data.cFileName;

                        if (check_file(file_path) &&
                            std::find(file_names.begin(), file_names.end(), file_path) == file_names.end())
                        {
                            if(!file_names.empty() && file_names.back() != file_path)
                                file_names.push_back(file_path);
                            else if(file_names.empty())
                                file_names.push_back(file_path);
                        }
                    }
                } while (FindNextFileW(hFind, &find_data));
                FindClose(hFind);
            }
        } while (true);
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_names_handler.entering_file_names");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while entering file names!" << std::endl;

        throw std::exception("Error in file_names_handler.entering_file_names");
    }

    std::wcout << L"-----------------------------------------------\n";

    return 1;
}


int write_data_to_file_2(std::wstring password, std::vector<std::wstring>& file_names, std::wstring file_name)
{
    try
    {
        file_name = get_full_file_name(file_name);

        std::wofstream file(file_name, std::ios::out | std::ios::trunc);

        if (!file.is_open())
        {
            throw std::exception("[!]: Error open file!");
        }

        // Устанавливаем локаль UTF-8
        file.imbue(std::locale(file.getloc(),
            new std::codecvt_utf8<wchar_t>));

        std::cout << "Writing data to a file\n";

        file << password << "\n";
        /*for (const auto& name : file_names)
        {
            file << name << L"\n";
        }*/
        for (size_t i =0; i < file_names.size(); ++i)
            file << file_names[i] << L"\n";

        std::cout << "Data recording completed\n";

        if (file) file.close();
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_names_handler.write_data_to_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while data writing to file!" << std::endl;

        throw std::exception("Error in file_names_handler.write_data_to_file");
    }

    return 1;
}



int write_data_to_file(std::wstring password, std::vector<std::wstring>& file_names, std::vector<std::wstring>& file_sddls, std::wstring file_name)
{
    try
    {
        file_name = get_full_file_name(file_name);

        std::wofstream file(file_name, std::ios::out | std::ios::trunc);

        if (!file.is_open())
        {
            throw std::exception("[!]: Error open file!");
        }

        // Устанавливаем локаль UTF-8
        file.imbue(std::locale(file.getloc(),
            new std::codecvt_utf8<wchar_t>));

        std::cout << "Writing data to a file\n";

        file << password << "\n";
        /*for (const auto& name : file_names)
        {
            file << name << L"\n";
        }*/
        for (size_t i = 0; i < file_names.size(); ++i)
            file << file_names[i] << ";" << file_sddls[i] << L"\n";

        std::cout << "Data recording completed\n";

        if (file) file.close();
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_names_handler.write_data_to_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while data writing to file!" << std::endl;

        throw std::exception("Error in file_names_handler.write_data_to_file");
    }

    return 1;
}


int read_data_from_file(std::wstring& password, std::vector<std::wstring>& file_names, std::vector<std::wstring>& file_sddls, std::wstring file_name)
{
    try
    {
        file_name = get_full_file_name(file_name);

        std::wifstream file(file_name, std::ios::in);

        if (!file.is_open())
        {
            throw std::exception("[!]: Error open file!");
        }

        // Устанавливаем локаль UTF-8
        file.imbue(std::locale(file.getloc(),
            new std::codecvt_utf8<wchar_t>));

        std::cout << "Reading data from file\n";

        std::getline(file, password);
        std::wstring file_path;
        while (std::getline(file, file_path))
        {
            if (!file_path.empty())  // игнорируем пустые строки
            {
                std::wstring tmp_file_path, tmp_file_sddl;
                size_t sep_ind = std::find(file_path.begin(), file_path.end(), L';') - file_path.begin();

                if (sep_ind == file_path.size()-1)
                {
                    const std::wstring SDDL_FOR_OWNER = L"D:(A;;FA;;;OW)";
                    file_sddls.push_back(SDDL_FOR_OWNER);
                    file_names.push_back(file_path);
                }
                else
                {
                    tmp_file_path = file_path.substr(0, sep_ind);
                    tmp_file_sddl = file_path.substr(sep_ind + 1); // от sep_ind+2 и до конца
                    //std::wcout << L"  * name: " << tmp_file_path << std::endl;
                    //std::wcout << L"  * sddl: " << tmp_file_sddl << std::endl;
                    file_sddls.push_back(tmp_file_sddl);
                    file_names.push_back(tmp_file_path);
                }
            }
        }

        std::cout << "Data read successfully\n";

        if (file) file.close();
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_names_handler.read_data_from_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while data writing to file!" << std::endl;

        throw std::exception("Error in file_names_handler.read_data_from_file");
    }

    return 1;
}


int read_data_from_file_2(std::wstring& password, std::vector<std::wstring>& file_names, std::wstring file_name)
{
    try
    {
        file_name = get_full_file_name(file_name);

        std::wifstream file(file_name, std::ios::in);

        if (!file.is_open())
        {
            throw std::exception("[!]: Error open file!");
        }

        // Устанавливаем локаль UTF-8
        file.imbue(std::locale(file.getloc(),
            new std::codecvt_utf8<wchar_t>));

        std::cout << "Reading data from file\n";

        std::getline(file, password);
        std::wstring file_path;
        while (std::getline(file, file_path))
        {
            if (!file_path.empty())  // игнорируем пустые строки
                file_names.push_back(file_path);
        }

        std::cout << "Data read successfully\n";

        if (file) file.close();
    }
    catch (const std::exception& ex)
    {
        //MessageBoxA(NULL, ex.what(), "Error!", MB_ICONERROR);
        std::cerr << ex.what() << std::endl;

        throw std::exception("Error in file_names_handler.read_data_from_file");
    }
    catch (...)
    {
        /*MessageBoxA(NULL, "Unhandled exception!",
            "Error!", MB_ICONERROR);
        */
        std::cerr << "[!]: Unhandled exception while data writing to file!" << std::endl;

        throw std::exception("Error in file_names_handler.read_data_from_file");
    }

    return 1;
}