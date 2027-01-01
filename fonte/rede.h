// rede.h : rede do gol como malha com peso (mesma conta do rede_nat.js). Presa na trave e no contorno; a bola empurra no ponto e na direcao em que bateu, a onda corre e assenta aos poucos.
#pragma once
#include <vector>
#include <cmath>
#include <cstring>
#include <algorithm>
struct RedeHD {
    struct Malha { int w = 0, h = 0, s = 1; float x0 = 0, y0 = 0, f[4], t[4], dy = 0; std::vector<unsigned char> livre, grosso, perto; std::vector<float> dist; std::vector<int> ix; } m[2]; bool tem = false;
    // hf: parte da frente do estadio (RGBA, K pontos por ponto do jogo); g: deslocamento dos gols {xE, xD, yE, yD}
    void prepara(const unsigned char* hf, int HW, int HH, int K, const float* g) {
        static const float C[2][12] = { { 292, 292, 472, 472, 362.8f, 368.3f, 460, 461, 305.5f, 369, 401, 461 }, { 2178, 292, 2392, 472, 2226.4f, 368.3f, 2323, 461, 2285, 368.3f, 2380, 461 } };
        for (int q = 0; q < 2; q++) { Malha& M = m[q]; float dx = g[q], dy = g[2 + q]; M.s = q ? 1 : -1; M.dy = dy; M.x0 = C[q][0] + dx; M.y0 = C[q][1] + dy; for (int i = 0; i < 4; i++) { M.f[i] = C[q][4 + i] + (i & 1 ? dy : dx); M.t[i] = C[q][8 + i] + (i & 1 ? dy : dx); }
            int w = M.w = (int)(C[q][2] - C[q][0]), h = M.h = (int)(C[q][3] - C[q][1]), W = w * K, H = h * K, X0 = (int)lroundf(M.x0 * K), Y0 = (int)lroundf(M.y0 * K); std::vector<int> I((size_t)(W + 1) * (H + 1), 0);
            for (int y = 0; y < H; y++) { int s = 0; for (int x = 0; x < W; x++) { int a = X0 + x, b = Y0 + y; if (a >= 0 && b >= 0 && a < HW && b < HH && hf[((size_t)b * HW + a) * 4 + 3] > 150) s++; I[(size_t)(y + 1) * (W + 1) + x + 1] = I[(size_t)y * (W + 1) + x + 1] + s; } }
            auto soma = [&](int a, int b, int c, int d) { a = std::max(0, a); b = std::max(0, b); c = std::min(W, c); d = std::min(H, d); size_t L = W + 1; return I[d * L + c] - I[b * L + c] - I[d * L + a] + I[b * L + a]; };
            std::vector<unsigned char> cheio(w * h, 0); M.grosso.assign(w * h, 0); M.livre.assign(w * h, 0); M.perto.assign(w * h, 0); M.dist.assign(w * h, 99.f); M.ix.clear();
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int X = x * K, Y = y * K; cheio[y * w + x] = soma(X - 4 * K, Y - 4 * K, X + 5 * K, Y + 5 * K) > 60; int o = 0; for (int j = 0; j < K; j += 2) for (int i = 0; i < K; i += 2) if (soma(X + i - 4, Y + j - 4, X + i + 5, Y + j + 5) > 76) o = 1; M.grosso[y * w + x] = o; }
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { bool ok = cheio[y * w + x] && !M.grosso[y * w + x]; for (int j = -5; ok && j <= 5; j++) for (int i = -5; i <= 5; i++) { int a = x + i, b = y + j; if (a < 0 || b < 0 || a >= w || b >= h || !cheio[b * w + a]) { ok = false; break; } } M.livre[y * w + x] = ok; }
            auto& D = M.dist; for (int i = 0; i < w * h; i++) if (!M.livre[i]) D[i] = 0;
            for (int y = 1; y < h; y++) for (int x = 1; x < w - 1; x++) { int i = y * w + x; D[i] = std::min({ D[i], D[i - 1] + 1, D[i - w] + 1, D[i - w - 1] + 1.4f, D[i - w + 1] + 1.4f }); }
            for (int y = h - 2; y >= 0; y--) for (int x = w - 2; x > 0; x--) { int i = y * w + x; D[i] = std::min({ D[i], D[i + 1] + 1, D[i + w] + 1, D[i + w + 1] + 1.4f, D[i + w - 1] + 1.4f }); }
            for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) { int i = y * w + x; for (int d : { 0, 1, -1, w, -w }) if (M.grosso[i + d]) M.perto[i] = 1; if (M.livre[i]) M.ix.push_back(i); } }
        tem = true; }
    // movimento: duas direcoes ao mesmo tempo, para uma segunda batida somar com a primeira sem pulo
    struct Onda { int k = -1, T = 13; float am = 0, dx = 0, dy = 0; std::vector<float> G, u[2], v[2]; std::vector<short> tex; bool nova = false; float bv = 0, bz = 0; /* onde a bola bateu: de lado a lado e altura, para o replay girando */ } o[2]; float C[4][3] = {}; int nC = 0; int batidas = 0;
    void zera() { nC = 0; for (auto& q : o) { if (q.k >= 0) { q.k = -1; std::fill(q.tex.begin(), q.tex.end(), 0); q.nova = true; } } }
    static float lin(const float* a, float y) { return a[0] + (y - a[1]) * (a[2] - a[0]) / (a[3] - a[1]); }
    void bate(int g, float x, float y, float vx, float vy) { Malha& M = m[g]; Onda& q = o[g]; int w = M.w, h = M.h, N = w * h; float v = hypotf(vx, vy), bx = x - M.x0, by = y - M.y0; if (q.k < 0) { for (int e = 0; e < 2; e++) { q.u[e].assign(N, 0); q.v[e].assign(N, 0); } q.tex.assign(N * 4, 0); } q.k = 0; q.am = std::max(4.5f, std::min(14.f, v * 1.55f)); q.dx = vx / v; q.dy = vy / v; q.G.assign(N, 0); for (int i : M.ix) { float a = i % w - bx, b = i / w - by; q.G[i] = expf(-(a * a + b * b) / 200.f) * std::min(1.f, M.dist[i] / 14); } batidas++; }
    void anda(int g) { Malha& M = m[g]; Onda& q = o[g]; const int w = M.w, SUB = 5; const float CC = .46f * .46f, AM = 1 - .0052f, MOLA = .0009f; const int* X = M.ix.data(); int n = (int)M.ix.size();
        for (int s = 0; s < SUB; s++) { float t = q.k + s / (float)SUB, em = t < q.T ? q.am * sinf(1.5707963f * std::min(1.f, t / q.T * 1.25f)) : 0, f = t < q.T ? .22f : 0; for (int e = 0; e < 2; e++) { float* u = q.u[e].data(); float* v = q.v[e].data(); const float* G = q.G.data(); float al = em * (e ? q.dy : q.dx); for (int j = 0; j < n; j++) { int i = X[j]; v[i] = (v[i] + CC * (u[i - 1] + u[i + 1] + u[i - w] + u[i + w] - 4 * u[i]) - MOLA * u[i]) * AM; if (f && G[i] > .02f) { v[i] *= 1 - f * G[i]; u[i] += (al * G[i] - u[i]) * f * G[i]; } } for (int j = 0; j < n; j++) u[X[j]] += v[X[j]]; } }
        q.k++; float forca = q.k > 220 ? std::max(0.f, 1 - (q.k - 220) / 40.f) : 1.f; short* T = q.tex.data(); for (int j = 0; j < n; j++) { int i = X[j]; short* p = T + i * 4; p[0] = p[2]; p[1] = p[3]; float a = q.u[0][i] * forca, b = q.u[1][i] * forca, d = hypotf(a, b), L = M.dist[i] * .8f + .2f; if (d > L) a *= L / d, b *= L / d; if (d < .02f) a = b = 0; else { int sx = (int)floorf(i % w - a + .5f), sy = (int)floorf(i / w - b + .5f); if (M.grosso[i] || sx < 0 || sy < 0 || sx >= w || sy >= M.h || (M.perto[sy * w + sx] && !M.perto[i])) a = b = 0; } p[2] = (short)lroundf(std::max(-1.f, std::min(1.f, a / 32)) * 32767); p[3] = (short)lroundf(std::max(-1.f, std::min(1.f, b / 32)) * 32767); }
        if (q.k > 262) { q.k = -1; std::fill(q.tex.begin(), q.tex.end(), 0); } q.nova = true; }
    // um passo do jogo: posicao da bola no campo e altura
    void passo(float x, float y, float z) { if (!tem) return; if (nC && hypotf(x - C[3][0], y - C[3][1]) > 60) nC = 0; memmove(C, C + 1, sizeof C - sizeof C[0]); C[3][0] = x; C[3][1] = y; C[3][2] = z; nC = std::min(4, nC + 1);
        if (nC == 4) { const float *a = C[0], *b = C[1], *c = C[2], *d = C[3]; float vx = c[0] - b[0], vy = c[1] - b[1], vz = c[2] - b[2], v = hypotf(vx, vy), w = hypotf(d[0] - c[0], d[1] - c[1]), u = hypotf(b[0] - a[0], b[1] - a[1]); if (v >= 1.2f && v <= 30 && w <= v * .45f && u <= 40) for (int g = 0; g < 2; g++) { Malha& M = m[g]; if (vx * M.s < .8f || c[1] < 340 + M.dy || c[1] > 470 + M.dy || (c[0] - lin(M.f, c[1])) * M.s < 4 || (c[0] - lin(M.t, c[1])) * M.s > 14 || (o[g].k >= 0 && o[g].k < 12)) continue; bate(g, c[0], c[1] - c[2], vx, vy - vz); o[g].bv = c[1]; o[g].bz = c[2]; } }
        for (int g = 0; g < 2; g++) if (o[g].k >= 0) anda(g); }
};
