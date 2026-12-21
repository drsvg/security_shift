#ifndef RECORD_FILE_H
#define RECORD_FILE_H

#include <string>
using namespace std;

const int MAGIC_SIZE = 8;

struct FileHeader {
    char magic[MAGIC_SIZE]; 
    int version;  
    int count;              
    int nextId;             
};

class RecordFile {
protected:
    string path;      
    int recordSize; 
    string magic;   
	
    FileHeader readHeader() const;
    void writeHeader(const FileHeader& header);
    void checkIndex(const FileHeader& header, int index) const;

public:
    RecordFile(const string& filePath, int size, const string& fileMagic);
    virtual ~RecordFile() {}

    bool exists() const;
    const string& getPath() const { return path; }
    void createIfMissing();   
	
    int count() const;
    int nextId() const;

    void readRecord(int index, void* buffer) const;
    void writeRecord(int index, const void* buffer);
    void appendRecord(const void* buffer);
    void removeRecord(int index);
};

#endif
