#pragma once

void block_files();
void unblock_files(std::wstring sddl);
std::wstring save_sddl(const std::wstring& path);