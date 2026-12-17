#include <windows.h>

#define IMPORT extern "C" __declspec(dllimport)
IMPORT void scriptWait(DWORD time);
IMPORT void scriptRegister(HMODULE module, void(*LP_SCRIPT_MAIN)());
IMPORT void scriptUnregister(HMODULE module);
IMPORT void nativeInit(UINT64 hash);
IMPORT void nativePush64(UINT64 val);
IMPORT PUINT64 nativeCall();

typedef int Any; typedef int Hash; typedef int BOOL; typedef int Entity;
typedef int Player; typedef int Ped; typedef int Vehicle; typedef int Object;
typedef int Blip;
#pragma pack(push, 1)
typedef struct { float x; DWORD _px; float y; DWORD _py; float z; DWORD _pz; } Vector3;
#pragma pack(pop)

template <typename R, typename... Args>
static inline R invoke(UINT64 hash, Args... args) {
    nativeInit(hash);
    int d[] = { 0, ((void)(nativePush64(*(UINT64*)&args)), 0)... };
    (void)d;
    return *reinterpret_cast<R*>(nativeCall());
}
template <typename... Args>
static inline void invokeVoid(UINT64 hash, Args... args) {
    nativeInit(hash);
    int d[] = { 0, ((void)(nativePush64(*(UINT64*)&args)), 0)... };
    (void)d;
    nativeCall();
}

const Vector3 BASE_CENTER = { 1747.0f, 3273.0f, 41.1f };
const Vector3 JAIL_CELL_POS = { 1732.5f, 3308.0f, 41.2f };
const Vector3 JAIL_RELEASE_POS = { 1732.5f, 3295.0f, 41.2f };
const Vector3 GARAGE_POS = { 1765.0f, 3260.0f, 41.2f };

bool baseBuilt = false;
bool blipsCreated = false;
int vehIndex = 0;
const char* armyVehicles[] = { "rhino", "insurgent2", "barracks", "crusader", "buzzard" };

void Notify(const char* text) {
    invokeVoid(0x202709F4C58A0424, (char*)"STRING");
    invokeVoid(0x6C188BE134E074AA, (char*)text);
    invoke<int>(0x2ED7843F8F801023, false, false);
}

void SpawnProp(const char* model, float x, float y, float z, float h) {
    Hash hash = invoke<Hash>(0xD24D37CC275948CC, (char*)model);
    invokeVoid(0x963D27A58DF860AC, hash);
    int t = 0;
    while (!invoke<BOOL>(0x98A4EB5D89A0C952, hash) && t < 100) { scriptWait(10); t++; }
    if (invoke<BOOL>(0x98A4EB5D89A0C952, hash)) {
        Object obj = invoke<Object>(0x509D5878EB39E842, hash, x, y, z, true, true, false);
        invokeVoid(0x8E2530AA8ADA980E, obj, h);
        invokeVoid(0x428CA6DBD1094446, obj, true);
        invokeVoid(0xE532F5D78798DAAB, hash);
    }
}

