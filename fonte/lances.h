// lances.h : percebe os lances da partida, para o narrador falar em mais momentos (opcao do menu). So le a memoria do jogo, nao muda nada
#pragma once
#include "jogadas.h"
struct Lances {
    enum { NADA, CHUTE, LONGE, CABECA, CRUZA, LANCA, PROFUNDO, ROUBA, AREA, TROCA, REBOTE, RECEBE, QUASE, NT };
    static const char* nome(int i) { static const char* N[NT] = { "-", "chute", "chute de longe", "cabecada", "cruzamento", "bola longa", "passe em profundidade", "roubou", "perto da area", "troca de passes", "rebote", "boa jogada", "quase" }; return N[i]; }
    int st = -1, dono = -1, livre = 0, passes = 0, posse = 0, naArea = 0, q = 0, meio = 0, deu = -1, rec = 0, tDeu = 0; float xDeu = 0, fL = 0, yL = 0; /* onde foi o lance: quanto falta para a linha de fundo e a distancia do meio */ bool ok = false;
    void zera() { *this = Lances(); }
    // um passo do jogo; devolve o lance que acabou de acontecer
    int passo(const unsigned char* m) {
        q++; const int mo = m[0x66] << 8 | m[0x70]; if (mo != 8) { zera(); return 0; } const int s = m[0x430], d = Jogadas::dono(m); const float X = Jogadas::bx(m), Y = Jogadas::by(m); const int s0 = st; st = s; if (!ok) { ok = true; dono = d; return 0; }
        const float v = hypotf(Jogadas::f4(m, 0x422), Jogadas::f4(m, 0x426)); int r = 0; const int td = dono < 0 ? -1 : dono / 11; const float at = td < 0 ? 0 : Jogadas::ataque(m, td), falta = td < 0 ? 999 : at > 0 ? Jogadas::GX[1] - X : X - Jogadas::GX[0]; // quanto falta para a linha de fundo de quem tinha a bola, no campo do jogo (17,7 por metro)
        if (s == 5 && s0 != 5) r = falta > 620 ? LONGE : CHUTE; else if (s == 24 && s0 != 24) r = CABECA; else if (s == 3 && s0 != 3 && s0 != 14) r = falta < 330 && fabsf(Y - Jogadas::GY) > 105 ? CRUZA : LANCA; else if (s == 2 && s0 == 0 && falta < 390 && v > 2.4f) r = PROFUNDO; else if (s == 9 && s0 == 5) r = REBOTE; else if (s == 14 && (s0 == 5 || s0 == 24) && (X < Jogadas::GX[0] + 12 || X > Jogadas::GX[1] - 12) && fabsf(Y - Jogadas::GY) > Jogadas::MEIA && fabsf(Y - Jogadas::GY) < Jogadas::MEIA + 95) r = QUASE; // foi para fora raspando
        if (s0 == 0 && (s == 2 || s == 3 || s == 7) && dono >= 0) deu = dono, xDeu = X, tDeu = q, rec = 0; // passe ou lancamento que chega bem na frente no companheiro
        if (deu >= 0) { if (q - tDeu > 200 || s >= 14) deu = -1; else if (d >= 0 && d / 11 != deu / 11) { if (++rec < 0 || rec > 200) deu = -1; } else if (d >= 0 && d != deu && s == 0 && (X - xDeu) * Jogadas::ataque(m, deu / 11) > 190) { rec += 1000; if (rec >= 12000) { deu = -1; if (!r) r = RECEBE; } } }
        if (s >= 14 && s <= 23) { passes = posse = naArea = 0; dono = -1; livre = 0; return r; }
        if (d >= 0) { if (dono >= 0 && d / 11 != td) { if (++meio >= 6) { /* a bola trocou de time de verdade */ dono = d; passes = posse = naArea = meio = 0; if (!r) r = ROUBA; } } else { meio = 0; if (d != dono && dono >= 0 && ++passes == 5 && !r) r = TROCA, passes = 0; dono = d; posse++; const float f_ = Jogadas::ataque(m, d / 11) > 0 ? Jogadas::GX[1] - X : X - Jogadas::GX[0]; if (f_ < 400 && fabsf(Y - Jogadas::GY) < 210) { if (++naArea == 14 && !r) r = AREA; } else if (f_ > 520) naArea = 0; } }
        if (r) fL = td < 0 ? (dono >= 0 ? (Jogadas::ataque(m, dono / 11) > 0 ? Jogadas::GX[1] - X : X - Jogadas::GX[0]) : 999) : falta, yL = fabsf(Y - Jogadas::GY); return r; }
    // a fala combina com o lugar do lance? (medido em que lugar do campo o jogo original usa cada uma)
    static bool serve(int l, int fala, float falta, float y) { if (l != LANCA) return true; return fala == 70 ? y > 215 && falta > 400 : fala == 22 ? falta < 560 && y < 240 : fala == 14 ? falta > 430 : true; }
};
