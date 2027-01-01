// musica.h : musicas novas. A memoria de som diz qual musica o jogo toca (0x2C) e se ela esta tocando (0xD0-0xDA); a nova entra no mesmo instante,
// os canais 1 a 6 da antiga ficam mudos e os bipes (canais 7 e 8) continuam os do jogo
#pragma once
#include <xaudio2.h>
#include <map>
#include <string>
#include <vector>
struct Musica {
    struct Faixa { std::vector<short> d; float g = 1; }; std::map<int, Faixa> F; IXAudio2* x = nullptr; IXAudio2SourceVoice* v = nullptr; int atual = 0, modo = 0; /* 0 nova, 1 original */ float vol = 1, geral = 1; bool mudo = false; std::string reg; int npasso = 0;
    bool abre(IXAudio2* X, const std::wstring& pasta) { x = X; if (!x) return false; static const struct { int b; float g; } T[] = { { 85, .60f }, { 87, .74f }, { 86, .74f }, { 95, .66f }, { 89, .60f }, { 88, .50f }, { 90, .58f }, { 96, .92f }, { 84, .89f } };
        for (auto& t : T) { FILE* f = _wfopen((pasta + std::to_wstring(t.b) + L".wav").c_str(), L"rb"); if (!f) continue; unsigned char c[12]; bool ok = fread(c, 1, 12, f) == 12 && !memcmp(c, "RIFF", 4); while (ok && fread(c, 1, 8, f) == 8) { unsigned n; memcpy(&n, c + 4, 4); if (!memcmp(c, "data", 4)) { Faixa& a = F[t.b]; a.g = t.g; a.d.resize(n / 2); a.d.resize(fread(a.d.data(), 2, n / 2, f) & ~1u); break; } fseek(f, n + (n & 1), SEEK_CUR); } fclose(f); }
        WAVEFORMATEX w{ WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0 }; return SUCCEEDED(x->CreateSourceVoice(&v, &w)) && !F.empty(); }
    // a da abertura (84) toca uma vez so, e a ultima nota termina sozinha
    int ini = 0; bool cauda = false; void corta() { if (atual || cauda) { v->Stop(); v->FlushSourceBuffers(); } atual = 0; cauda = false; } void para() { if (atual == 84 && npasso - ini > 2540) { atual = 0; cauda = true; } else if (atual) corta(); }
    // s = memoria de som. Um banco so conta quando os seis ponteiros da musica apontam para ele
    void passo(const unsigned char* s) { npasso++; if (!s || !v) return; int b = s[0x2C]; bool toca = modo == 0; for (int i = 0; i < 6 && toca; i++) toca = s[0xD0 + i * 2] == b; auto it = F.find(b); if (it == F.end() || it->second.d.empty()) toca = false;
        if (!toca) { para(); mudo = false; return; } mudo = true; if (atual == b) return; corta(); ini = npasso; Faixa& a = it->second; XAUDIO2_BUFFER q{}; q.AudioBytes = (UINT32)a.d.size() * 2; q.pAudioData = (const BYTE*)a.d.data(); q.LoopCount = b == 84 ? 0 : XAUDIO2_LOOP_INFINITE; v->SetVolume(a.g * geral); if (SUCCEEDED(v->SubmitSourceBuffer(&q)) && SUCCEEDED(v->Start())) { atual = b; char t[40]; snprintf(t, 40, "%d@%.2f ", b, npasso / 60.1f); reg += t; } else mudo = false; }
};
