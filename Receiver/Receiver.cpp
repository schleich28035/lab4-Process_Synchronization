#include "Common.h"   
#include <iostream>   
#include <string>     
#include <vector>     

using namespace std;


HANDLE hFile;         
HANDLE hMutex;        
HANDLE hNotEmpty;     
HANDLE hNotFull;      
HANDLE hReadyEvent;   
string filename;      


void InitializeFile(const string& fname, int capacity) {
    
    hFile = CreateFileA(
        fname.c_str(),                      
        GENERIC_READ | GENERIC_WRITE,       
        FILE_SHARE_READ | FILE_SHARE_WRITE, 
        NULL,                               
        CREATE_ALWAYS,                      
        FILE_ATTRIBUTE_NORMAL,              
        NULL                                
    );

   
    if (hFile == INVALID_HANDLE_VALUE) {
        cerr << "Ошибка создания файла" << endl;
        exit(1);
    }

   
    FileHeader header = { capacity, 0, 0, 0 };  
    DWORD written;  

    
    WriteFile(hFile, &header, sizeof(FileHeader), &written, NULL);

    
    Message emptyMsg = { "", true };  
    for (int i = 0; i < capacity; i++) {
        WriteFile(hFile, &emptyMsg, sizeof(Message), &written, NULL);
    }

    
    CloseHandle(hFile);
}


FileHeader ReadHeader() {
    FileHeader header;
    DWORD read;  

    
    SetFilePointer(hFile, 0, NULL, FILE_BEGIN);

    
    ReadFile(hFile, &header, sizeof(FileHeader), &read, NULL);
    return header;
}

void WriteHeader(const FileHeader& header) {
    DWORD written;

    
    SetFilePointer(hFile, 0, NULL, FILE_BEGIN);

    
    WriteFile(hFile, &header, sizeof(FileHeader), &written, NULL);
}


void ReadMessage() {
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

    
    FileHeader header = ReadHeader();

    
    while (header.count == 0) {
        if (!waitMessageShown) {
            cout << "Очередь пуста. Ожидание сообщения..." << endl;
            waitMessageShown = true;
        }

        CloseHandle(hFile);
        ReleaseMutex(hMutex);

        
        WaitForSingleObject(hNotEmpty, INFINITE);

        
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

    
    Message msg;
    DWORD read;

    LONG offset = sizeof(FileHeader) + header.head * sizeof(Message);
    SetFilePointer(hFile, offset, NULL, FILE_BEGIN);
    ReadFile(hFile, &msg, sizeof(Message), &read, NULL);

    
    cout << "Получено сообщение: " << msg.text << endl;

    
    header.head = (header.head + 1) % header.capacity;
    header.count--;
    WriteHeader(header);

    
    if (header.count == 0) {
        
        ResetEvent(hNotEmpty);
    }

    
    SetEvent(hNotFull);

    CloseHandle(hFile);
    ReleaseMutex(hMutex);
}

int main() {
    
    setlocale(LC_ALL, "Russian");

    
    cout << "Введите имя файла: ";
    cin >> filename;

    
    int capacity;
    cout << "Введите количество записей: ";
    cin >> capacity;

    
    InitializeFile(filename, capacity);

    //имена объектов синхронизации Windows
    string mutexName = "Mutex_" + filename;    //включают filename, чтобы у каждого файла был свой набор объектов синхронизации       
    string notEmptyName = "NotEmpty_" + filename;     
    string notFullName = "NotFull_" + filename;       
    string readyEventName = "Ready_" + filename;      

    
    hMutex = CreateMutexA(NULL, FALSE, mutexName.c_str());
    
    hNotEmpty = CreateEventA(NULL, TRUE, FALSE, notEmptyName.c_str());
    
    hNotFull = CreateEventA(NULL, TRUE, TRUE, notFullName.c_str());
    
    hReadyEvent = CreateEventA(NULL, TRUE, FALSE, readyEventName.c_str());

    
    int senderCount;
    cout << "Введите количество процессов Sender: ";
    cin >> senderCount;
    
    vector<PROCESS_INFORMATION> senders(senderCount);

    
    for (int i = 0; i < senderCount; i++) {
        STARTUPINFOA si = { sizeof(si) };  

        
        string cmdLine = "Sender.exe " + filename;

        
        if (!CreateProcessA(
            NULL,                        
            (LPSTR)cmdLine.c_str(),     
            NULL,                        
            NULL,                        
            FALSE,                       
            CREATE_NEW_CONSOLE,          
            NULL,                        
            NULL,                        
            &si,                         
            &senders[i]                  
        )) {
            cerr << "Ошибка запуска Sender " << i + 1 << endl;
            return 1;
        }
        cout << "Запущен процесс Sender " << i + 1 << endl;
    }

    
    cout << "Ожидание готовности всех процессов Sender..." << endl;
    for (int i = 0; i < senderCount; i++) {
        
        WaitForSingleObject(hReadyEvent, INFINITE);
        ResetEvent(hReadyEvent);  
    }
    cout << "Все процессы Sender готовы!" << endl;

    
    string command;
    while (true) {
        cout << "\nВведите команду (read/exit): ";
        cin >> command;

        if (command == "read") {
            
            ReadMessage();
        }
        else if (command == "exit") {
            
            cout << "Завершение работы Receiver..." << endl;
            break;
        }
        else {
            cout << "Неизвестная команда" << endl;
        }
    }

    
    for (auto& sender : senders) {
        TerminateProcess(sender.hProcess, 0);  
        CloseHandle(sender.hProcess);          
        CloseHandle(sender.hThread);           
    }

    
    CloseHandle(hMutex);
    CloseHandle(hNotEmpty);
    CloseHandle(hNotFull);
    CloseHandle(hReadyEvent);

    return 0;
}