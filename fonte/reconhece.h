// reconhece.h : le a memoria do jogo original a cada passo e diz quem esta em campo, em que pose e onde. As pecas do jogo sao lidas da ROM de quem joga na hora; aqui nao vai nada do cartucho
#pragma once
#include <string.h>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>
typedef unsigned char u8;

struct Obj { int x, y, hf, vf, t, pri, pal, tam; };
struct Estado {
    // estadio de verdade: 3 pontos da tabela que o jogo carrega para cada um (0x1FA2 e so a escolha padrao). Nos penaltis, 0x86.
    int est() const { static const unsigned char T[8][3] = { { 106, 109, 107 }, { 115, 124, 144 }, { 186, 189, 6 }, { 80, 84, 239 }, { 101, 99, 16 }, { 9, 7, 7 }, { 5, 8, 18 }, { 96, 100, 112 } }; for (int k = 0; k < 8; k++) if (ram[0x1A040] == T[k][0] && ram[0x1A046] == T[k][1] && ram[0x1A0D6] == T[k][2]) return k; if (ram[0x86] < 8 && ram[0x86] == ram[0x154C]) return ram[0x86]; return ram[0x1FA2] & 7; }
     const u8 *ppu = 0, *vra = 0, *ram = 0, *fil = 0, *snd = 0, *dma = 0; unsigned short cg[256]; Obj o[128]; int bx = 0, by = 0; bool temBG = false; int pix(const Obj& o, int x, int y) const { int n = o.tam ? 16 : 8, a = o.hf ? n - 1 - x : x, b = o.vf ? n - 1 - y : y, t = (o.t & 0x1F0) + (b >> 3) * 16 + ((o.t + (a >> 3)) & 15), q = 0xC000 + (t & 511) * 32 + (b & 7) * 2, s = 7 - (a & 7); return (vra[q] >> s & 1) | (vra[q + 1] >> s & 1) << 1 | (vra[q + 16] >> s & 1) << 2 | (vra[q + 17] >> s & 1) << 3; }
    // faixa colorida dos avisos, lida de onde o jogo guarda: o canal 5 abre uma janela de cor so em algumas linhas da tela. Devolve true se da para saber (y0 == y1: sem faixa agora)
    bool faixaCor(int& y0, int& y1, float* cor) const { y0 = y1 = 0; if (!fil || !dma || !ppu || !(fil[0x420C] & 0x20) || (fil[0x2125] & 0xA0) != 0xA0) return false; const u8* c = dma + 5 * 19; size_t p = 0; for (int k = 0; k < 13; k++) if (c[k] == 0x28 && c[k + 3] == 0x7E) { p = c[k + 1] << 8 | c[k + 2]; break; } if (!p) return false;
        int y = 0; for (int i = 0; i < 12 && y < 224 && ram[p]; i++, p += 3) { int n = ram[p] & 127; if (ram[p] & 128 || !n) return false; if (ram[p + 1] <= ram[p + 2]) { if (y1 && y != y1) return false; if (!y1) y0 = y; y1 = y + n; } y += n; } y1 = std::min(y1, 224); for (int k = 0; k < 3; k++) { int q = ppu[2637 + k]; if (q > 31) return false; cor[k] = (q << 3 | q >> 2) * .5f; } return true; }
    bool le(const u8* s, size_t n) { // blocos do estado do snes9x: "PPU:tamanho:"
        size_t i = 0; while (i < n && s[i] != '\n') i++; i++; ppu = vra = ram = fil = snd = dma = 0; size_t np = 0;
        while (i + 11 <= n && s[i + 3] == ':') { const u8* z = s + i + 4; bool dig = true; for (int k = 0; k < 6; k++) dig &= z[k] >= '0' && z[k] <= '9'; size_t t = 0; if (dig) for (int k = 0; k < 6; k++) t = t * 10 + z[k] - '0'; else t = (size_t)z[2] << 24 | z[3] << 16 | z[4] << 8 | z[5]; const u8* d = s + i + 11; if (!memcmp(s + i, "PPU", 3)) ppu = d, np = t; else if (!memcmp(s + i, "VRA", 3)) vra = d; else if (!memcmp(s + i, "RAM", 3)) ram = d; else if (!memcmp(s + i, "FIL", 3)) fil = d; else if (!memcmp(s + i, "SND", 3)) snd = d; else if (!memcmp(s + i, "DMA", 3) && t == 152) dma = d; i += 11 + t; }
        if (!ppu || !vra || !ram) return false; for (int k = 0; k < 256; k++) cg[k] = ppu[64 + k * 2] << 8 | ppu[65 + k * 2];
        for (int k = 0; k < 128; k++) { const u8* p = ppu + 576 + k * 11; o[k] = { (short)(p[0] << 8 | p[1]), p[2] << 8 | p[3], p[4], p[5], p[6] << 8 | p[7], p[8], p[9], p[10] }; }
        static const u8 M[6] = { 0, 0x20, 0, 0, 3, 0x10 }; temBG = false; for (size_t k = 0; k + 24 < np; k++) if (!memcmp(ppu + k, M, 6)) { const u8* p = ppu + k + 5; bx = p[2] << 8 | p[3]; by = p[4] << 8 | p[5]; temBG = true; break; } return true; } };

