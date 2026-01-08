#pragma once
#pragma once
#ifndef COMMON_H
#define COMMON_H

#include <windows.h>

// Отключаем выравнивание структур для точного контроля размера в файле
#pragma pack(push, 1)

// Структура для хранения одного сообщения
struct Message {
    char text[20];    
    bool isEmpty;     
};


struct FileHeader {
    int capacity;     
    int head;         
    int tail;         
    int count;        
};

// Восстанавливаем стандартное выравнивание
#pragma pack(pop)


inline FileHeader ReadHeaderFromFile(HANDLE hFile) {
    FileHeader header;
    DWORD read;
    SetFilePointer(hFile, 0, NULL, FILE_BEGIN);
    ReadFile(hFile, &header, sizeof(FileHeader), &read, NULL);
    return header;
}

inline void WriteHeaderToFile(HANDLE hFile, const FileHeader& header) {
    DWORD written;
    SetFilePointer(hFile, 0, NULL, FILE_BEGIN);
    WriteFile(hFile, &header, sizeof(FileHeader), &written, NULL);
}

#endif // COMMON_H