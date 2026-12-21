#ifndef APP_ERROR_H
#define APP_ERROR_H

#include <stdexcept>
#include <string>
using namespace std;

class AppError : public runtime_error {
public:
    AppError(const string& text) : runtime_error(text) {}
};

class FileError : public AppError {
public:
    FileError(const string& text) : AppError(text) {}
};

class FormatError : public AppError {
public:
    FormatError(const string& text) : AppError(text) {}
};

class ValidationError : public AppError {
public:
    ValidationError(const string& text) : AppError(text) {}
};

class AuthError : public AppError {
public:
    AuthError(const string& text) : AppError(text) {}
};

#endif
