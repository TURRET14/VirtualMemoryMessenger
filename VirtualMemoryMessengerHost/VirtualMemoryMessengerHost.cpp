#include <windows.h>
#include <iostream>
#include <cstring>

int main() {
    const int MemorySize = 1024;
    char* SharedMemory = (char*)VirtualAlloc(NULL, MemorySize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    
    if (SharedMemory == NULL) {
        std::cout << "VirtualAlloc failed: " << GetLastError() << std::endl;
        return 1;
    }

    FillMemory(SharedMemory, MemorySize, 'A');
    ZeroMemory(SharedMemory, MemorySize);
    VirtualLock(SharedMemory, MemorySize);
    VirtualUnlock(SharedMemory, MemorySize);

    std::cout << "Parent: Memory allocated at: " << (void*)SharedMemory << std::endl;

    HANDLE ParentEvent = CreateEventA(NULL, FALSE, FALSE, "ParentReadyEvent");
    HANDLE ChildEvent = CreateEventA(NULL, FALSE, FALSE, "ChildReadyEvent");

    if (ParentEvent == NULL || ChildEvent == NULL) {
        std::cout << "CreateEvent failed: " << GetLastError() << std::endl;
        VirtualFree(SharedMemory, 0, MEM_RELEASE);
        return 1;
    }

    char CommandLine[256];
    sprintf_s(CommandLine, sizeof(CommandLine), "VirtualMemoryMessengerClient.exe %llu %d", (ULONG_PTR)SharedMemory, GetCurrentProcessId());

    STARTUPINFOA SI;
    PROCESS_INFORMATION PI;
    ZeroMemory(&SI, sizeof(SI));
    SI.cb = sizeof(SI);
    ZeroMemory(&PI, sizeof(PI));

    if (!CreateProcessA(NULL, CommandLine, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &SI, &PI)) {
        std::cout << "CreateProcess failed: " << GetLastError() << std::endl;
        CloseHandle(ParentEvent);
        CloseHandle(ChildEvent);
        VirtualFree(SharedMemory, 0, MEM_RELEASE);
        return 1;
    }

    std::cout << "Parent: Child process created, PID: " << PI.dwProcessId << std::endl;

    char Message[] = "Hello from parent process!";
    WriteProcessMemory(GetCurrentProcess(), SharedMemory, Message, sizeof(Message), NULL);

    std::cout << "Parent: Written to my memory: " << SharedMemory << std::endl;

    std::cout << "Parent: Signaling child..." << std::endl;
    SetEvent(ParentEvent);
    
    std::cout << "Parent: Waiting for child response..." << std::endl;
    WaitForSingleObject(ChildEvent, INFINITE);
    
    char ReceivedMessage[MemorySize];
    ReadProcessMemory(GetCurrentProcess(), SharedMemory, ReceivedMessage, MemorySize, NULL);
    std::cout << "Parent: Received from child: " << SharedMemory << std::endl;

    WaitForSingleObject(PI.hProcess, INFINITE);

    CloseHandle(PI.hProcess);
    CloseHandle(PI.hThread);
    CloseHandle(ParentEvent);
    CloseHandle(ChildEvent);
    VirtualFree(SharedMemory, 0, MEM_RELEASE);

    std::cout << "Parent: Done." << std::endl;
    return 0;
}