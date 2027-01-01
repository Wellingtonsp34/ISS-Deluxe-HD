// saida.h : ultimo passo do som. Quando narracao, torcida, musica e jogo somam demais, abaixa por um instante em vez de estourar (sem chiado). Em teste, grava o que saiu
#pragma once
#include <xaudio2.h>
#include <xapo.h>
#include <vector>
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>
struct Limita : IXAPO {
    LONG r = 1; UINT32 ch = 2; float sr = 48000; std::vector<float> d; size_t p = 0; float g = 1, alvo = 1, menor = 1, soma = 0; int segura = 0; long cortes = 0; FILE* f = nullptr; static constexpr int L = 120;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i, void** o) override { if (IsEqualIID(i, __uuidof(IUnknown)) || IsEqualIID(i, __uuidof(IXAPO))) { *o = this; AddRef(); return S_OK; } *o = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&r); } ULONG STDMETHODCALLTYPE Release() override { return InterlockedDecrement(&r); }
    HRESULT STDMETHODCALLTYPE GetRegistrationProperties(XAPO_REGISTRATION_PROPERTIES** o) override { auto q = (XAPO_REGISTRATION_PROPERTIES*)CoTaskMemAlloc(sizeof(XAPO_REGISTRATION_PROPERTIES)); if (!q) return E_OUTOFMEMORY; memset(q, 0, sizeof *q); wcscpy(q->FriendlyName, L"Limita"); q->MajorVersion = 1; q->Flags = 1 | 2 | 4 | 8 | 16; q->MinInputBufferCount = q->MaxInputBufferCount = q->MinOutputBufferCount = q->MaxOutputBufferCount = 1; *o = q; return S_OK; }
    HRESULT STDMETHODCALLTYPE IsInputFormatSupported(const WAVEFORMATEX*, const WAVEFORMATEX* q, WAVEFORMATEX** s) override { if (s) *s = nullptr; return q && q->wBitsPerSample == 32 ? S_OK : (HRESULT)0x88970001L; }
    HRESULT STDMETHODCALLTYPE IsOutputFormatSupported(const WAVEFORMATEX* a, const WAVEFORMATEX* q, WAVEFORMATEX** s) override { return IsInputFormatSupported(a, q, s); }
    HRESULT STDMETHODCALLTYPE Initialize(const void*, UINT32) override { return S_OK; } void STDMETHODCALLTYPE Reset() override { std::fill(d.begin(), d.end(), 0.f); g = alvo = 1; }
    HRESULT STDMETHODCALLTYPE LockForProcess(UINT32, const XAPO_LOCKFORPROCESS_BUFFER_PARAMETERS* a, UINT32, const XAPO_LOCKFORPROCESS_BUFFER_PARAMETERS*) override { ch = a->pFormat->nChannels; sr = (float)a->pFormat->nSamplesPerSec; d.assign(L * ch, 0.f); p = 0; return S_OK; } void STDMETHODCALLTYPE UnlockForProcess() override {}
    void STDMETHODCALLTYPE Process(UINT32, const XAPO_PROCESS_BUFFER_PARAMETERS* a, UINT32, XAPO_PROCESS_BUFFER_PARAMETERS* b, BOOL on) override { const float* x = (const float*)a->pBuffer; float* y = (float*)b->pBuffer; const UINT32 n = a->ValidFrameCount; const bool mudo = a->BufferFlags == XAPO_BUFFER_SILENT; static std::vector<short> w; if (f) w.clear(); const float solta = 1 - expf(-1 / (sr * .12f)), desce = 1 - expf(-6.f / L);
        for (UINT32 i = 0; i < n; i++) { float pk = 0; float t[16]; const UINT32 c_ = std::min(ch, 16u); for (UINT32 c = 0; c < c_; c++) { t[c] = mudo ? 0 : x[i * ch + c]; pk = std::max(pk, fabsf(t[c])); } const float q = pk > .96f ? .96f / pk : 1; if (pk > soma) soma = pk; if (q < alvo) alvo = q, segura = L; else if (segura > 0) segura--; else alvo += (std::min(1.f, q) - alvo) * solta; g += (alvo - g) * (alvo < g ? desce : solta); if (g < menor) menor = g; if (q < 1) cortes++;
            for (UINT32 c = 0; c < c_; c++) { float& z = d[p * ch + c]; const float v = on ? z * g : t[c]; z = t[c]; y[i * ch + c] = std::clamp(v, -1.f, 1.f); if (f && c < 2) w.push_back((short)(y[i * ch + c] * 32767)); } p = p + 1 == (size_t)L ? 0 : p + 1; }
        b->ValidFrameCount = n; b->BufferFlags = XAPO_BUFFER_VALID; if (f) fwrite(w.data(), 2, w.size(), f); }
    UINT32 STDMETHODCALLTYPE CalcInputFrames(UINT32 n) override { return n; } UINT32 STDMETHODCALLTYPE CalcOutputFrames(UINT32 n) override { return n; }
    bool poe(IXAudio2MasteringVoice* m) { XAUDIO2_VOICE_DETAILS q{}; m->GetVoiceDetails(&q); if (!q.InputChannels || q.InputChannels > 16) return false; XAUDIO2_EFFECT_DESCRIPTOR e{ this, TRUE, q.InputChannels }; XAUDIO2_EFFECT_CHAIN k{ 1, &e }; return SUCCEEDED(m->SetEffectChain(&k)); }
};
