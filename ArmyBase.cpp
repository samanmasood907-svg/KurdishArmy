#include <windows.h>
#include <vector>
#include <string>
#include <fstream>
#include <cstring>
#include <cstdio>

typedef unsigned long DWORD;
typedef int Ped; typedef int Player; typedef int Vehicle;
typedef int Object; typedef int Blip; typedef int Hash;

extern "C" {
    __declspec(dllimport) void scriptRegister(HMODULE m, void(*fn)());
    __declspec(dllimport) void scriptUnregister(HMODULE m);
    __declspec(dllimport) void scriptWait(DWORD ms);
    __declspec(dllimport) void nativeInit(unsigned long long h);
    __declspec(dllimport) void nativePush64(unsigned long long v);
    __declspec(dllimport) unsigned long long* nativeCall();
}

#pragma pack(push, 1)
struct Vec3 { float x; DWORD _px; float y; DWORD _py; float z; DWORD _pz; };
#pragma pack(pop)

template <typename T>
unsigned long long u64(T v) {
    unsigned long long r = 0;
    std::memcpy(&r, &v, sizeof(T) < 8 ? sizeof(T) : 8);
    return r;
}

template <typename T, typename... Args>
T callN(unsigned long long h, Args... a) {
    nativeInit(h);
    int d[] = { 0, ((void)(nativePush64(u64(a))), 0)... };
    (void)d;
    return *reinterpret_cast<T*>(nativeCall());
}

template <typename... Args>
void callV(unsigned long long h, Args... a) {
    nativeInit(h);
    int d[] = { 0, ((void)(nativePush64(u64(a))), 0)... };
    (void)d;
    nativeCall();
}

bool IsArmyRole() {
    std::ifstream f("shadaxu_role.txt");
    int r = -1;
    if (f.is_open()) { f >> r; f.close(); }
    return (r == 6 || r == 7 || r == 8);
}
const float BX = 1747.0f, BY = 3273.0f, BZ = 41.1f;
// کۆردیناتی دەرگای سەرەکی ڕێک لە قەراغی جادەکە (Panorama Drive) بەبێ ئەوەی بێتە سەر قیرەکە
const float GX_GATE = 1712.5f, GY_GATE = 3282.0f, GZ_GATE = 40.1f;
const float JX = 1732.5f, JY = 3308.0f, JZ = 41.2f;
const float RX = 1732.5f, RY = 3295.0f, RZ = 41.2f;

bool built = false, blips = false, armyMenu = false;
int page = 0, sel = 0, actionType = 0, chosenTargetIdx = 0;
float gateOffset = 0.0f;
Object mainGate = 0;
ULONGLONG navT = 0, jailEnd = 0;
bool wasA = false, wasX = false;

struct NearTarget { Ped ped; Player playerId; std::string label; };
std::vector<NearTarget> nearList;
const int jailMins[] = { 5, 10, 15, 20, 25 };

void Box2D(float x, float y, float w, float h, int r, int g, int b, int a) {
    callV(0x3A618A217E5154F0, x, y, w, h, r, g, b, a);
}

void Text2D(const char* t, float x, float y, float sc, int r, int g, int b, bool c) {
    callV(0x66E0276CC5F6B9DA, 4);
    callV(0x07C837F9A01C34C9, sc, sc);
    callV(0xBE6B23FFA53FB442, r, g, b, 255);
    callV(0xC02F4DBFB51D988B, c ? 1 : 0);
    callV(0x25FBB336DF1804CB, "STRING");
    callV(0x6C188BE134E074AA, t);
    callV(0xCD015E5BB0D96A57, x, y);
}

void Msg(const char* t) {
    callV(0x202709F4C58A0424, "STRING");
    callV(0x6C188BE134E074AA, t);
    callN<int>(0x2ED7843F8F801023, 0, 0);
}

