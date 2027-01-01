// fisica.h : corrige a bola do jogo original na memoria (nunca na ROM), logo depois de cada passo.
// No original a bola perde 25% da velocidade de uma vez a cada 7 passos e quica igual em qualquer piso. Aqui ela freia aos poucos e o piso manda:
// grama seca anda o mesmo tanto do original; molhada desliza mais; poca e neve seguram.
#pragma once
#include <cmath>
#include <cstring>
struct Fisica {
    enum { SECO, MOLHADO, POCA, NEVE, NEVE_FUNDA }; bool liga = true, tem = false; int est0 = 0, freios = 0, quiques = 0, vz0 = 0; float ux = 0, uy = 0, px = 0, py = 0; bool jogo0 = false;
    static int le4(const unsigned char* m, int a) { int v; memcpy(&v, m + a, 4); return v; } static void poe4(unsigned char* m, int a, int v) { memcpy(m + a, &v, 4); }
    // c0: freio constante, c1: freio que cresce com a velocidade, e: quanto sobe no quique, h: quanto continua para a frente no quique
    struct Piso { float c0, c1, e, h; }; static const Piso& piso(int k) { static const Piso P[5] = { { .010f, .026f, .56f, .76f }, { .007f, .019f, .48f, .86f }, { .050f, .080f, .20f, .55f }, { .018f, .034f, .40f, .68f }, { .045f, .070f, .22f, .52f } }; return P[k]; }
    template <class F> void passo(unsigned char* m, F chao, bool melhor) {
        const bool jogo = m[0x66] == 0 && (m[0x70] == 8 || m[0x70] == 0x17); /* partida e treino */ if (!liga || !melhor || !jogo) { jogo0 = tem = false; return; } const int st = m[0x430], vz = le4(m, 0x434); float vx = le4(m, 0x422) / 65536.f, vy = le4(m, 0x426) / 65536.f;
        if (jogo0) { auto igual = [](float g, float u) { return fabsf(g - u) < .004f || fabsf(g - .75f * u) < .012f || (g == 0 && fabsf(u) < .13f); };
            if (st == 1 && est0 == 1 && tem && igual(vx, ux) && igual(vy, uy)) { const Piso& p = piso(chao()); const float s = hypotf(ux, uy), n = s - p.c0 - p.c1 * s; if (n < .03f) vx = vy = 0; else vx = ux * n / s, vy = uy * n / s; grava(m, vx, vy); freios++; }
            else if (st == est0 && st != 1 && st != 14 && vz0 > 0 && vz < 0) { const float s = hypotf(vx, vy), s0 = hypotf(ux, uy), r = s0 > .05f ? s / s0 : 0, co = s * s0 > .01f ? (vx * ux + vy * uy) / (s * s0) : 0; const float im = (vz0 + 8192) / 65536.f, er = -vz / 65536.f / im;
                if (co > .995f && r > .45f && r < .8f && er > .4f && er < .6f) { const Piso& p = piso(chao()); poe4(m, 0x434, (int)(-im * p.e * 65536)); vx = ux * p.h; vy = uy * p.h; grava(m, vx, vy); quiques++; } } }
        ux = vx; uy = vy; est0 = st; vz0 = vz; if (st != 1 || !tem) { ux = vx; uy = vy; } tem = true; vz0 = le4(m, 0x434); jogo0 = true; }
    // cameras 3D: no original quem corre numa diagonal vai a 8,7 m/s e na outra a 6,0 (no campo inclinado nao se nota, em 3D sim). Aqui a corrida fica igual em todas as direcoes, na media do jogo e para os dois times
    static int igualaCorrida(unsigned char* m) { static const float F[8] = { .09f, .142f, -.096f, -.204f, .09f, .142f, -.096f, -.204f }; int n = 0; if (m[0x66] != 0 || (m[0x70] != 8 && m[0x70] != 0x17)) return 0; for (int k = 1; k < 22; k++) { if (k == 11) continue; const int g = 0x500 + k * 0x100, p = m[g + 0x14] | m[g + 0x15] << 8, z = m[g + 0x10] | m[g + 0x11] << 8; if (z || !((p >= 0xA3D7 && p < 0xA3D7 + 450) || (p >= 0xA5AB && p < 0xA5AB + 270) || (p >= 0xA6B9 && p < 0xA6B9 + 360))) continue;
        const int vx = le4(m, g + 0x22), vy = le4(m, g + 0x26); if (!vx && !vy) continue; static const float AN[8] = { 0, 51, 90, 137, 180, 230, 270, 317 }; const int d = m[g + 0x2E] & 7; const float u = (vx - vy) / 65536.f / 17.7f, v = vy / 65536.f / 9.44f, h = hypotf(u, v); if (h < .02f || h > .3f || u * cosf(AN[d] * .0174533f) + v * sinf(AN[d] * .0174533f) < h * .96f) continue; poe4(m, g + 6, le4(m, g + 6) + (int)(vx * F[d])); poe4(m, g + 10, le4(m, g + 10) + (int)(vy * F[d])); n++; } return n; }
    static void grava(unsigned char* m, float x, float y) { poe4(m, 0x422, (int)lroundf(x * 65536)); poe4(m, 0x426, (int)lroundf(y * 65536)); }
};
