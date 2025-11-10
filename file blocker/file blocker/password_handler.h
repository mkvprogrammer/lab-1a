#pragma once

std::wstring generate_hash(const std::wstring& message);
bool check_pasword(const std::wstring& password, const std::wstring& hash);