void DrawQuad3D(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3, float x4, float y4, float z4, int r, int g, int b) {
    callV(0xAC26716048436851, x1, y1, z1, x2, y2, z2, x3, y3, z3, r, g, b, 255);
    callV(0xAC26716048436851, x1, y1, z1, x3, y3, z3, x4, y4, z4, r, g, b, 255);
    callV(0xAC26716048436851, x3, y3, z3, x2, y2, z2, x1, y1, z1, r, g, b, 255);
    callV(0xAC26716048436851, x4, y4, z4, x3, y3, z3, x1, y1, z1, r, g, b, 255);
}

Object PutObj(const char* m, float x, float y, float z, float h, bool freeze) {
    Hash hs = callN<Hash>(0xD24D37CC275948CC, m);
    callV(0x963D27A58DF860AC, hs);
    for (int i = 0; i < 80 && !callN<int>(0x98A4EB5D89A0C952, hs); i++) scriptWait(10);
    Object o = 0;
    if (callN<int>(0x98A4EB5D89A0C952, hs)) {
        o = callN<Object>(0x509D5878EB39E842, hs, x, y, z, 1, 1, 0);
        callV(0x8E2530AA8ADA980E, o, h);
        if (freeze) callV(0x428CA6DBD1094446, o, 1);
        callV(0xE532F5D78798DAAB, hs);
    }
    return o;
}
void BuildKurdishBase() {
    if (built) return;
    // دیواری کۆنکرێتیی بەرز بە دەوری سەربازگەکەدا (بە جێهێشتنی دەروازەی قەراغ شەقامەکە)
    for (int i = 0; i <= 10; i++) {
        PutObj("prop_const_fence02b", 1716.0f + (i * 8.5f), 3252.0f, 40.0f, 15.0f, true);
        PutObj("prop_const_fence02b", 1716.0f + (i * 8.5f), 3328.0f, 40.0f, 15.0f, true);
    }
    for (int j = 0; j <= 8; j++) {
        // لای ڕۆژئاوا (قەراغ جادەکە): تەنها شوێنی دەرگاکە بە کراوەیی دەهێڵێتەوە
        if (j != 3 && j != 4) PutObj("prop_const_fence02b", 1712.5f, 3254.0f + (j * 8.5f), 40.0f, 105.0f, true);
        PutObj("prop_const_fence02b", 1800.0f, 3254.0f + (j * 8.5f), 40.0f, 105.0f, true);
    }
    // دەرگای سەرەکی لە قەراغی جادەکە
    mainGate = PutObj("prop_gate_prison_01", GX_GATE, GY_GATE, GZ_GATE, 105.0f, true);

    // تاوەری چاودێری و کیسی لم لە تەنیشت دەروازەکە
    PutObj("prop_air_tower_01", 1718.0f, 3272.0f, 40.1f, 105.0f, true);
    PutObj("prop_mb_sandblock_04", 1715.0f, 3275.0f, 40.1f, 105.0f, true);
    PutObj("prop_mb_sandblock_04", 1715.0f, 3292.0f, 40.1f, 105.0f, true);

    // ژووری زیندانی کۆنکرێتی و قفڵدراو لە ناو سەربازگەکە
    PutObj("prop_const_fence02b", 1732.5f, 3304.0f, 40.1f, 15.0f, true);
    PutObj("prop_const_fence02b", 1728.0f, 3308.5f, 40.1f, 105.0f, true);
    PutObj("prop_const_fence02b", 1737.0f, 3308.5f, 40.1f, 105.0f, true);
    PutObj("prop_const_fence02b", 1732.5f, 3313.0f, 40.1f, 15.0f, true);

    built = true;
    Msg("~g~ARMY BASE KURDISH~w~ drust kra!");
}

void DrawKurdistanFlag3D() {
    // ئاڵای کوردستانی پان و پڕ لەسەر دیواری تەنیشت دەروازەکە (سوور، سپی، خۆری زەرد، سەوز)
    float x = 1712.2f, y1 = 3272.5f, y2 = 3278.5f, z = 42.2f;
    DrawQuad3D(x, y1, z + 1.4f, x, y2, z + 1.4f, x, y2, z + 2.1f, x, y1, z + 2.1f, 220, 20, 20);
    DrawQuad3D(x, y1, z + 0.7f, x, y2, z + 0.7f, x, y2, z + 1.4f, x, y1, z + 1.4f, 255, 255, 255);
    DrawQuad3D(x, y1, z, x, y2, z, x, y2, z + 0.7f, x, y1, z + 0.7f, 20, 170, 40);
    // خۆری زەرد لە ناوەڕاستی ئاڵاکە
    callV(0x28477EC23D892089, 28, x - 0.1f, (y1 + y2) * 0.5f, z + 1.05f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.45f, 0.45f, 0.45f, 255, 200, 0, 255, 0, 0, 2, 0, (char*)0, (char*)0, 0);
}