struct Peca { int x, y, t, at; bool g; };
struct Tabela { const std::vector<u8>* R = 0; std::vector<int> end; int passo = 9; // endereco na ROM do registro de cada pose
    std::vector<std::pair<std::string, std::string>> fil; std::unordered_map<std::string, std::vector<int>> por[5]; std::map<int, std::vector<Peca>> lay;
    int u16(size_t a) const { return (*R)[a] | (*R)[a + 1] << 8; } static int s16(int v) { return v > 32767 ? v - 65536 : v; } static int s8(int v) { return v > 127 ? v - 256 : v; }
    int lor(size_t a) const { int v = u16(a) | (*R)[a + 2] << 16; return (v >> 16 & 0x7F) << 15 | (v & 0x7FFF); }
    void monta(const std::vector<u8>& r, const std::vector<int>& idx, int base, int p, bool A) { R = &r; passo = p; fil.push_back({}); end.push_back(0); int n = 0; for (int i : idx) { n++; int e = base + i * p, o = lor(A ? e + 2 : e); end.push_back(e); int a = u16(o); size_t q = o + 2 + a; int b = u16(q); fil.push_back({ std::string((const char*)&r[o + 2], a), std::string((const char*)&r[q + 2], b) }); int k = std::max(1, std::min(4, a / 32 - 1)); por[k][std::string((const char*)&r[o + 34], 32 * k)].push_back(n); } jogA = A; }
    bool jogA = false;
    const std::vector<Peca>& layout(int n, const u8* ram) { auto f = lay.find(n); if (f != lay.end()) return f->second; int e = end[n], l = jogA ? u16(e) : u16(e - 2); std::vector<Peca> v; bool ok = true;
        if (l >= 0x8000) { int o = 0x40000 + (l & 0x7FFF); for (int i = 0; i < (*R)[o]; i++) v.push_back({ s8((*R)[o + 2 + i * 4]), s8((*R)[o + 1 + i * 4]), (*R)[o + 3 + i * 4], (*R)[o + 4 + i * 4] & 0xEF, ((*R)[o + 4 + i * 4] & 0x10) != 0 }); }
        else { int m = ram[l]; ok = m > 0 && m < 48; for (int i = 0; ok && i < m; i++) v.push_back({ s16(ram[l + 0x2000 + i * 2] | ram[l + 0x2001 + i * 2] << 8), s16(ram[l + 0x4000 + i * 2] | ram[l + 0x4001 + i * 2] << 8), ram[l + 0x6000 + i * 2], ram[l + 0x6001 + i * 2], ram[l + 1 + i * 2] == 0xFF }); }
        static std::vector<Peca> vazio; if (!ok) return vazio; return lay[n] = v; }
    int quem(const Estado& E, int BS) { const char* e = (const char*)E.vra + 0xC000 + BS * 32;
        for (int k = 4; k > 0; k--) { auto f = por[k].find(std::string(e + 32, 32 * k)); if (f == por[k].end()) continue; int m = 0; double mp = -1; int ms = -999;
            for (int n : f->second) { auto& [a, b] = fil[n]; int p = 0; for (size_t i = 0; i + 32 <= a.size(); i += 32) p += !memcmp(e + i, &a[i], 32); for (size_t i = 0; i + 32 <= b.size(); i += 32) p += !memcmp(e + 512 + i, &b[i], 32); double t = double(p) / (a.size() / 32 + b.size() / 32);
                bool usa[512] = {}, pede[512] = {}; for (const Obj& o : E.o) if ((o.t & 0x1E8) == BS && o.y < 224) usa[(o.t - BS) & 511] = true; for (const Peca& q : layout(n, E.ram)) pede[q.t] = true; int s = 0; for (int i = 0; i < 512; i++) s += (usa[i] && pede[i]) - (usa[i] != pede[i]); if (t > mp || (t == mp && s > ms)) { mp = t; ms = s; m = n; } }
            if (k > 2 || mp > .6) return m; } return 0; } };

