// reacao.h : reacao dos jogadores e do juiz ao que acontece. So a imagem muda, e so em quem esta parado: assim que ele anda ou faz outra coisa, vale de novo o desenho do jogo. So nas cameras 3D.
// 1 lamento de quem perdeu o gol, 2 pede a bola, 3 "a bola e nossa", 4 cansado com a mao no joelho, 5 vibra com a defesa, 6 bracos cruzados depois da falta, 7 o juiz aponta
#pragma once
#include "equipe.h"
struct Reacao {
    typedef Jogadas Jg; struct Gesto { int g = 0, t = 0, dur = 0, esp = 0, d = -1, w = 0; } q[23]; float ax[23] = {}, ay[23] = {}; int par[23] = {}; int cod[23] = {}, conta[8] = {};
    int st0 = -1, ult = -1, chK = -1, chT = 0, morto = 0, pede[2] = {}, sm = 7, np = 0; bool fora = false, falta = false, segura = false;
    int sorte(int n) { sm = sm * 1103515245 + 12345; return (sm >> 16 & 0x7FFF) % n; }
    void zera() { for (auto& z : q) z = {}; for (int& c : cod) c = 0; st0 = ult = chK = -1; morto = 0; fora = falta = segura = false; }
    void faz(int k, int g, int esp, int dur, int d = -1) { if (k < 0 || q[k].g) return; q[k] = { g, 0, dur, esp, d }; }
    int perto(const unsigned char* m, int time, float x, float y, float raio, int menos = -1) const { int r = -1; float n = raio; for (int k = time * 11 + 1; k < time * 11 + 11; k++) { if (k == menos || q[k].g || par[k] < 4) continue; const float e = hypotf((Jg::px(m, k) - x) / 17.7f, (Jg::py(m, k) - y) / 9.44f); if (e < n) n = e, r = k; } return r; }
    void passo(const unsigned char* m, const Equipe& EQ, bool liga) { np++;
        if (!liga || m[0x66] || m[0x70] != 8) { if (st0 != -1) zera(); return; } const int st = m[0x430], d = Equipe::dono(m), pg = m[0xA6] | m[0xA7] << 8, pk = pg >= 0x500 && pg < 0x1B00 ? (pg - 0x500) >> 8 : -1; const float X = Jg::bx(m), Y = Jg::by(m);
        for (int k = 0; k < 23; k++) { const int p = k < 22 ? Jg::pg(k) : 0x4A0; const float x = k < 22 ? Jg::px(m, k) : Jg::s2(m, 0x42A) + Jg::s2(m, p + 8) - Jg::s2(m, 0x408) - Jg::s2(m, p + 0xC) + Jg::s2(m, 0x40C), y = k < 22 ? Jg::py(m, k) : Jg::s2(m, 0x42C) + Jg::s2(m, p + 0xC) - Jg::s2(m, 0x40C); const int an = Jg::s2(m, p + 0x32) & 0xFFFF; const bool quieto = fabsf(x - ax[k]) + fabsf(y - ay[k]) < .35f && (k == 22 || an == 0x10 || (an >= 0x40 && an < 0x60)); par[k] = quieto ? par[k] + 1 : 0; ax[k] = x; ay[k] = y; }
        const bool para = st == 14 || st == 15; if (d >= 0) ult = d; else if (para && pk >= 0 && pk % 11) ult = pk; morto = para ? morto + 1 : 0;
        // chute que nao entrou
        if ((st == 5 || st == 4) && st0 != st && ult >= 0 && ult % 11) chK = ult, chT = 0; if (chK >= 0) { chT++; const bool def = pk >= 0 && pk % 11 == 0 && st == 14; if (chT > 220 || (d >= 0 && d % 11)) chK = -1; else if (chT > 8 && (def || (para && (X < 4 || X > 1841)))) { faz(chK, 1, 8, 95); const int c = perto(m, chK / 11, X, Y, 40, chK); if (c >= 0) faz(c, 1, 22, 60); if (def) { const int v = perto(m, 1 - chK / 11, X, Y, 24); if (v >= 0) faz(v, 5, 14, 56); } chK = -1; } }
        // bola fora: quem ganhou pede e o juiz mostra o lado
        const bool f_ = para && (Y < 3 || Y > 637 || X < 3 || X > 1842); if (f_ && !fora && ult >= 0) { const bool lateral = Y < 3 || Y > 637; const int t = 1 - ult / 11; const float s = lateral ? Jg::ataque(m, t) : X > 922 ? 1.f : -1.f; if (lateral) { const int a = perto(m, t, X, Y, 26), b = perto(m, 1 - t, X, Y, 16); if (a >= 0) faz(a, 3, 5, 46); if (b >= 0 && sorte(3) == 0) faz(b, 3, 12, 40); } faz(22, 7, 10, 62, s > 0 ? 0 : 4); } fora = f_;
        // falta: quem fez cruza os bracos
        { bool ff = false; int c = -1; for (int k = 1; k < 22 && para; k++) { const int an = Jg::s2(m, Jg::pg(k) + 0x32) & 0xFFFF; if (an >= 0x460 && an < 0x468) ff = true, c = k; } if (ff && !falta) { const int a = perto(m, 1 - c / 11, X, Y, 22); if (a >= 0) faz(a, 6, 20, 130); } falta = ff; }
        // bola parada ha muito tempo: um ou outro descansa
        if (morto > 170 && morto % 150 == 20) { const int k = sorte(22); if (k % 11 && par[k] > 70) faz(k, 4, 0, 110); }
        // companheiro livre e parado pede a bola
        for (int t = 0; t < 2; t++) { if (pede[t] > 0) { pede[t]--; continue; } if (st || d < 0 || d / 11 != t || EQ.posse != t) continue; for (int k = t * 11 + 1; k < t * 11 + 11; k++) { const auto& o = EQ.o[k]; if (k == d || par[k] < 10 || o.tipo < 1 || o.tipo > 3 || o.anda) continue; const float e = hypotf(EQ.U[k] - EQ.bu, EQ.V[k] - EQ.bv); if (e < 8 || e > 30 || EQ.vazio(t, EQ.U[k], EQ.V[k]) < 3.4f) continue; faz(k, 2, 0, 34); pede[t] = 280 + sorte(240); break; } }
        for (int k = 0; k < 23; k++) { Gesto& z = q[k]; cod[k] = 0; if (!z.g) continue; if (z.esp > 0) { z.esp--; continue; } if (par[k] < 3) { if (z.t || ++z.w > 110) z = {}; continue; } /* espera ele parar um pouco; se nao parar, desiste */ if (z.t >= z.dur || (z.g == 2 && d == k)) { z = {}; continue; }
            if (!z.t) { conta[z.g]++; static const bool olha_ = getenv("OLHA") != nullptr; if (olha_) printf("rea passo %d k%d gesto %d dir %d st %d\n", np, k, z.g, m[(k < 22 ? Jg::pg(k) : 0x4A0) + 0x2E] & 7, st); } const int t = z.t++, dir = z.d >= 0 ? z.d : m[(k < 22 ? Jg::pg(k) : 0x4A0) + 0x2E] & 7, fr = z.g == 1 ? t > 48 : z.g == 4 ? t / 26 & 1 : z.g == 5 ? t / 8 % 3 : z.g == 6 ? t / 40 & 1 : z.g == 7 ? t < 6 || t > z.dur - 7 : 0; cod[k] = 0xFD00 | z.g << 5 | dir << 2 | fr; }
        st0 = st; }
    // o desenho de cada gesto para cada lado visto na tela (0 direita, 2 de frente, 4 esquerda, 6 de costas)
    static int figura(int pp, bool& e) { const int g = pp >> 5 & 7, v = pp >> 2 & 7, f = pp & 3; const int c = v == 2 ? 1 : v >= 5 ? 2 : 0; /* 0 de lado, 1 de frente, 2 de costas */ static const short T[7][3][3] = { {}, { { 530, 531, 531 }, { 592, 533, 533 }, { 529, 528, 528 } }, { { 610, 610, 610 }, { 611, 611, 611 }, { 606, 606, 606 } }, { { 610, 610, 610 }, { 611, 611, 611 }, { 606, 606, 606 } }, { { 587, 588, 588 }, { 591, 592, 592 }, { 529, 528, 528 } }, { { 612, 611, 613 }, { 612, 611, 613 }, { 605, 606, 605 } }, { { 532, 533, 533 }, { 532, 533, 533 }, { 528, 528, 528 } } }; e = v == 3 || v == 4 || v == 5; return g < 7 ? T[g][c][f > 2 ? 2 : f] : 0; }
    static int juiz(int pp) { const int v = pp >> 2 & 7, f = pp & 3; const bool dir = v == 0 || v == 1 || v == 7 || v == 2, frente = v < 5; return 0xC480 + 6 * ((frente ? (dir ? 31 : 34) : dir ? 29 : 26) + (f ? 1 : 0)); }
};
