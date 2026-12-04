/*
 * curva.h - curvas paramétricas de Bézier cúbicas para o modo tour (prática 06).
 *
 * Um segmento de Bézier cúbica é definido por quatro pontos de controle
 * (P0, P1, P2, P3) e pelo parâmetro u em [0, 1]:
 *
 *   B(u)  = (1-u)^3 P0 + 3(1-u)^2 u P1 + 3(1-u) u^2 P2 + u^3 P3
 *   B'(u) = 3(1-u)^2 (P1 - P0) + 6(1-u) u (P2 - P1) + 3 u^2 (P3 - P2)
 *
 * Para garantir continuidade C1 (sem quinas nem trancos na troca de segmento),
 * cada nó guarda sua posição e sua tangente; os pontos de controle internos
 * ficam em P1 = P0 + T0/3 e P2 = P3 - T1/3.
 */

#ifndef CURVA_H
#define CURVA_H

#include <cmath>
#include <vector>
#include "vec3.h"

struct NoBezier {
    Vec3 ponto;
    Vec3 tangente;
};

// Avalia B(u) para um segmento de Bézier cúbica com u em [0, 1].
inline Vec3 avaliarBezier(const Vec3& p0, const Vec3& p1,
                          const Vec3& p2, const Vec3& p3, float u)
{
    float um = 1.0f - u;
    float b0 = um * um * um;
    float b1 = 3.0f * um * um * u;
    float b2 = 3.0f * um * u * u;
    float b3 = u * u * u;
    return p0 * b0 + p1 * b1 + p2 * b2 + p3 * b3;
}

// Avalia a derivada B'(u) (vetor tangente) de um segmento de Bézier cúbica.
inline Vec3 tangenteBezier(const Vec3& p0, const Vec3& p1,
                           const Vec3& p2, const Vec3& p3, float u)
{
    float um = 1.0f - u;
    return (p1 - p0) * (3.0f * um * um)
         + (p2 - p1) * (6.0f * um * u)
         + (p3 - p2) * (3.0f * u * u);
}

// Avalia posição e tangente ao longo de um caminho fechado C1 formado pelos nós.
// "progresso" varia continuamente em [0, nos.size()).
inline void avaliarCaminhoBezier(const std::vector<NoBezier>& nos, float progresso,
                                 Vec3& posicao, Vec3& tangente)
{
    int n = (int)nos.size();
    float envolto = std::fmod(progresso, (float)n);
    if (envolto < 0.0f) envolto += (float)n;

    int i = (int)std::floor(envolto) % n;
    int prox = (i + 1) % n;
    float u = envolto - std::floor(envolto);

    const Vec3& p0 = nos[i].ponto;
    const Vec3& p3 = nos[prox].ponto;
    Vec3 p1 = p0 + nos[i].tangente * (1.0f / 3.0f);
    Vec3 p2 = p3 - nos[prox].tangente * (1.0f / 3.0f);

    posicao  = avaliarBezier(p0, p1, p2, p3, u);
    tangente = tangenteBezier(p0, p1, p2, p3, u);
}

// Percurso fechado pela sala: frente da mesa -> extensão inferior direita ->
// nicho superior direito -> atrás da mesa -> nicho superior esquerdo ->
// corredor esquerdo (interruptor) -> volta para a frente da mesa.
const std::vector<NoBezier> TOUR_CAMINHO = {
    {Vec3(3.90f, 1.55f, 4.60f), Vec3( 4.80f,  0.10f, -0.30f)},  // 0: frente da mesa
    {Vec3(6.10f, 1.75f, 6.20f), Vec3( 0.40f,  0.20f, -2.20f)},  // 1: extensão inferior direita
    {Vec3(6.20f, 2.05f, 1.10f), Vec3(-1.50f, -0.10f,  0.60f)},  // 2: nicho superior direito
    {Vec3(5.30f, 1.65f, 2.65f), Vec3(-3.20f, -0.15f,  0.00f)},  // 3: atrás da mesa (direita)
    {Vec3(2.10f, 1.60f, 2.65f), Vec3(-1.80f,  0.10f, -1.20f)},  // 4: atrás da mesa (esquerda)
    {Vec3(1.30f, 1.75f, 1.15f), Vec3(-1.20f, -0.10f,  1.20f)},  // 5: nicho superior esquerdo
    {Vec3(1.25f, 1.50f, 4.35f), Vec3( 2.00f,  0.00f,  1.20f)},  // 6: perto do interruptor
};

// Pontos para onde a câmera olha em cada trecho (curva sincronizada com TOUR_CAMINHO),
// mantendo a mesa, a esfera, os cantos e o interruptor sempre bem enquadrados.
const std::vector<NoBezier> TOUR_ALVOS = {
    {Vec3(3.90f, 1.00f, 3.60f), Vec3( 0.00f,  0.10f,  0.00f)},  // 0: esfera sobre a mesa
    {Vec3(3.90f, 1.25f, 3.60f), Vec3( 0.85f,  0.20f, -0.50f)},  // 1: mesa + lâmpada móvel
    {Vec3(5.60f, 1.40f, 2.60f), Vec3( 0.00f, -0.10f,  0.00f)},  // 2: saída do nicho direito
    {Vec3(3.90f, 1.05f, 3.60f), Vec3(-1.60f, -0.08f,  0.10f)},  // 3: cruzando atrás da mesa
    {Vec3(2.40f, 1.25f, 2.80f), Vec3(-1.30f,  0.10f,  0.00f)},  // 4: abrindo para o nicho esquerdo
    {Vec3(1.30f, 1.25f, 3.60f), Vec3( 0.20f, -0.07f,  0.55f)},  // 5: corredor esquerdo / interruptor
    {Vec3(2.80f, 1.10f, 3.90f), Vec3( 1.30f, -0.12f,  0.00f)},  // 6: voltando para a mesa
};

#endif
