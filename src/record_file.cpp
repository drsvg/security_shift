#include "record_file.h"
#include "app_error.h"
#include <fstream>
#include <vector>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
using namespace std;

RecordFile::RecordFile(const string& filePath, int size, const string& fileMagic)
    : path(filePath), recordSize(size), magic(fileMagic) {
}

bool RecordFile::exists() const {
    struct stat info;
    return stat(path.c_str(), &info) == 0;
}

void RecordFile::createIfMissing() {
    if (exists()) {
        return;
    }

    FileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.magic, magic.c_str(), magic.size());
    header.version = 1;
    header.count = 0;
    header.nextId = 1;

    ofstream out(path.c_str(), ios::binary);
    if (!out) {
        throw FileError("Не удалось создать файл: " + path);
    }
    out.write(reinterpret_cast<const char*>(&header), sizeof(header));
    out.close();
    if (!out) {
        throw FileError("Ошибка записи при создании файла: " + path);
    }
}

FileHeader RecordFile::readHeader() const {
    ifstream in(path.c_str(), ios::binary);
    if (!in) {
        throw FileError("Не удалось открыть файл: " + path);
    }

    FileHeader header;
    in.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (in.gcount() != static_cast<streamsize>(sizeof(header))) {
        throw FormatError("Файл повреждён или не является базой данных: " + path);
    }

    char expected[MAGIC_SIZE];
    memset(expected, 0, sizeof(expected));
    memcpy(expected, magic.c_str(), magic.size());
    if (memcmp(header.magic, expected, MAGIC_SIZE) != 0) {
        throw FormatError("Файл имеет другой формат: " + path);
    }
    if (header.version != 1) {
        throw FormatError("Неподдерживаемая версия формата файла: " + path);
    }

    in.seekg(0, ios::end);
    long long fileSize = in.tellg();
    long long expectedSize = static_cast<long long>(sizeof(FileHeader))
                           + static_cast<long long>(header.count) * recordSize;
    if (header.count < 0 || fileSize != expectedSize) {
        throw FormatError("Размер файла не соответствует заголовку: " + path);
    }
    return header;
}

void RecordFile::writeHeader(const FileHeader& header) {
    fstream io(path.c_str(), ios::in | ios::out | ios::binary);
    if (!io) {
        throw FileError("Не удалось открыть файл для записи: " + path);
    }
    io.seekp(0);
    io.write(reinterpret_cast<const char*>(&header), sizeof(header));
    io.flush();
    if (!io) {
        throw FileError("Ошибка записи заголовка файла: " + path);
    }
}

void RecordFile::checkIndex(const FileHeader& header, int index) const {
    if (index < 0 || index >= header.count) {
        throw ValidationError("Записи с таким номером нет в файле");
    }
}

int RecordFile::count() const {
    return readHeader().count;
}

int RecordFile::nextId() const {
    return readHeader().nextId;
}

void RecordFile::readRecord(int index, void* buffer) const {
    FileHeader header = readHeader();
    checkIndex(header, index);

    ifstream in(path.c_str(), ios::binary);
    if (!in) {
        throw FileError("Не удалось открыть файл: " + path);
    }
    long long offset = static_cast<long long>(sizeof(FileHeader))
                     + static_cast<long long>(index) * recordSize;
    in.seekg(offset);
    in.read(static_cast<char*>(buffer), recordSize);
    if (in.gcount() != recordSize) {
        throw FileError("Ошибка чтения записи из файла: " + path);
    }
}

void RecordFile::writeRecord(int index, const void* buffer) {
    FileHeader header = readHeader();
    checkIndex(header, index);

    fstream io(path.c_str(), ios::in | ios::out | ios::binary);
    if (!io) {
        throw FileError("Не удалось открыть файл для записи: " + path);
    }
    long long offset = static_cast<long long>(sizeof(FileHeader))
                     + static_cast<long long>(index) * recordSize;
    io.seekp(offset);
    io.write(static_cast<const char*>(buffer), recordSize);
    io.flush();
    if (!io) {
        throw FileError("Ошибка записи в файл: " + path);
    }
}

void RecordFile::appendRecord(const void* buffer) {
    FileHeader header = readHeader();

    fstream io(path.c_str(), ios::in | ios::out | ios::binary);
    if (!io) {
        throw FileError("Не удалось открыть файл для записи: " + path);
    }
    io.seekp(0, ios::end);
    io.write(static_cast<const char*>(buffer), recordSize);
    io.flush();
    if (!io) {
        throw FileError("Ошибка записи в файл: " + path);
    }
    io.close();

    header.count++;
    header.nextId++;
    writeHeader(header);
}

void RecordFile::removeRecord(int index) {
    FileHeader header = readHeader();
    checkIndex(header, index);

    string tempPath = path + ".tmp";
    bool ok = true;

    {
        ifstream in(path.c_str(), ios::binary);
        ofstream out(tempPath.c_str(), ios::binary);
        if (!in || !out) {
            ok = false;
        } else {
            int oldCount = header.count;
            header.count--;
            out.write(reinterpret_cast<const char*>(&header), sizeof(header));
            in.seekg(sizeof(FileHeader));

            vector<char> buffer(recordSize);
            for (int i = 0; i < oldCount && ok; i++) {
                in.read(&buffer[0], recordSize);
                if (in.gcount() != recordSize) {
                    ok = false;
                } else if (i != index) {
                    out.write(&buffer[0], recordSize);
                }
            }
            out.close();
            if (!out) {
                ok = false;
            }
        }
    }

    if (!ok) {
        remove(tempPath.c_str());
        throw FileError("Не удалось удалить запись, файл не изменён: " + path);
    }
    if (rename(tempPath.c_str(), path.c_str()) != 0) {
        remove(tempPath.c_str());
        throw FileError("Не удалось заменить файл после удаления: " + path);
    }
}
