// sons.h : torcida, bumbo, palmas, chute e carrinho em alta qualidade. Olha os 8 canais do chip de som a cada quadro: quando um deles toca um som conhecido,
// cala aquele canal e toca a gravacao nova no mesmo instante, com o mesmo tom, volume e lado
#pragma once
#include <xaudio2.h>
#include <map>
#include <string>
#include <vector>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <algorithm>
struct Sons {
    struct Som { std::vector<short> d; int ref = 4096; bool cont = false; float g = 1; }; std::map<std::string, Som> S; struct Canal { IXAudio2SourceVoice* v = nullptr; const Som* s = nullptr; int env = 0, solta = 0, src = -1; float pico = 0; } C[8]; IXAudio2* x = nullptr; int modo = 0 /* 0 novos, 1 originais */, campo = 0, npasso = 0; std::map<std::string, int> uso;
    bool abre(IXAudio2* X, const std::wstring& pasta) { x = X; FILE* f = x ? _wfopen((pasta + L"sons.txt").c_str(), L"r") : nullptr; if (!f) return false; char n[16]; int r, c; float g; while (fscanf(f, "%15s %d %d %f", n, &r, &c, &g) == 4) { FILE* w = _wfopen((pasta + std::wstring(n, n + strlen(n)) + L".wav").c_str(), L"rb"); if (!w) continue; Som s; s.ref = r; s.cont = c != 0; s.g = g; unsigned char h[12]; bool ok = fread(h, 1, 12, w) == 12; while (ok && fread(h, 1, 8, w) == 8) { unsigned t; memcpy(&t, h + 4, 4); if (!memcmp(h, "data", 4)) { s.d.resize(t / 2); s.d.resize(fread(s.d.data(), 2, t / 2, w) & ~1u); break; } fseek(w, t + (t & 1), SEEK_CUR); } fclose(w); if (s.d.size() > 960) S[n] = std::move(s); } fclose(f);
        WAVEFORMATEX w{ WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0 }; for (Canal& q : C) if (FAILED(x->CreateSourceVoice(&q.v, &w, 0, 8.f))) return false; return !S.empty(); }
    void para(Canal& q) { if (q.s) { q.v->Stop(); q.v->FlushSourceBuffers(); q.s = nullptr; } }
    // devolve quais canais do som antigo ficam calados
    int passo(const unsigned char* s, bool jogo, int musica, float vol) { npasso++; if (!s || S.empty()) return 0; const unsigned char* r = s + 65536 + 164; for (int c = 0; c < 8; c++) if (r[c * 16 + 4] == 23 && r[c * 16 + 8]) campo = 90; if (jogo) campo = 90; else if (campo) campo--; bool vale = modo == 0 && campo; int cala = 0; float mv = (r[0x0C] & 127) / 128.f * .875f * vol;
        for (int c = 0; c < 8; c++) { Canal& q = C[c]; const unsigned char* g = r + c * 16; int src = g[4], tom = g[2] | (g[3] & 63) << 8, env = g[8]; const Som* n = nullptr; if (vale && !(musica >> c & 1) && c != 5 && !(src == 1 && tom > 2600)) { auto i = S.find(src == 19 && tom < 900 ? "19b" : std::to_string(src)); if (i != S.end()) n = &i->second; } bool outro = !n;
            if (outro) { para(q); q.env = env; q.src = src; if (vale && !(musica >> c & 1) && c != 5 && !env) cala |= 1 << c; continue; } cala |= 1 << c; float a = (float)(signed char)g[0], b = (float)(signed char)g[1]; a = fabsf(a) / 128; b = fabsf(b) / 128; bool ataca = env && (!q.env || src != q.src || env > q.env + 34);
            if (env && (q.s != n || (ataca && !n->cont))) { para(q); XAUDIO2_BUFFER u{}; u.AudioBytes = (UINT32)n->d.size() * 2; u.pAudioData = (const BYTE*)n->d.data(); if (n->cont) { u.LoopCount = XAUDIO2_LOOP_INFINITE; u.PlayBegin = (UINT32)((n->d.size() / 2) * ((c * 37 % 97) / 97.f)); } else u.Flags = XAUDIO2_END_OF_STREAM; q.v->SetVolume(0); q.v->SetFrequencyRatio(std::min(8.f, tom / (float)n->ref)); if (SUCCEEDED(q.v->SubmitSourceBuffer(&u)) && SUCCEEDED(q.v->Start())) { q.s = n; q.pico = 0; char t[8]; snprintf(t, 8, "%d%s", src, n->ref == 567 ? "b" : ""); uso[t]++; } }
            if (q.s) { float e = env / 127.f; if (!n->cont) { q.pico = std::max(q.pico, e); e = q.pico; if (!env && ++q.solta > 40) { para(q); } else if (env) q.solta = 0; } else { q.v->SetFrequencyRatio(std::min(8.f, std::max(.05f, tom / (float)n->ref))); if (!env && ++q.solta > 6) para(q); else if (env) q.solta = 0; } if (q.s && (env || n->cont)) q.v->SetVolume((a + b) * .5f * e * n->g * mv); }
            q.env = env; q.src = src; }
        return cala; }
};