void ScriptMain() {
    while (true) {
        scriptWait(0);
        Player player = invoke<Player>(0x4F8644AF03D0E0D6);
        Ped ped = invoke<Ped>(0xD80958FC74E988A6);
        if (!invoke<BOOL>(0x7239B21A38F536BA, ped)) continue;

        if (!blipsCreated) {
            Blip b = invoke<Blip>(0x5A039BB0BCA604B6, BASE_CENTER.x, BASE_CENTER.y, BASE_CENTER.z);
            invokeVoid(0xDF735600A4696DAF, b, 431);
            invokeVoid(0x03D7FB09E75D6B7E, b, 2);
            invokeVoid(0xD38744167B2FA257, b, 1.2f);
            invokeVoid(0xBE8BE4FE60E27B72, b, false);
            invokeVoid(0xF9113A30DE5C6670, (char*)"STRING");
            invokeVoid(0x6C188BE134E074AA, (char*)"ARMY BASE KURDISH");
            invokeVoid(0xBC38B49BCB83BC9B, b);

            Blip r = invoke<Blip>(0x46818D79B1F7499A, BASE_CENTER.x, BASE_CENTER.y, BASE_CENTER.z, 180.0f);
            invokeVoid(0x03D7FB09E75D6B7E, r, 2);
            invokeVoid(0x45FF974EEE1C8734, r, 100);
            blipsCreated = true;
        }

        Vector3 pPos = invoke<Vector3>(0x3FEF770D40960D5A, ped, true);
        float dist = invoke<float>(0xF1B760881820C952, pPos.x, pPos.y, pPos.z, BASE_CENTER.x, BASE_CENTER.y, BASE_CENTER.z, true);

        if (dist < 300.0f && !baseBuilt) {
            SpawnProp("prop_fnclink_02gate1", 1732.5f, 3304.0f, 40.2f, 15.0f);
            SpawnProp("prop_fnclink_02n", 1728.0f, 3308.0f, 40.2f, 105.0f);
            SpawnProp("prop_fnclink_02n", 1737.0f, 3308.0f, 40.2f, 105.0f);
            SpawnProp("prop_fnclink_02n", 1732.5f, 3312.5f, 40.2f, 15.0f);
            SpawnProp("prop_mb_sandblock_04", 1715.0f, 3255.0f, 40.2f, 15.0f);
            SpawnProp("prop_mb_sandblock_04", 1725.0f, 3258.0f, 40.2f, 15.0f);
            SpawnProp("prop_air_tower_01", 1710.0f, 3265.0f, 40.2f, 15.0f);
            baseBuilt = true;
            Notify("~g~ARMY BASE KURDISH~w~ drust kra!");
        }

        if (dist < 200.0f && invoke<int>(0xE28E54788CE8F12D, player) > 0) {
            invokeVoid(0x39FF19C64EF7DA5B, player, 0, false);
            invokeVoid(0xE0A7D1E497FFCD6F, player, false);
        }

        if (dist < 150.0f) {
            invokeVoid(0x28477EC23D892089, 1, GARAGE_POS.x, GARAGE_POS.y, GARAGE_POS.z - 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f, 3.0f, 1.0f, 0, 200, 0, 150, false, true, 2, false, (char*)0, (char*)0, false);
            float dGar = invoke<float>(0xF1B760881820C952, pPos.x, pPos.y, pPos.z, GARAGE_POS.x, GARAGE_POS.y, GARAGE_POS.z, true);
            if (dGar < 3.0f && invoke<BOOL>(0x580417101DDB492F, 0, 51)) {
                Hash vh = invoke<Hash>(0xD24D37CC275948CC, (char*)armyVehicles[vehIndex]);
                invokeVoid(0x963D27A58DF860AC, vh);
                int t = 0;
                while (!invoke<BOOL>(0x98A4EB5D89A0C952, vh) && t < 100) { scriptWait(10); t++; }
                if (invoke<BOOL>(0x98A4EB5D89A0C952, vh)) {
                    Vehicle v = invoke<Vehicle>(0xAF35D0D2583051B0, vh, GARAGE_POS.x, GARAGE_POS.y, GARAGE_POS.z, 195.0f, true, false);
                    invokeVoid(0xF75B0D629E1C063D, ped, v, -1);
                    invokeVoid(0xE532F5D78798DAAB, vh);
                    vehIndex = (vehIndex + 1) % 5;
                }
            }
        }

        if (GetAsyncKeyState(0x4A) & 1) {
            Ped peds[22]; peds[0] = 10;
            int count = invoke<int>(0x23F8F5FC7E8C4A6B, ped, peds, -1);
            for (int i = 0; i < count; i++) {
                Ped target = peds[i * 2 + 2];
                if (invoke<BOOL>(0x7239B21A38F536BA, target) && !invoke<BOOL>(0x3317DEDB88C95038, target, true)) {
                    Vector3 tPos = invoke<Vector3>(0x3FEF770D40960D5A, target, true);
                    if (invoke<float>(0xF1B760881820C952, pPos.x, pPos.y, pPos.z, tPos.x, tPos.y, tPos.z, true) < 4.0f) {
                        invokeVoid(0xF25DF915FA38C5F3, target, true);
                        invokeVoid(0x06843DA7060A026B, target, JAIL_CELL_POS.x, JAIL_CELL_POS.y, JAIL_CELL_POS.z, false, false, false, true);
                        invokeVoid(0x919BE13EED931959, target, -1);
                        Notify("~r~Zindani kra la ARMY BASE KURDISH!");
                        break;
                    }
                }
            }
        }

        if (GetAsyncKeyState(0x55) & 1) {
            Ped peds[22]; peds[0] = 10;
            int count = invoke<int>(0x23F8F5FC7E8C4A6B, ped, peds, -1);
            for (int i = 0; i < count; i++) {
                Ped target = peds[i * 2 + 2];
                if (invoke<BOOL>(0x7239B21A38F536BA, target)) {
                    Vector3 tPos = invoke<Vector3>(0x3FEF770D40960D5A, target, true);
                    if (invoke<float>(0xF1B760881820C952, JAIL_CELL_POS.x, JAIL_CELL_POS.y, JAIL_CELL_POS.z, tPos.x, tPos.y, tPos.z, true) < 6.0f) {
                        invokeVoid(0x06843DA7060A026B, target, JAIL_RELEASE_POS.x, JAIL_RELEASE_POS.y, JAIL_RELEASE_POS.z, false, false, false, true);
                        invokeVoid(0xAAA34F8A7CB32098, target);
                    }
                }
            }
            Notify("~g~Zindaniyakan azad kran!");
        }
    }
}

BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) scriptRegister(hInstance, ScriptMain);
    else if (reason == DLL_PROCESS_DETACH) scriptUnregister(hInstance);
    return TRUE;
}