// peca que cruza a borda de cima da imagem original (y 241 a 255 = acima do zero)
static inline int yDe(const Obj& o) { return o.y > 239 ? o.y - 256 : o.y; }
static inline bool naImagem(const Obj& o) { return (o.y < 224 || yDe(o) + (o.tam ? 16 : 8) > 0) && o.y != 240; }
struct Jog { int s, n, p, e, x, y; bool ok; std::vector<int> l; }; // vaga, pose (1000+ juiz, 2000+ goleiro), paleta, espelhado, posicao na tela
// cachorro (modo secreto: entra no lugar do juiz e dos bandeirinhas): tabela D = poses 1-45; tabela E usa os mesmos desenhos nesta ordem
static const int CAO_E[21] = { 31,32,33,34,35,1,2,17,18,30,40,3,4,7,8,11,12,15,16,19,20 };
struct Reconhece { Tabela A, B, C, D, Eb; std::vector<int> igual; bool pronto = false;
    void abre(const std::vector<u8>& rom, const std::vector<u8>& d) { const int* p = (const int*)d.data(); auto l = [&] { std::vector<int> v(p + 1, p + 1 + *p); p += 1 + *p; return v; }; auto a = l(), b = l(), c = l(); igual = l(); A.monta(rom, a, 0x0123D7, 9, true); B.monta(rom, b, 0x014482, 6, false); C.monta(rom, c, 0x014590, 5, false); { std::vector<int> v; for (int i = 0; i < 45; i++) v.push_back(i); D.monta(rom, v, 0x01703D, 5, false); v.resize(21); Eb.monta(rom, v, 0x017132, 6, false); } pronto = true; }
    bool poe(Tabela& T, int n, const Estado& E, const std::vector<int>& meus, int BS, Jog& j) { auto& L = T.layout(n, E.ram); int c[256] = {}; for (auto& q : L) c[q.t & 255]++; auto acha = [&](int t) -> const Peca* { if (t < 0 || t > 255 || c[t] != 1) return 0; for (auto& q : L) if (q.t == t) return &q; return 0; };
        const Obj* o = 0; const Peca* P = 0; for (int i : meus) { int t = E.o[i].t - BS; if (t != 0x17 && (P = acha(t))) { o = &E.o[i]; break; } } if (!o) return false; j.e = (o->hf != 0) != ((P->at & 0x40) != 0); int m = P->g ? 8 : 4; j.x = o->x + m - (j.e ? -P->x : P->x); j.y = yDe(*o) + m - P->y; j.ok = true;
        for (int i : meus) { int t = E.o[i].t - BS; const Peca* q = t == 0x17 ? 0 : acha(t); if (!q) continue; int k = q->g ? 8 : 4; if (E.o[i].x + k - (j.e ? -q->x : q->x) != j.x || ((E.o[i].y + k - q->y - j.y) & 255)) j.ok = false; } return true; }
    void ve(const Estado& E, std::vector<Jog>& r) { r.clear(); for (int s = 0; s < 28; s++) { int BS = (s / 2) * 32 + (s % 2) * 8; std::vector<int> meus; for (int i = 0; i < 128; i++) { const Obj& o = E.o[i]; if ((o.t & 0x1E8) == BS && naImagem(o) && (o.y < 224 || o.t - BS < 0x180) && o.x > -16 && o.x < 256) meus.push_back(i); } if (meus.empty()) continue; std::stable_sort(meus.begin(), meus.end(), [&](int a, int b) { return (E.o[a].y < 224) > (E.o[b].y < 224); }); /* primeiro as pecas inteiras na imagem; as da borda so desempatam quando nao ha outra */
        Jog j{ s, 0, -1, 0, 0, 0, false, meus }; for (int i : meus) if (E.o[i].t - BS != 0x17) { j.p = E.o[i].pal; break; } int n = A.quem(E, BS), nb = 0; if (j.p == 6 && (nb = B.quem(E, BS)) && !igual[nb]) n = 1000 + nb;
        if (n && j.p >= 0 && poe(n > 1000 ? B : A, n % 1000, E, meus, BS, j)) j.n = n; else { int g = C.quem(E, BS); if (g && poe(C, g, E, meus, BS, j)) j.n = 2000 + g; else if ((g = D.quem(E, BS)) && poe(D, g, E, meus, BS, j)) j.n = 3000 + g; else if ((g = Eb.quem(E, BS)) && poe(Eb, g, E, meus, BS, j)) j.n = 3000 + CAO_E[g - 1]; } if (j.n && s < 24) { /* em cima ou embaixo da imagem? a memoria do jogo guarda a altura completa */ int pg = s == 22 ? 0x4A0 : s == 23 ? 0x5A0 : 0x500 + (s % 2 ? s / 2 + 11 : s / 2) * 256; auto w = [&](int a) { int v = E.ram[a] | E.ram[a + 1] << 8; return v > 32767 ? v - 65536 : v; }; int x = w(pg + 8), y = w(pg + 12) - w(pg + 16); if (abs(x - j.x) < 12 && y > -400 && y < 700) while (j.y - y > 128) j.y -= 256; if (abs(x - j.x) < 12 && y > -400 && y < 700) while (y - j.y > 128) j.y += 256; } r.push_back(j); } } };
