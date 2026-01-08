
#include "Common.h"   
#include <iostream>   
#include <string>     
#include <cstring>    

using namespace std;


HANDLE hFile;         
HANDLE hMutex;        
HANDLE hNotEmpty;     
HANDLE hNotFull;      
HANDLE hReadyEvent;   
string filename;      


FileHeader ReadHeader() {
    return ReadHeaderFromFile(hFile);//функции, которая работает с файлом передаем дескриптор(указатель на открытый файл-очередь)
}


void WriteHeader(const FileHeader& header) {
    WriteHeaderToFile(hFile, header);
}


void SendMessage(const string& text) {
    if (text.length() >= 20) {
        cout << "Ошибка: сообщение слишком длинное (максимум 19 символов)" << endl;
        return;
    }

    bool waitMessageShown = false;

    
    WaitForSingleObject(hMutex, INFINITE);

    
    hFile = CreateFileA(
        filename.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        cerr << "Ошибка открытия файла" << endl;
        ReleaseMutex(hMutex);
        return;
    }

    
    FileHeader header = ReadHeader();

    
    while (header.count >= header.capacity) {
        if (!waitMessageShown) {
            cout << "Очередь заполнена. Ожидание..." << endl;
            waitMessageShown = true;
        }

        CloseHandle(hFile);
        ReleaseMutex(hMutex);

        
        WaitForSingleObject(hNotFull, INFINITE);

        
        WaitForSingleObject(hMutex, INFINITE);
        hFile = CreateFileA(
            filename.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );

        
        header = ReadHeader();
    }

    if (waitMessageShown) {
        cout << "Очередь освободилась. Отправка сообщения..." << endl;
    }

    
    Message msg;
    strcpy_s(msg.text, 20, text.c_str());
    msg.isEmpty = false;

    DWORD written;

    LONG offset = sizeof(FileHeader) + header.tail * sizeof(Message);
    SetFilePointer(hFile, offset, NULL, FILE_BEGIN);

    
    WriteFile(hFile, &msg, sizeof(Message), &written, NULL);

    
    header.tail = (header.tail + 1) % header.capacity;
    header.count++;
    WriteHeader(header);

    cout << "Сообщение отправлено: " << text << endl;

    
    if (header.count >= header.capacity) {
        
        ResetEvent(hNotFull);
    }

    
    SetEvent(hNotEmpty);

    CloseHandle(hFile);
    ReleaseMutex(hMutex);
}
int main(int argc, char* argv[]) {
    
    setlocale(LC_ALL, "Russian");
    
    if (argc < 2) {
        cerr << "Ошибка: не указано имя файла" << endl;
        return 1;
    }

    
    filename = argv[1];
    cout << "Процесс Sender запущен. Файл: " << filename << endl;

    
    string mutexName = "Mutex_" + filename;           
    string notEmptyName = "NotEmpty_" + filename;     
    string notFullName = "NotFull_" + filename;       
    string readyEventName = "Ready_" + filename;      

    
    hMutex = OpenMutexA(SYNCHRONIZE, FALSE, mutexName.c_str());
    hNotEmpty = OpenEventA(EVENT_MODIFY_STATE, FALSE, notEmptyName.c_str());
    hNotFull = OpenEventA(EVENT_ALL_ACCESS, FALSE, notFullName.c_str());
    hReadyEvent = OpenEventA(EVENT_MODIFY_STATE, FALSE, readyEventName.c_str());

    
    if (!hMutex || !hNotEmpty || !hNotFull || !hReadyEvent) {
        cerr << "Ошибка открытия объектов синхронизации" << endl;
        return 1;
    }

    
    SetEvent(hReadyEvent);
    cout << "Сигнал готовности отправлен" << endl;

    
    string command;
    while (true) {
        cout << "\nВведите команду (send/exit): ";
        cin >> command;

        if (command == "send") {
            
            cout << "Введите текст сообщения (до 19 символов): ";
            cin.ignore();  
            string message;
            getline(cin, message);  

            
            SendMessage(message);
        }
        else if (command == "exit") {
            
            cout << "Завершение работы Sender..." << endl;
            break;
        }
        else {
            cout << "Неизвестная команда" << endl;
        }
    }

    
    CloseHandle(hMutex);
    CloseHandle(hNotEmpty);
    CloseHandle(hNotFull);
    CloseHandle(hReadyEvent);

    return 0;
}