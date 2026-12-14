#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <cmath>
#include <cstdio>
#include <thread>
#include <chrono>
#include <random>
#include <vector>
#include <algorithm>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "psapi.lib")

// ==================== HUMANIZER ====================
struct Humanizer {
    std::mt19937 rng;
    std::normal_distribution<double> noise;

    Humanizer() : rng(std::random_device{}()), noise(0.0, 1.5) {}

    double applyNoise(double value) {
        return value + noise(rng) * 0.3;
    }

    double easeInOut(double t) {
        return t * t * (3.0 - 2.0 * t);
    }

    int getDelay(int minMs, int maxMs) {
        std::uniform_int_distribution<int> dist(minMs, maxMs);
        return dist(rng);
    }
};

// ==================== MEMORY ====================
struct MemoryReader {
    HANDLE processHandle = nullptr;

    bool attach(const char* processName) {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return false;

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);

        if (Process32First(snapshot, &pe)) {
            do {
                if (_stricmp(pe.szExeFile, processName) == 0) {
                    processHandle = OpenProcess(
                        PROCESS_ALL_ACCESS, FALSE, pe.th32ProcessID);
                    return (processHandle != nullptr);
                }
            } while (Process32Next(snapshot, &pe));
        }
        CloseHandle(snapshot);
        return false;
    }

    template<typename T>
    T read(size_t address) {
        T value{};
        if (processHandle) {
            ReadProcessMemory(processHandle,
                (LPCVOID)address, &value, sizeof(T), nullptr);
        }
        return value;
    }

    void write(size_t address, float value) {
        if (processHandle) {
            WriteProcessMemory(processHandle,
                (LPVOID)address, &value, sizeof(float), nullptr);
        }
    }
};

// ==================== AIMBOT ====================
struct Vec3 {
    float x, y, z;
};

struct Aimbot {
    bool enabled = false;
    float fovDegrees = 90.0f;
    float smoothing = 0.15f;
    Humanizer humanizer;

    bool isTargetInFov(Vec3 currentAngle, Vec3 targetAngle) {
        float dx = fabsf(currentAngle.y - targetAngle.y);
        float dy = fabsf(currentAngle.z - targetAngle.z);
        return (dx < fovDegrees && dy < fovDegrees);
    }
};

// ==================== TRIGGER ====================
struct TriggerBot {
    bool enabled = false;
    Humanizer humanizer;

    bool shouldFire(bool enemyInCrosshair) {
        if (!enabled || !enemyInCrosshair) return false;
        int delay = humanizer.getDelay(20, 80);
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        return true;
    }
};

// ==================== MAIN ====================
int main() {
    printf("=== ValCheat - Trigger + Aimbot Humanizado ===\n");
    printf("Iniciando...\n");

    Aimbot aimbot;
    TriggerBot trigger;

    printf("Aimbot habilitado (FOV: %.1f grados)\n", aimbot.fovDegrees);
    printf("Trigger habilitado (delay humanizado)\n");
    printf("Presiona F9 para salir.\n");

    // Loop principal
    while (true) {
        // Check F9 para salir
        if (GetAsyncKeyState(VK_F9) & 0x8000) {
            printf("Saliendo...\n");
            break;
        }

        // Check F8 para toggle aimbot
        static bool f8Prev = false;
        bool f8Now = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
        if (f8Now && !f8Prev) {
            aimbot.enabled = !aimbot.enabled;
            printf("Aimbot: %s\n", aimbot.enabled ? "ON" : "OFF");
        }
        f8Prev = f8Now;

        // Check F7 para toggle trigger
        static bool f7Prev = false;
        bool f7Now = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
        if (f7Now && !f7Prev) {
            trigger.enabled = !trigger.enabled;
            printf("Trigger: %s\n", trigger.enabled ? "ON" : "OFF");
        }
        f7Prev = f7Now;

        // Aqui iria la logica de lectura de memoria y aim
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    return 0;
}
