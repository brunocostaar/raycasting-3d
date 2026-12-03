/*
 * cena.h - a sala e os objetos dentro dela.
 *
 * Sistema de coordenadas (em metros):
 *   x -> para a direita na planta
 *   y -> para cima (altura)
 *   z -> para baixo na planta (em direção a quem olha o desenho)
 *
 * A planta veio do desenho do grupo, na escala 50 px = 1 m.
 */

#ifndef CENA_H
#define CENA_H

#include <vector>
#include "vec3.h"
#include "intersecao.h"

const float ALTURA_TETO = 3.0f;

// Vértices da planta (x, z), em ordem, contornando a sala.
// O último se liga ao primeiro, fechando o polígono.
struct PontoPlanta { float x, z; };

const std::vector<PontoPlanta> PLANTA = {
    {0.0f, 0.0f},   // canto superior esquerdo
    {2.6f, 0.0f},
    {2.6f, 2.2f},   // recorte de cima (parede que entra na sala)
    {5.2f, 2.2f},
    {5.2f, 0.0f},
    {7.2f, 0.0f},   // canto superior direito
    {7.2f, 7.6f},   // canto inferior direito
    {4.6f, 7.6f},   // extensão de baixo
    {4.6f, 5.2f},
    {0.0f, 5.2f},   // canto inferior esquerdo
};

// Caixa colorida (usada para o tampo e os pés da mesa).
struct Caixa { Vec3 minimo, maximo, cor; };

// Esfera colorida.
struct Esfera { Vec3 centro; float raio; Vec3 cor; };

// --- Mesa: tampo 1,2 x 0,8 m, superfície a 0,75 m do chão -------------------
const float MESA_X = 3.9f, MESA_Z = 3.6f;        // centro da mesa na planta
const float MESA_ALTURA = 0.75f;
const Vec3  COR_MADEIRA(0.55f, 0.33f, 0.15f);
const Vec3  COR_PES(0.35f, 0.20f, 0.10f);

const std::vector<Caixa> CAIXAS = {
    // tampo (5 cm de espessura)
    {Vec3(MESA_X - 0.60f, MESA_ALTURA - 0.05f, MESA_Z - 0.40f),
     Vec3(MESA_X + 0.60f, MESA_ALTURA,         MESA_Z + 0.40f), COR_MADEIRA},
    // quatro pés (6 x 6 cm)
    {Vec3(MESA_X - 0.56f, 0.0f, MESA_Z - 0.36f), Vec3(MESA_X - 0.50f, MESA_ALTURA - 0.05f, MESA_Z - 0.30f), COR_PES},
    {Vec3(MESA_X + 0.50f, 0.0f, MESA_Z - 0.36f), Vec3(MESA_X + 0.56f, MESA_ALTURA - 0.05f, MESA_Z - 0.30f), COR_PES},
    {Vec3(MESA_X - 0.56f, 0.0f, MESA_Z + 0.30f), Vec3(MESA_X - 0.50f, MESA_ALTURA - 0.05f, MESA_Z + 0.36f), COR_PES},
    {Vec3(MESA_X + 0.50f, 0.0f, MESA_Z + 0.30f), Vec3(MESA_X + 0.56f, MESA_ALTURA - 0.05f, MESA_Z + 0.36f), COR_PES},
};

// --- Esfera apoiada sobre o tampo -----------------------------------------
const std::vector<Esfera> ESFERAS = {
    {Vec3(MESA_X, MESA_ALTURA + 0.25f, MESA_Z), 0.25f, Vec3(0.80f, 0.10f, 0.10f)},
};

// --- Cores da sala --------------------------------------------------------
const Vec3 COR_CHAO(0.45f, 0.35f, 0.25f);
const Vec3 COR_TETO(0.85f, 0.85f, 0.80f);
const Vec3 COR_PAREDE(0.90f, 0.85f, 0.70f);

// Testa o raio contra TODOS os objetos da cena. Ao final, "acerto" guarda
// o mais próximo (menor t). Devolve true se o raio atingiu alguma coisa.
inline bool intersectarCena(const Raio& raio, Acerto& acerto)
{
    // Chão (y = 0) e teto (y = ALTURA_TETO). Como a sala é fechada,
    // a parte desses planos que fica fora dela é escondida pelas paredes.
    intersectarPlano(raio, Vec3(0, 1, 0), 0.0f,        COR_CHAO, acerto);
    intersectarPlano(raio, Vec3(0, 1, 0), ALTURA_TETO, COR_TETO, acerto);

    // Paredes: uma para cada par de vértices consecutivos da planta.
    for (size_t i = 0; i < PLANTA.size(); i++) {
        const PontoPlanta& a = PLANTA[i];
        const PontoPlanta& b = PLANTA[(i + 1) % PLANTA.size()];

        // PROVISÓRIO (até a iluminação da etapa 5): paredes viradas para
        // x ficam um pouco mais escuras que as viradas para z, senão as
        // quinas sumiriam numa cor só.
        bool paredeAoLongoDeZ = (a.x == b.x);
        Vec3 cor = paredeAoLongoDeZ ? COR_PAREDE * 0.75f : COR_PAREDE;

        intersectarParede(raio, a.x, a.z, b.x, b.z, ALTURA_TETO, cor, acerto);
    }

    for (const Caixa& c : CAIXAS)
        intersectarCaixa(raio, c.minimo, c.maximo, c.cor, acerto);

    for (const Esfera& e : ESFERAS)
        intersectarEsfera(raio, e.centro, e.raio, e.cor, acerto);

    return acerto.acertou();
}

#endif
