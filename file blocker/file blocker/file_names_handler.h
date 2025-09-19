#pragma once

int entering_file_names(std::vector<std::wstring>& file_names);
int write_data_to_file(std::wstring password, std::vector<std::wstring>& file_names);
int read_data_from_file(std::wstring& password, std::vector<std::wstring>& file_names);