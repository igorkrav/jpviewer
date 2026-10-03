#pragma once

#include <vector>
#include <algorithm>
#include <cctype>
#include <locale>

void Tokenize_w( wchar_t* str, const wchar_t* splitstr, std::vector<std::wstring>& Tokens);
void Tokenize( char* str, const char* splitstr, std::vector<std::string>& Tokens);
void Tokenize( const std::string& str, const char* splitstr, std::vector<std::string>& Tokens);

void Split( const char* str, char delimiter, std::vector<std::string>& Tokens);
void Split( std::string& str, char delimiter, std::vector<std::string>& Tokens);
void Split( const std::string& str, const std::string& delimiter, std::vector<std::string>& Tokens);

bool iequalsW(const std::wstring& str1, const std::wstring& str2);
bool iequalsW(const std::wstring& str1, const wchar_t* str2);
bool iequalsW(const wchar_t* str1, const wchar_t* str2);

bool iequals(const std::string& str1, const std::string& str2);
bool iequals(const std::string& str1, const char* str2);
bool iequals(const char* str1, const char* str2);

std::wstring to_lowercase(const std::wstring& str);
std::string to_lowercase(const std::string& str);
 
std::string wstring_to_string(const std::wstring& wstr);
std::string wstring_to_string(const wchar_t* wstr);
std::wstring string_to_wstring(const std::string& str, const std::locale& loc = std::locale());

std::string CopyTrim(std::string& s);
std::string trim(const char* s);
std::string trim(std::string& s);
void Tolower(std::string& data);
double atof(const std::string& data);
