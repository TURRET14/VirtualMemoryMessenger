#include <windows.h>
#include <iostream>
#include <cstring>
#include <string>

int main(int argc, char* argv[]) {
    const int MemorySize = 1024;

    if (argc != 3) {
        std::cout << "Usage: VirtualMemoryMessengerClient.exe <Memory_Address> <Parent_Pid>" << std::endl;
        return 1;
    }

    ULONG_PTR MemoryAddr = std::stoull(argv[1]);
    DWORD ParentPid = std::stoul(argv[2]);

    std::cout << "Child: Parent memory address: " << (void*)MemoryAddr << std::endl;
    std::cout << "Child: Parent PID: " << ParentPid << std::endl;

    HANDLE HParentProcess = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, ParentPid);

    if (HParentProcess == NULL) {
        std::cout << "Child: OpenProcess failed: " << GetLastError() << std::endl;
        return 1;
    }

    HANDLE ParentEvent = OpenEventA(SYNCHRONIZE, FALSE, "ParentReadyEvent");
    HANDLE ChildEvent = OpenEventA(EVENT_MODIFY_STATE, FALSE, "ChildReadyEvent");

    if (ParentEvent == NULL || ChildEvent == NULL) {
        std::cout << "Child: OpenEvent failed: " << GetLastError() << std::endl;
        CloseHandle(HParentProcess);
        return 1;
    }

    std::cout << "Child: Waiting for parent signal..." << std::endl;
    WaitForSingleObject(ParentEvent, INFINITE);

    char Buffer[MemorySize];
    SIZE_T BytesRead;

    if (ReadProcessMemory(HParentProcess, (LPCVOID)MemoryAddr, Buffer, MemorySize, &BytesRead)) {
        std::cout << "Child: Read from parent memory: " << Buffer << std::endl;
        std::cout << "Child: Bytes read: " << BytesRead << std::endl;
    }
    else {
        std::cout << "Child: ReadProcessMemory failed: " << GetLastError() << std::endl;
        CloseHandle(HParentProcess);
        CloseHandle(ParentEvent);
        CloseHandle(ChildEvent);
        return 1;
    }

    char Response[256];
    sprintf_s(Response, sizeof(Response), "Hello from child process! PID: %d", GetCurrentProcessId());

    SIZE_T BytesWritten;
    if (WriteProcessMemory(HParentProcess, (LPVOID)MemoryAddr, Response, strlen(Response) + 1, &BytesWritten)) {
        std::cout << "Child: Written to parent memory: " << Response << std::endl;
        std::cout << "Child: Bytes written: " << BytesWritten << std::endl;
    }
    else {
        std::cout << "Child: WriteProcessMemory failed: " << GetLastError() << std::endl;
        CloseHandle(HParentProcess);
        CloseHandle(ParentEvent);
        CloseHandle(ChildEvent);
        return 1;
    }

    SetEvent(ChildEvent);
    std::cout << "Child: Signaled parent" << std::endl;

    CloseHandle(HParentProcess);
    CloseHandle(ParentEvent);
    CloseHandle(ChildEvent);

    std::cout << "Child: Done." << std::endl;
    getchar();
    return 0;
}