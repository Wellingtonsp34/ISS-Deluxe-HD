// controles.h : teclado, controle de Xbox (XInput) e qualquer outro controle USB/Bluetooth (DirectInput), para 2 jogadores, com troca de botoes
#pragma once
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <xinput.h>
#include <dinput.h>
#include <string>
#include <vector>

// ordem dos botoes do Super Nintendo no motor
enum { B_B, B_Y, B_SEL, B_STA, B_CIMA, B_BAIXO, B_ESQ, B_DIR, B_A, B_X, B_L, B_R, B_N };
static const wchar_t* NOME_B[B_N] = { L"B", L"Y", L"SELECT", L"START", L"CIMA", L"BAIXO", L"ESQUERDA", L"DIREITA", L"A", L"X", L"L", L"R" };

struct Pad { // um controle ligado, ja traduzido para 16 botoes + direcional
    bool xbox = false; int xi = -1; IDirectInputDevice8W* di = nullptr; GUID id{}; std::wstring nome; WORD vid = 0, pid = 0;
    unsigned botoes = 0;   // bit n = botao n do controle
    unsigned dir = 0;      // 1 cima 2 baixo 4 esquerda 8 direita
    bool vivo = true; float rx = 0, ry = 0; bool temR = false; // analogico direito (camera do replay); so vale depois de aparecer solto no meio, porque ha controle que nao tem
    void direito(double x, double y) { if (x * x + y * y < .06) temR = true; if (!temR || x * x + y * y < .05) x = y = 0; rx = (float)x; ry = (float)y; }
};

struct Controles {
    IDirectInput8W* di8 = nullptr; HWND jan = nullptr; std::vector<Pad> pads; std::wstring ini;
    int tecla[2][B_N]; int botX[B_N], botPS[B_N], botUSB[B_N]; // numero do botao de cada tipo de controle
    int dono[2] = { -1, -1 }; // qual controle cada jogador usa
    ULONGLONG proxima = 0;

