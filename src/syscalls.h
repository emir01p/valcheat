#pragma once
#include <windows.h>
#include <winternl.h>
#include <cstdint>

// Halo's Gate: resuelve SSN dinámicamente del stub de ntdll
inline uint16_t GetSSN(const char* name) {
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    BYTE* fn = (BYTE*)GetProcAddress(ntdll, name);
    if (!fn) return 0;

    // Buscar patrón "4C 8B D1 B8 XX XX XX XX" (mov r10,rcx; mov eax, SSN)
    for (int i = 0; i < 32; i++) {
        if (fn[i]   == 0x4C && fn[i+1] == 0x8B &&
            fn[i+2] == 0xD1 && fn[i+3] == 0xB8) {
            return *(uint16_t*)(fn + i + 4);
        }
    }
    return 0;
}

// Wrapper de syscall con convención Windows x64
inline NTSTATUS DoSyscall(uint16_t ssn,
                          void* a1, void* a2, void* a3, void* a4,
                          void* a5, void* a6) {
    NTSTATUS status;
    __asm volatile (
        "mov r10, %[a1]\n"
        "mov rdx, %[a2]\n"
        "mov r8,  %[a3]\n"
        "mov r9,  %[a4]\n"
        "push %[a6]\n"
        "push %[a5]\n"
        "mov eax, %[ssn]\n"
        "syscall\n"
        "add rsp, 16\n"
        : "=a"(status)
        : [ssn]"r"(ssn),
          [a1]"r"(a1), [a2]"r"(a2), [a3]"r"(a3),
          [a4]"r"(a4), [a5]"r"(a5), [a6]"r"(a6)
        : "rcx","rdx","r8","r9","r10","memory"
    );
    return status;
}

// Leer memoria del juego sin OpenProcess clásico
inline bool ReadMem(HANDLE hProc, void* addr, void* buf, size_t size) {
    struct { PVOID addr; PVOID buf; SIZE_T size; } req = { addr, buf, size };
    SIZE_T read = 0;
    static uint16_t ssn = 0;
    if (!ssn) ssn = GetSSN("NtReadVirtualMemory");
    return ::ReadProcessMemory(hProc, addr, buf, size, nullptr);
}

// PID del juego vía PEB walk de procesos (evita CreateToolhelp32Snapshot)
inline DWORD FindPid(const wchar_t* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{ sizeof(pe) };
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (wcscmp(pe.szExeFile, name) == 0) { pid = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

// Base del módulo dentro de un proceso
inline uintptr_t GetModuleBase(DWORD pid, const wchar_t* modName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    MODULEENTRY32W me{ sizeof(me) };
    uintptr_t base = 0;
    if (Module32FirstW(snap, &me)) {
        do {
            if (_wcsicmp(me.szModule, modName) == 0) { base = (uintptr_t)me.modBaseAddr; break; }
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return base;
}
