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

// Caixa (usada para o tampo e os pés da mesa).
struct Caixa { Vec3 minimo, maximo; Material material; };

// Esfera.
struct Esfera { Vec3 centro; float raio; Material material; };

// --- Materiais: {cor, especular, brilho, emissão} ---------------------------
// Só a lâmpada acesa (e o interruptor ligado) têm luz própria.
const Vec3 SEM_EMISSAO(0.0f, 0.0f, 0.0f);
// especular = força do reflexo da lâmpada; brilho = quão concentrado ele é.
const Material MAT_CHAO    = {Vec3(0.45f, 0.35f, 0.25f), 0.10f, 16.0f, SEM_EMISSAO};
const Material MAT_TETO    = {Vec3(0.85f, 0.85f, 0.80f), 0.00f,  1.0f, SEM_EMISSAO};
const Material MAT_PAREDE  = {Vec3(0.90f, 0.85f, 0.70f), 0.05f,  8.0f, SEM_EMISSAO};
const Material MAT_MADEIRA = {Vec3(0.55f, 0.33f, 0.15f), 0.25f, 32.0f, SEM_EMISSAO};
const Material MAT_PES     = {Vec3(0.35f, 0.20f, 0.10f), 0.15f, 16.0f, SEM_EMISSAO};
const Material MAT_ESFERA  = {Vec3(0.80f, 0.10f, 0.10f), 0.80f, 64.0f, SEM_EMISSAO};  // bem brilhante

// --- Mesa: tampo 1,2 x 0,8 m, superfície a 0,75 m do chão -------------------
const float MESA_X = 3.9f, MESA_Z = 3.6f;        // centro da mesa na planta
const float MESA_ALTURA = 0.75f;

const std::vector<Caixa> CAIXAS = {
    // tampo (5 cm de espessura)
    {Vec3(MESA_X - 0.60f, MESA_ALTURA - 0.05f, MESA_Z - 0.40f),
     Vec3(MESA_X + 0.60f, MESA_ALTURA,         MESA_Z + 0.40f), MAT_MADEIRA},
    // quatro pés (6 x 6 cm)
    {Vec3(MESA_X - 0.56f, 0.0f, MESA_Z - 0.36f), Vec3(MESA_X - 0.50f, MESA_ALTURA - 0.05f, MESA_Z - 0.30f), MAT_PES},
    {Vec3(MESA_X + 0.50f, 0.0f, MESA_Z - 0.36f), Vec3(MESA_X + 0.56f, MESA_ALTURA - 0.05f, MESA_Z - 0.30f), MAT_PES},
    {Vec3(MESA_X - 0.56f, 0.0f, MESA_Z + 0.30f), Vec3(MESA_X - 0.50f, MESA_ALTURA - 0.05f, MESA_Z + 0.36f), MAT_PES},
    {Vec3(MESA_X + 0.50f, 0.0f, MESA_Z + 0.30f), Vec3(MESA_X + 0.56f, MESA_ALTURA - 0.05f, MESA_Z + 0.36f), MAT_PES},
};

// --- Esfera apoiada sobre o tampo -----------------------------------------
const std::vector<Esfera> ESFERAS = {
    {Vec3(MESA_X, MESA_ALTURA + 0.25f, MESA_Z), 0.25f, MAT_ESFERA},
};

// --- Lâmpada e interruptor ------------------------------------------------
// Estado da luz: o interruptor alterna este valor (tecla E).
inline bool luzLigada = true;

// Bulbo da lâmpada: esfera pequena abaixo do teto, sobre a mesa.
// A luz pontual sai do centro dele, e ele se move em uma trajetória fechada
// no vão central da sala (pausável com a tecla L).
inline Vec3  lampadaPosicao(MESA_X, ALTURA_TETO - 0.15f, MESA_Z);
inline bool  luzEmMovimento = true;
inline float tempoLuz = 0.0f;
const float LAMPADA_RAIO = 0.08f;
const Vec3  LAMPADA_COR(1.0f, 0.92f, 0.80f);   // branco-quente

inline void atualizarLuz(float dt)
{
    if (!luzEmMovimento) return;
    tempoLuz += dt;

    // Lemniscata ("8") no vão central da sala (x em [2.4, 5.4], z em [2.7, 4.5],
    // y em [2.25, 2.65]), sempre distante das paredes, do teto e da esfera.
    const float velocidade = 0.75f;  // rad/s
    float fase = tempoLuz * velocidade;
    lampadaPosicao = Vec3(
        MESA_X + 1.50f * std::sin(fase),
        2.45f  + 0.20f * std::cos(2.0f * fase),
        MESA_Z - 0.90f * std::sin(2.0f * fase)
    );
}

