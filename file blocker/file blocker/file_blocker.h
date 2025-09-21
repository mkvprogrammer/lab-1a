#pragma once

int block_file(std::wstring f_path= L"F:/ФАЙЛЫ/4.txt");
int block_files(const std::vector<std::wstring>& file_paths);
int unblock_file(const std::wstring sddl, std::wstring f_path= L"F:/ФАЙЛЫ/4.txt");
int unblock_files(const std::vector<std::wstring>& file_paths, const std::vector<std::wstring>& file_sddls);
std::wstring save_sddl(const std::wstring& path);