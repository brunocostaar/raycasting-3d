/*
 * iluminacao.h - modelo de iluminação de Phong calculado POR PIXEL.
 *
 * Na prática 04 o OpenGL fazia esta conta nos VÉRTICES e interpolava
 * (daí a diferença entre FLAT e SMOOTH). Aqui ela é feita no ponto exato
 * que cada raio atingiu, usando a normal guardada no Acerto.
 *
 *   cor final = emissão
 *             + ambiente
 *             + atenuação * (difusa + especular)
 */

#ifndef ILUMINACAO_H
#define ILUMINACAO_H

#include <algorithm>
#include <cmath>
#include "vec3.h"
#include "intersecao.h"
#include "cena.h"

// Luz "residual" que chega em todo lugar (rebatida nas paredes).
// Com a lâmpada apagada sobra só um pouco, para a sala não ficar 100% preta.
const float AMBIENTE_LIGADA    = 0.15f;
const float AMBIENTE_DESLIGADA = 0.12f;

// Atenuação com a distância d: 1 / (kc + kl*d + kq*d^2)
// (os mesmos GL_CONSTANT/LINEAR/QUADRATIC_ATTENUATION da prática 04).
const float ATENUACAO_CONSTANTE  = 1.0f;
const float ATENUACAO_LINEAR     = 0.09f;
const float ATENUACAO_QUADRATICA = 0.032f;
const float INTENSIDADE_LAMPADA  = 1.6f;

// Multiplicação componente a componente (cor da luz x cor do objeto).
inline Vec3 multiplicar(const Vec3& a, const Vec3& b)
{
    return Vec3(a.x * b.x, a.y * b.y, a.z * b.z);
}

// Calcula a cor vista no ponto atingido pelo raio.
inline Vec3 iluminar(const Raio& raio, const Acerto& acerto)
{
    const Material& m = acerto.material;
    Vec3 cor = m.emissao;  // luz própria (a lâmpada acesa)

    // Ambiente: não depende de posição nem de direção.
    float ambiente = luzLigada ? AMBIENTE_LIGADA : AMBIENTE_DESLIGADA;
    cor += m.cor * ambiente;

    if (!luzLigada) return cor;

    Vec3 P = raio.pontoEm(acerto.t);              // ponto atingido
    Vec3 N = acerto.normal;                       // normal da superfície
    Vec3 paraLuz = lampadaPosicao - P;
    float d = length(paraLuz);                    // distância até a lâmpada
    if (d < 1e-6f) return cor;
    Vec3 L = paraLuz * (1.0f / d);                // direção até a lâmpada
    Vec3 V = raio.direcao * -1.0f;                // direção até a câmera

    float atenuacao = INTENSIDADE_LAMPADA /
        (ATENUACAO_CONSTANTE + ATENUACAO_LINEAR * d + ATENUACAO_QUADRATICA * d * d);

    // Difusa (Lambert): máxima quando a superfície encara a luz (N·L = 1),
    // zero quando está de lado ou de costas para ela.
    float NdotL = dot(N, L);
    if (NdotL <= 0.0f) return cor;

    // Raio de sombra: parte ligeiramente afastado da superfície (evita auto-acne)
    // em direção à lâmpada. Se bater em algo antes de alcançá-la, fica só no ambiente.
    Raio raioSombra;
    raioSombra.origem = P + N * 1e-3f;
    Vec3 paraLuzSombra = lampadaPosicao - raioSombra.origem;
    float dSombra = length(paraLuzSombra);
    if (dSombra > 1e-5f) {
        raioSombra.direcao = paraLuzSombra * (1.0f / dSombra);
        if (temSombra(raioSombra, dSombra))
            return cor;
    }

    Vec3 difusa = m.cor * NdotL;

    // Especular (Phong): R é L refletido em torno da normal. Quanto mais R
    // aponta para a câmera, mais forte o reflexo; o "brilho" concentra.
    Vec3 R = N * (2.0f * NdotL) - L;
    float RdotV = std::max(0.0f, dot(R, V));
    float especular = m.especular * std::pow(RdotV, m.brilho);

    Vec3 luz = (difusa + Vec3(especular, especular, especular)) * atenuacao;
    cor += multiplicar(luz, LAMPADA_COR);

    // Uma cor não pode passar de 1 (o buffer guarda 0..255).
    cor.x = std::min(cor.x, 1.0f);
    cor.y = std::min(cor.y, 1.0f);
    cor.z = std::min(cor.z, 1.0f);
    return cor;
}

#endif