// Acesa, o bulbo tem luz própria (emissão); apagada, é só vidro cinza.
const Material MAT_BULBO_ACESO  = {Vec3(0, 0, 0), 0.0f, 1.0f, LAMPADA_COR};
const Material MAT_BULBO_APAGADO = {Vec3(0.6f, 0.6f, 0.6f), 0.5f, 32.0f, SEM_EMISSAO};

// Interruptor: plaquinha na parede esquerda (x = 0), a 1,2 m de altura.
const Vec3 INTERRUPTOR_MIN(0.00f, 1.14f, 4.54f);
const Vec3 INTERRUPTOR_MAX(0.03f, 1.26f, 4.66f);
// Ligado: plaquinha branca. Desligado: um brilho laranja fraco (emissão),
// como os interruptores reais, para ser encontrado no escuro.
const Material MAT_INTERRUPTOR_LIGADO    = {Vec3(0.95f, 0.95f, 0.90f), 0.3f, 32.0f, SEM_EMISSAO};
const Material MAT_INTERRUPTOR_DESLIGADO = {Vec3(0.70f, 0.70f, 0.68f), 0.3f, 32.0f,
                                            Vec3(0.45f, 0.20f, 0.02f)};

// Testa o raio contra TODOS os objetos da cena. Ao final, "acerto" guarda
// o mais próximo (menor t). Devolve true se o raio atingiu alguma coisa.
inline bool intersectarCena(const Raio& raio, Acerto& acerto)
{
    // Chão (y = 0) e teto (y = ALTURA_TETO). Como a sala é fechada,
    // a parte desses planos que fica fora dela é escondida pelas paredes.
    intersectarPlano(raio, Vec3(0, 1, 0), 0.0f,        MAT_CHAO, acerto);
    intersectarPlano(raio, Vec3(0, 1, 0), ALTURA_TETO, MAT_TETO, acerto);

    // Paredes: uma para cada par de vértices consecutivos da planta.
    for (size_t i = 0; i < PLANTA.size(); i++) {
        const PontoPlanta& a = PLANTA[i];
        const PontoPlanta& b = PLANTA[(i + 1) % PLANTA.size()];
        intersectarParede(raio, a.x, a.z, b.x, b.z, ALTURA_TETO, MAT_PAREDE, acerto);
    }

    for (const Caixa& c : CAIXAS)
        intersectarCaixa(raio, c.minimo, c.maximo, c.material, acerto);

    for (const Esfera& e : ESFERAS)
        intersectarEsfera(raio, e.centro, e.raio, e.material, acerto);

    // Bulbo e interruptor: o material depende do estado da luz.
    intersectarEsfera(raio, lampadaPosicao, LAMPADA_RAIO,
                      luzLigada ? MAT_BULBO_ACESO : MAT_BULBO_APAGADO, acerto);
    intersectarCaixa(raio, INTERRUPTOR_MIN, INTERRUPTOR_MAX,
                     luzLigada ? MAT_INTERRUPTOR_LIGADO : MAT_INTERRUPTOR_DESLIGADO,
                     acerto, OBJ_INTERRUPTOR);

    return acerto.acertou();
}

// Raio de sombra: retorna true se algum objeto opaco bloqueia o caminho entre
// a superfície e a lâmpada (antes de distMax). Não testa o próprio bulbo da
// lâmpada nem chão/teto (a origem e a lâmpada já estão dentro da sala).
inline bool temSombra(const Raio& raio, float distMax)
{
    Acerto acerto;
    acerto.t = distMax;

    for (size_t i = 0; i < PLANTA.size(); i++) {
        const PontoPlanta& a = PLANTA[i];
        const PontoPlanta& b = PLANTA[(i + 1) % PLANTA.size()];
        if (intersectarParede(raio, a.x, a.z, b.x, b.z, ALTURA_TETO, MAT_PAREDE, acerto))
            return true;
    }

    for (const Caixa& c : CAIXAS)
        if (intersectarCaixa(raio, c.minimo, c.maximo, c.material, acerto))
            return true;

    for (const Esfera& e : ESFERAS)
        if (intersectarEsfera(raio, e.centro, e.raio, e.material, acerto))
            return true;

    if (intersectarCaixa(raio, INTERRUPTOR_MIN, INTERRUPTOR_MAX,
                         MAT_INTERRUPTOR_LIGADO, acerto))
        return true;

    return false;
}

#endif