void ScanNearby(Ped me, Vec3 p) {
    nearList.clear();
    for (int i = 0; i < 32; i++) {
        if (i == callN<Player>(0x4F8644AF03D0E0D6)) continue;
        if (callN<int>(0xB8DFD30D6973E135, i)) {
            Ped tp = callN<Ped>(0x43A66C31C68491C0, i);
            if (callN<int>(0x7239B21A38F536BA, tp)) {
                Vec3 c = callN<Vec3>(0x3FEF770D40960D5A, tp, 1);
                float d = callN<float>(0xF1B760881820C952, p.x, p.y, p.z, c.x, c.y, c.z, 1);
                if (d < 10.0f) {
                    const char* nm = callN<const char*>(0x6D0DE6A7B5DA71F8, i);
                    char buf[64]; std::snprintf(buf, sizeof(buf), "%s (%.1fm)", nm ? nm : "Player", d);
                    nearList.push_back({ tp, i, buf });
                }
            }
        }
    }
    Ped peds[22]; peds[0] = 10;
    int cnt = callN<int>(0x23F8F5FC7E8C4A6B, me, peds, -1);
    for (int i = 0; i < cnt; i++) {
        Ped tp = peds[i * 2 + 2];
        if (callN<int>(0x7239B21A38F536BA, tp) && !callN<int>(0x3317DEDB88C95038, tp, 1) && !callN<int>(0x12534C348C6CB68B, tp)) {
            Vec3 c = callN<Vec3>(0x3FEF770D40960D5A, tp, 1);
            float d = callN<float>(0xF1B760881820C952, p.x, p.y, p.z, c.x, c.y, c.z, 1);
            if (d < 8.0f) {
                char buf[64]; std::snprintf(buf, sizeof(buf), "Hawlati %d (%.1fm)", i + 1, d);
                nearList.push_back({ tp, -1, buf });
            }
        }
    }
}

void ExecuteJailOrDisarm(NearTarget t, int mins) {
    callV(0xF25DF915FA38C5F3, t.ped, 1);
    if (actionType == 1) { Msg("~g~Chakakani le wargrtrawa!"); return; }
    Vec3 c = callN<Vec3>(0x3FEF770D40960D5A, t.ped, 1);
    if (t.playerId != -1) PutObj("prop_cs_burger_01", c.x, c.y, c.z + 1.5f, (float)(mins * 10), false);
    else { callV(0x06843DA7060A026B, t.ped, JX, JY, JZ, 0, 0, 0, 1); callV(0x919BE13EED931959, t.ped, -1); }
    char m[64]; std::snprintf(m, sizeof(m), "~r~Zindani kra bo %d xulak!", mins); Msg(m);
}
void DrawArmyUI() {
    float cx = 0.22f, cy = 0.45f, w = 0.28f, h = 0.36f;
    Box2D(cx, cy, w + 0.006f, h + 0.008f, 40, 160, 60, 240);
    Box2D(cx, cy, w, h, 10, 15, 12, 240);
    Box2D(cx, cy - 0.145f, w, 0.045f, 30, 110, 45, 255);
    Text2D("ARMY BASE KURDISH", cx, cy - 0.160f, 0.42f, 255, 255, 255, true);

    std::vector<std::string> rows;
    if (page == 0) rows = { "DASTGIR KRDN (Zindani)", "CHAK WARGRTNAWA", "AZAD KRDN LA ZINDAN" };
    else if (page == 1) {
        for (auto& x : nearList) rows.push_back(x.label);
        if (rows.empty()) rows.push_back("Kas le nzik niya!");
    } else {
        for (int m : jailMins) rows.push_back(std::to_string(m) + " XULAK");
    }

    for (int i = 0; i < (int)rows.size() && i < 6; i++) {
        float y = (cy - 0.085f) + (i * 0.042f);
        if (i == sel) Box2D(cx, y, w - 0.02f, 0.036f, 45, 150, 65, 240);
        else Box2D(cx, y, w - 0.02f, 0.036f, 20, 28, 22, 200);
        Text2D(rows[i].c_str(), cx, y - 0.013f, 0.36f, 255, 255, 255, true);
    }
    Text2D("[DOWN] Xwarawa | [A] Halbzhara | [X] Garawa", cx, cy + 0.150f, 0.26f, 150, 255, 150, true);
}

