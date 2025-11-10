#include <iostream>
#include <sstream>
#include <string>
#include <iomanip>
#include <openssl/sha.h>

#pragma warning(disable : 4996)


std::wstring generate_hash(const std::wstring& message)
{
    // преобразуем wstring в string
    std::string utf8_message(message.begin(), message.end());

    // массив байт
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;

    // инициализация
    SHA256_Init(&sha256);

    // обнавляем контекст сообщением
    SHA256_Update(&sha256, message.c_str(), message.length());

    // хешируем строку и сохраняем в массиве hash
    SHA256_Final(hash, &sha256);

    // преобразовываем хеш в шестнадцатеричное строковое представление
    std::wstringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
    {
        // hex - вкл. преобразование десятичного числа в шестнадцатеричное
        // setw(2) - установка минимальной ширины вывода, если вывод будет короче
        // setfill('0') - допис. 0 слева
        ss << std::hex << std::setw(2) << std::setfill(L'0') << static_cast<unsigned int>(hash[i]);
    }

    return ss.str();
}


bool check_pasword(const std::wstring& password, const std::wstring& hash)
{
    std::wstring password_hash = generate_hash(password);

    if (password_hash == hash) return 1;

    return 0;
}