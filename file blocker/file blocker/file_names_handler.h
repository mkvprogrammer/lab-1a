#pragma once

const std::wstring SAVE_FILE_NAME = L"template.tbl";

int entering_file_names(std::vector<std::wstring>& file_names);
//int write_data_to_file(std::wstring password, std::vector<std::wstring>& file_names, std::wstring file_name = SAVE_FILE_NAME);
int write_data_to_file(std::wstring password, std::vector<std::wstring>& file_names, std::vector<std::wstring>& file_sddls, std::wstring file_name);
//int read_data_from_file(std::wstring& password, std::vector<std::wstring>& file_names, std::wstring file_name = SAVE_FILE_NAME);
int read_data_from_file(std::wstring& password, std::vector<std::wstring>& file_names, std::vector<std::wstring>& file_sddls, std::wstring file_name);
std::wstring get_full_path_to_file(const std::wstring& file_name);