    void padrao() {
        int t0[B_N] = { 'X', 'S', VK_RSHIFT, VK_RETURN, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'C', 'D', 'A', 'F' };
        int t1[B_N] = { VK_NUMPAD2, VK_NUMPAD4, VK_NUMPAD7, VK_NUMPAD9, 'I', 'K', 'J', 'L', VK_NUMPAD6, VK_NUMPAD8, VK_NUMPAD1, VK_NUMPAD3 };
        // Xbox: 0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 LT, 7 RT, 8 VIEW, 9 MENU ; mesma posicao dos dedos do Super Nintendo
        int x[B_N] = { 0, 2, 8, 9, -1, -1, -1, -1, 1, 3, 4, 5 };
        // PlayStation 4 e 5 no DirectInput: 0 quadrado, 1 X, 2 bolinha, 3 triangulo, 4 L1, 5 R1, 6 L2, 7 R2, 8 share, 9 options
        int p[B_N] = { 1, 0, 8, 9, -1, -1, -1, -1, 2, 3, 4, 5 };
        // controle USB comum (tipo PlayStation 2): 0 triangulo, 1 bolinha, 2 X, 3 quadrado
        int u[B_N] = { 2, 3, 8, 9, -1, -1, -1, -1, 1, 0, 4, 5 };
        memcpy(tecla[0], t0, sizeof t0); memcpy(tecla[1], t1, sizeof t1); memcpy(botX, x, sizeof x); memcpy(botPS, p, sizeof p); memcpy(botUSB, u, sizeof u);
    }
    void linha(const wchar_t* sec, int* v, bool grava) {
        for (int i = 0; i < B_N; i++) {
            if (v[i] < 0) continue; wchar_t t[16]; swprintf(t, 16, L"%d", v[i]);
            if (grava) WritePrivateProfileStringW(sec, NOME_B[i], t, ini.c_str());
            else { int n = GetPrivateProfileIntW(sec, NOME_B[i], v[i], ini.c_str()); if (n >= 0 && n < 256) v[i] = n; }
        }
    }
    void arquivo(bool grava) {
        linha(L"Teclado jogador 1", tecla[0], grava); linha(L"Teclado jogador 2", tecla[1], grava);
        linha(L"Controle Xbox", botX, grava); linha(L"Controle PlayStation", botPS, grava); linha(L"Controle USB comum", botUSB, grava);
    }
    void abre(HWND h, std::wstring arq) {
        jan = h; ini = arq; padrao(); if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES) arquivo(true); else arquivo(false);
        DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8W, (void**)&di8, nullptr); procura();
    }

    // aparelhos de Xbox aparecem tambem no DirectInput: o nome deles no Windows traz "IG_"
    static std::vector<DWORD> deXbox() {
        std::vector<DWORD> r; UINT n = 0; GetRawInputDeviceList(nullptr, &n, sizeof(RAWINPUTDEVICELIST)); if (!n) return r;
        std::vector<RAWINPUTDEVICELIST> l(n); n = GetRawInputDeviceList(l.data(), &n, sizeof(RAWINPUTDEVICELIST)); if (n == (UINT)-1) return r;
        for (UINT i = 0; i < n; i++) {
            if (l[i].dwType != RIM_TYPEHID) continue; wchar_t nm[512]; UINT t = 512; if ((int)GetRawInputDeviceInfoW(l[i].hDevice, RIDI_DEVICENAME, nm, &t) <= 0 || !wcsstr(nm, L"IG_")) continue;
            RID_DEVICE_INFO f; f.cbSize = sizeof f; t = sizeof f; if ((int)GetRawInputDeviceInfoW(l[i].hDevice, RIDI_DEVICEINFO, &f, &t) > 0) r.push_back(MAKELONG(f.hid.dwVendorId, f.hid.dwProductId));
        }
        return r;
    }
    struct Acha { Controles* c; std::vector<DWORD> xb; };
    static BOOL CALLBACK cadaUm(const DIDEVICEINSTANCEW* d, void* u) {
        Acha* a = (Acha*)u; for (DWORD x : a->xb) if (x == d->guidProduct.Data1) return DIENUM_CONTINUE;
        for (Pad& p : a->c->pads) if (!p.xbox && p.id == d->guidInstance) { p.vivo = true; return DIENUM_CONTINUE; }
        Pad p; p.id = d->guidInstance; p.nome = d->tszProductName; p.vid = LOWORD(d->guidProduct.Data1); p.pid = HIWORD(d->guidProduct.Data1);
        if (FAILED(a->c->di8->CreateDevice(d->guidInstance, &p.di, nullptr))) return DIENUM_CONTINUE;
        p.di->SetDataFormat(&c_dfDIJoystick2); p.di->SetCooperativeLevel(a->c->jan, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE); p.di->Acquire(); a->c->pads.push_back(p); return DIENUM_CONTINUE;
    }
    void procura() { // chamada ao abrir, quando o Windows avisa que ligaram algo, e de 2 em 2 segundos
        proxima = ~0ULL; /* procurar trava a tela uns 100 ms: so de novo quando o Windows avisa que ligaram ou tiraram algo */ for (Pad& p : pads) p.vivo = false;
        for (int i = 0; i < 4; i++) {
            XINPUT_CAPABILITIES c; if (XInputGetCapabilities(i, 0, &c) != ERROR_SUCCESS) continue; bool ja = false;
            for (Pad& p : pads) if (p.xbox && p.xi == i) ja = p.vivo = true;
            if (!ja) { Pad p; p.xbox = true; p.xi = i; p.nome = L"Controle Xbox"; pads.push_back(p); }
        }
        if (di8) { Acha a{ this, deXbox() }; di8->EnumDevices(DI8DEVCLASS_GAMECTRL, cadaUm, &a, DIEDFL_ATTACHEDONLY); }
        for (size_t i = 0; i < pads.size();) {
            if (pads[i].vivo) { i++; continue; } if (pads[i].di) { pads[i].di->Unacquire(); pads[i].di->Release(); }
            pads.erase(pads.begin() + i); for (int& d : dono) { if (d == (int)i) d = -1; else if (d > (int)i) d--; }
        }
        for (int j = 0; j < 2; j++) if (dono[j] < 0) for (int i = 0; i < (int)pads.size(); i++) if (dono[0] != i && dono[1] != i) { dono[j] = i; break; }
    }
    static unsigned eixo(double x, double y) { // analogico: vale como direcional, com zona morta
        if (x * x + y * y < .16) return 0; double a = .4142 * (fabs(x) > fabs(y) ? fabs(x) : fabs(y)); unsigned d = 0;
        if (y < -a) d |= 1; if (y > a) d |= 2; if (x < -a) d |= 4; if (x > a) d |= 8; return d;
    }
    void le(Pad& p) {
        p.botoes = p.dir = 0; p.rx = p.ry = 0;
        if (p.xbox) {
            XINPUT_STATE s; if (XInputGetState(p.xi, &s) != ERROR_SUCCESS) return; WORD b = s.Gamepad.wButtons;
            static const WORD M[10] = { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0, XINPUT_GAMEPAD_BACK, XINPUT_GAMEPAD_START };
            for (int i = 0; i < 10; i++) if (M[i] && (b & M[i])) p.botoes |= 1u << i;
            if (s.Gamepad.bLeftTrigger > 60) p.botoes |= 1u << 6; if (s.Gamepad.bRightTrigger > 60) p.botoes |= 1u << 7;
            if (b & XINPUT_GAMEPAD_LEFT_THUMB) p.botoes |= 1u << 10; if (b & XINPUT_GAMEPAD_RIGHT_THUMB) p.botoes |= 1u << 11;
            p.dir = (b & XINPUT_GAMEPAD_DPAD_UP ? 1 : 0) | (b & XINPUT_GAMEPAD_DPAD_DOWN ? 2 : 0) | (b & XINPUT_GAMEPAD_DPAD_LEFT ? 4 : 0) | (b & XINPUT_GAMEPAD_DPAD_RIGHT ? 8 : 0);
            p.dir |= eixo(s.Gamepad.sThumbLX / 32767., -s.Gamepad.sThumbLY / 32767.); p.direito(s.Gamepad.sThumbRX / 32767., -s.Gamepad.sThumbRY / 32767.);
        } else if (p.di) {
            DIJOYSTATE2 s; if (FAILED(p.di->Poll())) p.di->Acquire(); if (FAILED(p.di->GetDeviceState(sizeof s, &s))) return;
            for (int i = 0; i < 32; i++) if (s.rgbButtons[i] & 0x80) p.botoes |= 1u << i;
            DWORD v = s.rgdwPOV[0]; if (LOWORD(v) != 0xFFFF) { int k = ((v + 2250) / 4500) % 8; static const unsigned D[8] = { 1, 9, 8, 10, 2, 6, 4, 5 }; p.dir = D[k]; }
            p.dir |= eixo((s.lX - 32767.) / 32767., (s.lY - 32767.) / 32767.); p.direito((s.lZ - 32767.) / 32767., (s.lRz - 32767.) / 32767.);
        }
    }
    const int* mapa(const Pad& p) const { return p.xbox ? botX : p.vid == 0x054C ? botPS : botUSB; }
    unsigned jogador(int j, bool foco) { // botoes do Super Nintendo apertados agora por este jogador
        unsigned r = 0; if (!foco) return 0;
        for (int i = 0; i < B_N; i++) if (GetAsyncKeyState(tecla[j][i]) & 0x8000) r |= 1u << i;
        if (dono[j] >= 0 && dono[j] < (int)pads.size()) {
            const Pad& p = pads[dono[j]]; const int* m = mapa(p); for (int i = 0; i < B_N; i++) if (m[i] >= 0 && (p.botoes >> m[i] & 1)) r |= 1u << i;
            if (p.dir & 1) r |= 1u << B_CIMA; if (p.dir & 2) r |= 1u << B_BAIXO; if (p.dir & 4) r |= 1u << B_ESQ; if (p.dir & 8) r |= 1u << B_DIR;
        }
        if ((r >> B_CIMA & 1) && (r >> B_BAIXO & 1)) r &= ~(1u << B_CIMA | 1u << B_BAIXO); if ((r >> B_ESQ & 1) && (r >> B_DIR & 1)) r &= ~(1u << B_ESQ | 1u << B_DIR);
        return r;
    }
    void atualiza() { if (GetTickCount64() > proxima) procura(); for (Pad& p : pads) le(p); }
};
