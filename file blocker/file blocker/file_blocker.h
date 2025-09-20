#pragma once

int block_file(std::wstring f_path= L"F:/ФАЙЛЫ/4.txt");
int unblock_file(const std::wstring sddl, std::wstring f_path= L"F:/ФАЙЛЫ/4.txt");
std::wstring save_sddl(const std::wstring& path);