void ScriptMain() {
    scriptWait(2000);
    while (true) {
        scriptWait(0);
        Ped me = callN<Ped>(0xD80958FC74E988A6);
        if (!callN<int>(0x7239B21A38F536BA, me)) continue;
        Vec3 p = callN<Vec3>(0x3FEF770D40960D5A, me, 1);
        ULONGLONG now = GetTickCount64();

        if (!blips) {
            Blip b = callN<Blip>(0x5A039BB0BCA604B6, BX, BY, BZ);
            callV(0xDF735600A4696DAF, b, 431); callV(0x03D7FB09E75D6B7E, b, 2);
            callV(0xD38744167B2FA257, b, 1.3f); callV(0xBE8BE4FE60E27B72, b, 0);
            callV(0x234CDD44D996FD9A, b, 1);
            callV(0xF9113A30DE5C6670, "STRING"); callV(0x6C188BE134E074AA, "ARMY BASE KURDISH");
            callV(0xBC38B49BCB83BC9B, b);
            Blip r = callN<Blip>(0x46818D79B1F7499A, BX, BY, BZ, 180.0f);
            callV(0x03D7FB09E75D6B7E, r, 2); callV(0x45FF974EEE1C8734, r, 100);
            blips = true;
        }

        float distBase = callN<float>(0xF1B760881820C952, p.x, p.y, p.z, BX, BY, BZ, 1);
        if (distBase < 300.0f) {
            if (!built) BuildKurdishBase();
            DrawKurdistanFlag3D();
            if (mainGate != 0 && callN<int>(0x7239B21A38F536BA, mainGate)) {
                float dg = callN<float>(0xF1B760881820C952, p.x, p.y, p.z, GX_GATE, GY_GATE, GZ_GATE, 1);
                bool shouldOpen = (IsArmyRole() && dg < 14.0f);
                if (shouldOpen && gateOffset < 9.5f) gateOffset += 0.25f;
                else if (!shouldOpen && gateOffset > 0.0f) gateOffset -= 0.25f;
                callV(0x06843DA7060A026B, mainGate, GX_GATE - (gateOffset * 0.26f), GY_GATE + gateOffset, GZ_GATE, 0, 0, 0, 0);
            }
        }

        Hash sigH = callN<Hash>(0xD24D37CC275948CC, "prop_cs_burger_01");
        Object sig = callN<Object>(0xE143FA2249364369, p.x, p.y, p.z, 3.0f, sigH, 0, 0, 1);
        if (callN<int>(0x7239B21A38F536BA, sig) && jailEnd == 0) {
            float hd = callN<float>(0xE83D4F9BA2A38914, sig);
            int m = (int)(hd / 10.0f);
            if (m >= 5 && m <= 25) {
                jailEnd = now + (ULONGLONG)m * 60000ULL;
                callV(0x06843DA7060A026B, me, JX, JY, JZ, 0, 0, 0, 1);
                callV(0x539E0AE3E6634B9F, &sig);
            }
        }

        if (jailEnd > 0) {
            if (now < jailEnd) {
                callV(0xF25DF915FA38C5F3, me, 1);
                callV(0xADF692B254977C0C, me, 0xA2719263, 1);
                callV(0xFE99B66D079CF6BC, 0, 24, 1); callV(0xFE99B66D079CF6BC, 0, 25, 1);
                callV(0xFE99B66D079CF6BC, 0, 37, 1); callV(0xFE99B66D079CF6BC, 0, 140, 1);
                if (callN<float>(0xF1B760881820C952, p.x, p.y, p.z, JX, JY, JZ, 1) > 4.5f)
                    callV(0x06843DA7060A026B, me, JX, JY, JZ, 0, 0, 0, 1);
                int rem = (int)((jailEnd - now) / 1000ULL) + 1;
                char tb[64]; std::snprintf(tb, sizeof(tb), "KATI ZINDAN: %02d:%02d", rem / 60, rem % 60);
                Box2D(0.50f, 0.12f, 0.26f, 0.045f, 180, 15, 20, 230);
                Text2D(tb, 0.50f, 0.105f, 0.42f, 255, 255, 255, true);
            } else {
                jailEnd = 0;
                callV(0x06843DA7060A026B, me, RX, RY, RZ, 0, 0, 0, 1);
                Msg("~g~Kati zindanakat tawaw bw, azad krayt!");
            }
        }

        if (IsArmyRole() && (GetAsyncKeyState(0x74) & 1)) {
            armyMenu = !armyMenu; page = 0; sel = 0; wasA = false; wasX = false;
        }

        if (armyMenu && IsArmyRole()) {
            callV(0xFE99B66D079CF6BC, 0, 21, 1); callV(0xFE99B66D079CF6BC, 0, 22, 1);
            callV(0xFE99B66D079CF6BC, 0, 173, 1);
            DrawArmyUI();

            int maxR = (page == 0) ? 3 : (page == 1 ? (nearList.empty() ? 1 : (int)nearList.size()) : 5);
            bool aDn = callN<int>(0xE2587F8CBBD87B1D, 0, 21) != 0;
            bool xDn = callN<int>(0xE2587F8CBBD87B1D, 0, 22) != 0;

            if (!aDn && !wasA && (now - navT > 180)) {
                if (callN<int>(0x91AEF906BCA88877, 0, 173) || (GetAsyncKeyState(VK_DOWN) & 1)) {
                    sel = (sel + 1) % maxR; navT = now;
                }
            }
            if (wasX && !xDn) {
                if (page > 0) { page--; sel = 0; }
                else armyMenu = false;
            }
            if (wasA && !aDn) {
                if (page == 0) {
                    if (sel == 2) {
                        Ped peds[22]; peds[0] = 10;
                        int cnt = callN<int>(0x23F8F5FC7E8C4A6B, me, peds, -1);
                        for (int i = 0; i < cnt; i++) {
                            Ped tg = peds[i * 2 + 2];
                            Vec3 tp = callN<Vec3>(0x3FEF770D40960D5A, tg, 1);
                            if (callN<float>(0xF1B760881820C952, JX, JY, JZ, tp.x, tp.y, tp.z, 1) < 6.0f) {
                                callV(0x06843DA7060A026B, tg, RX, RY, RZ, 0, 0, 0, 1);
                                callV(0xAAA34F8A7CB32098, tg);
                            }
                        }
                        Msg("~g~Zindaniyakan azad kran!"); armyMenu = false;
                    } else {
                        actionType = sel; ScanNearby(me, p); page = 1; sel = 0;
                    }
                } else if (page == 1 && !nearList.empty()) {
                    chosenTargetIdx = sel;
                    if (actionType == 1) { ExecuteJailOrDisarm(nearList[chosenTargetIdx], 0); armyMenu = false; }
                    else { page = 2; sel = 0; }
                } else if (page == 2) {
                    ExecuteJailOrDisarm(nearList[chosenTargetIdx], jailMins[sel]);
                    armyMenu = false;
                }
                navT = now + 200;
            }
            wasA = aDn; wasX = xDn;
        }
    }
}

BOOL APIENTRY DllMain(HMODULE h, DWORD r, LPVOID p) {
    if (r == DLL_PROCESS_ATTACH) scriptRegister(h, ScriptMain);
    else if (r == DLL_PROCESS_DETACH) scriptUnregister(h);
    return TRUE;
}
