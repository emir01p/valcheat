valcheat/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── offsets.h
│   ├── math.h
│   └── syscalls.h
└── .github/
    └── workflows/
        └── build.yml
#include <windows.h>
#include <cstdio>
#include <vector>
#include "offsets.h"
#include "math.h"
#include "syscalls.h"

// ==== CONFIG ====
struct Config {
    bool  aimbotOn       = false;
    int   aimKey         = VK_SHIFT;
    bool  triggerOn      = false;
    int   triggerKey     = VK_MENU;
    float aimFovPixels   = 45.0f;
    float baseSmooth     = 0.35f;
    float noiseAmp       = 0.6f;
    float triggerDelayMs = 180.0f;
    float triggerJitter  = 40.0f;
    float triggerFovPx   = 6.0f;
    float overshootProb  = 0.08f;
};
Config cfg;

// ==== Estado ====
struct Player {
    Vec3 position{}, head{};
    int  health = 0;
    int  team   = 0;
    bool visible = false;
};

// ==== Helpers ====
inline bool keyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

void moveMouse(float dx, float dy) {
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dx = (LONG)dx;
    in.mi.dy = (LONG)dy;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(in));
}
void clickLeft() {
    INPUT in[2]{};
    in[0].type = INPUT_MOUSE; in[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    in[1].type = INPUT_MOUSE; in[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    SendInput(2, in, sizeof(INPUT));
}

// ==== Loop principal ====
int main() {
    printf("[+] Buscando VALORANT...\n");
    DWORD pid = 0;
    while (!(pid = FindPid(L"VALORANT-Win64-Shipping.exe"))) {
        Sleep(1000);
    }
    printf("[+] PID = %lu\n", pid);

    HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!h) { printf("[-] OpenProcess fallo\n"); return 1; }

    uintptr_t base = GetModuleBase(pid, L"VALORANT-Win64-Shipping.exe");
    printf("[+] Base = 0x%llX\n", (unsigned long long)base);

    if (g_off.viewMatrix == 0) {
        printf("[!] WARNING: offsets en 0. Edita src/offsets.h con los offsets reales.\n");
    }

    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);
    Vec2 crosshair{ sw * 0.5f, sh * 0.5f };

    printf("[+] Listo. SHIFT=aimbot  ALT=trigger\n");

    float aimProgress = 0.0f;
    DWORD lastTriggerCheck = 0;

    while (true) {
        if (GetAsyncKeyState(VK_END) & 1) break;

        float vm[16]{};
        ReadMem(h, (void*)(base + g_off.viewMatrix), vm, sizeof(vm));

        uintptr_t localPtr = 0;
        ReadMem(h, (void*)(base + g_off.localPlayer), &localPtr, sizeof(localPtr));
        if (!localPtr) { Sleep(4); continue; }

        Player local{};
        int localTeam = 0;
        ReadMem(h, (void*)(localPtr + g_off.team), &localTeam, sizeof(int));

        std::vector<Player> enemies;
        uintptr_t entArr = 0;
        int entCount = 0;
        ReadMem(h, (void*)(base + g_off.entityList), &entArr, sizeof(entArr));
        ReadMem(h, (void*)(base + g_off.entityCount), &entCount, sizeof(entCount));

        for (int i = 0; i < (entCount > 0 ? entCount : 64); i++) {
            uintptr_t ent = 0;
            ReadMem(h, (void*)(entArr + i * 8), &ent, sizeof(ent));
            if (!ent) continue;

            int team = 0, hp = 0;
            Vec3 pos{};
            ReadMem(h, (void*)(ent + g_off.team), &team, sizeof(team));
            ReadMem(h, (void*)(ent + g_off.health), &hp, sizeof(hp));
            ReadMem(h, (void*)(ent + g_off.position), &pos, sizeof(pos));

            if (team == localTeam || hp <= 0) continue;
            Player e; e.position = pos; e.head = { pos.x, pos.y + 65.0f, pos.z };
            e.health = hp; e.team = team; e.visible = true;
            enemies.push_back(e);
        }

        Player* best = nullptr;
        float bestDist = cfg.aimFovPixels;
        Vec2 bestScreen{};
        for (auto& e : enemies) {
            Vec2 sp = worldToScreen(e.head, vm, (float)sw, (float)sh);
            if (sp.x < 0) continue;
            float d = length(sp - crosshair);
            if (d < bestDist) { bestDist = d; best = &e; bestScreen = sp; }
        }

        if (best && keyDown(cfg.aimKey)) {
            Vec2 delta = bestScreen - crosshair;
            float dist = length(best->head - local.position);
            float smooth = HumanAim::dynamicSmooth(dist, cfg.baseSmooth);

            aimProgress = min(1.0f, aimProgress + 0.08f);
            Vec2 step = HumanAim::step(delta, aimProgress, cfg.noiseAmp);

            if (HumanAim::shouldOvershoot() && aimProgress > 0.7f) {
                step.x *= 1.15f; step.y *= 1.15f;
            }
            moveMouse(step.x * smooth, step.y * smooth);

            if (length(delta) < 2.0f) aimProgress = 0.0f;
        } else {
            aimProgress = 0.0f;
        }

        if (best && keyDown(cfg.triggerKey)) {
            float d = length(bestScreen - crosshair);
            if (d <= cfg.triggerFovPx) {
                DWORD now = GetTickCount();
                float delay = cfg.triggerDelayMs + (rand01() - 0.5f) * cfg.triggerJitter;
                if (now - lastTriggerCheck >= (DWORD)delay) {
                    if (rand01() > 0.05f) clickLeft();
                    lastTriggerCheck = now;
                }
            }
        }

        Sleep(4);
    }

    CloseHandle(h);
    return 0;
}
