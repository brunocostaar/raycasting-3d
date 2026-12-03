/*
 * intersecao.h - raios e as fórmulas de interseção raio x objeto.
 *
 * Um raio é a reta P(t) = origem + t * direcao, com t >= 0.
 * t é a distância percorrida (a direção é unitária).
 *
 * Cada função de interseção responde: "o raio encosta neste objeto?
 * Se sim, em qual t?". Ela só atualiza o Acerto se encontrar um t MENOR
 * que o já guardado. Assim, depois de testar todos os objetos, o Acerto
 * guarda o objeto mais próximo - o que a câmera realmente vê.
 * Esse "menor t vence" faz o papel do z-buffer (prática 03).
 */

#ifndef INTERSECAO_H
#define INTERSECAO_H

#include <cmath>
#include "vec3.h"

// Distância mínima para aceitar um acerto. Evita que o raio "acerte" a
// própria superfície de onde saiu por causa de erros de arredondamento.
const float EPSILON = 1e-4f;

// Valor inicial de t: "ainda não acertou nada".
const float INFINITO = 1e30f;

struct Raio {
    Vec3 origem;
    Vec3 direcao;  // sempre unitária

    Vec3 pontoEm(float t) const { return origem + direcao * t; }
};

// Como uma superfície reage à luz (modelo de Phong, prática 04).
struct Material {
    Vec3  cor;                // cor difusa: a "cor" do objeto
    float especular = 0.0f;   // intensidade do reflexo da lâmpada (0 = fosco)
    float brilho    = 1.0f;   // expoente: quanto maior, menor e mais nítido o reflexo
    Vec3  emissao;            // luz própria (ex.: a lâmpada acesa); não depende de luz
};

// Identificadores para saber QUAL objeto o raio atingiu (picking).
const int OBJ_COMUM       = 0;
const int OBJ_INTERRUPTOR = 1;

// Informações sobre o objeto mais próximo atingido pelo raio.
struct Acerto {
    float    t = INFINITO;     // distância até o ponto atingido
    Vec3     normal;           // vetor perpendicular à superfície
    Material material;         // material do objeto atingido
    int      objeto = OBJ_COMUM;

    bool acertou() const { return t < INFINITO; }
};

// ---------------------------------------------------------------------------
// Plano infinito: todos os pontos P com dot(normal, P) = d.
// Ex.: chão y = 0 -> normal (0,1,0), d = 0.
// ---------------------------------------------------------------------------
inline bool intersectarPlano(const Raio& raio, Vec3 normal, float d,
                             const Material& material, Acerto& acerto,
                             int objeto = OBJ_COMUM)
{
    // Se o raio é paralelo ao plano, nunca o atinge.
    float denom = dot(normal, raio.direcao);
    if (std::fabs(denom) < 1e-6f) return false;

    // Substituindo P(t) na equação do plano e isolando t:
    // dot(n, o + t*dir) = d  ->  t = (d - dot(n, o)) / dot(n, dir)
    float t = (d - dot(normal, raio.origem)) / denom;
    if (t < EPSILON || t >= acerto.t) return false;

    acerto.t = t;
    // A normal deve apontar para o lado de onde o raio veio.
    acerto.normal = (denom > 0) ? normal * -1.0f : normal;
    acerto.material = material;
    acerto.objeto = objeto;
    return true;
}

// ---------------------------------------------------------------------------
// Parede: retângulo vertical que vai do ponto (x1, z1) ao ponto (x2, z2)
// na planta, do chão (y = 0) até a altura h.
// ---------------------------------------------------------------------------
inline bool intersectarParede(const Raio& raio, float x1, float z1,
                              float x2, float z2, float h,
                              const Material& material, Acerto& acerto,
                              int objeto = OBJ_COMUM)
{
    Vec3 a(x1, 0.0f, z1);
    Vec3 ab(x2 - x1, 0.0f, z2 - z1);  // vetor ao longo da parede

    // A normal é perpendicular à parede e ao "cima" (fica horizontal).
    Vec3 normal = normalize(cross(ab, Vec3(0.0f, 1.0f, 0.0f)));

    // 1) Onde o raio cruza o plano infinito da parede?
    float denom = dot(normal, raio.direcao);
    if (std::fabs(denom) < 1e-6f) return false;
    float t = dot(normal, a - raio.origem) / denom;
    if (t < EPSILON || t >= acerto.t) return false;

    // 2) O ponto caiu dentro do retângulo?
    Vec3 p = raio.pontoEm(t);
    if (p.y < 0.0f || p.y > h) return false;               // altura
    float s = dot(p - a, ab) / dot(ab, ab);                 // 0 = início, 1 = fim
    if (s < 0.0f || s > 1.0f) return false;                 // comprimento

    acerto.t = t;
    acerto.normal = (denom > 0) ? normal * -1.0f : normal;
    acerto.material = material;
    acerto.objeto = objeto;
    return true;
}

// ---------------------------------------------------------------------------
// Caixa alinhada aos eixos, definida pelos cantos minimo e maximo.
// Método das "fatias" (slabs): para cada eixo, calcula o intervalo de t em
// que o raio está entre as duas faces daquele eixo. O raio está DENTRO da
// caixa onde os três intervalos se sobrepõem.
// ---------------------------------------------------------------------------
inline bool intersectarCaixa(const Raio& raio, Vec3 minimo, Vec3 maximo,
                             const Material& material, Acerto& acerto,
                             int objeto = OBJ_COMUM)
{
    float o[3]  = {raio.origem.x, raio.origem.y, raio.origem.z};
    float d[3]  = {raio.direcao.x, raio.direcao.y, raio.direcao.z};
    float mn[3] = {minimo.x, minimo.y, minimo.z};
    float mx[3] = {maximo.x, maximo.y, maximo.z};

    float tEntrada = -INFINITO, tSaida = INFINITO;
    int eixoEntrada = 0;      // eixo da face por onde o raio entrou
    float sinalEntrada = 1;   // lado dessa face (-1 = face mínima, +1 = máxima)

    for (int i = 0; i < 3; i++) {
        if (std::fabs(d[i]) < 1e-8f) {
            // Raio paralelo a estas faces: tem que estar entre elas.
            if (o[i] < mn[i] || o[i] > mx[i]) return false;
            continue;
        }
        float t1 = (mn[i] - o[i]) / d[i];
        float t2 = (mx[i] - o[i]) / d[i];
        float sinal = -1.0f;              // entrou pela face mínima
        if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; sinal = 1.0f; }

        if (t1 > tEntrada) { tEntrada = t1; eixoEntrada = i; sinalEntrada = sinal; }
        if (t2 < tSaida)   tSaida = t2;
        if (tEntrada > tSaida) return false;  // intervalos não se sobrepõem
    }

    if (tEntrada < EPSILON || tEntrada >= acerto.t) return false;

    acerto.t = tEntrada;
    Vec3 n;
    if (eixoEntrada == 0) n = Vec3(sinalEntrada, 0, 0);
    if (eixoEntrada == 1) n = Vec3(0, sinalEntrada, 0);
    if (eixoEntrada == 2) n = Vec3(0, 0, sinalEntrada);
    acerto.normal = n;
    acerto.material = material;
    acerto.objeto = objeto;
    return true;
}

// ---------------------------------------------------------------------------
// Esfera de centro c e raio r: pontos P com |P - c|^2 = r^2.
// Substituindo P(t) dá uma equação do 2º grau em t (Bhaskara).
// ---------------------------------------------------------------------------
inline bool intersectarEsfera(const Raio& raio, Vec3 centro, float r,
                              const Material& material, Acerto& acerto,
                              int objeto = OBJ_COMUM)
{
    // Com a direção unitária: t^2 + 2*b*t + c = 0
    Vec3 oc = raio.origem - centro;
    float b = dot(oc, raio.direcao);
    float c = dot(oc, oc) - r * r;
    float delta = b * b - c;           // "delta / 4"
    if (delta < 0.0f) return false;    // o raio passa ao lado da esfera

    float raiz = std::sqrt(delta);
    float t = -b - raiz;               // primeira interseção (entrada)
    if (t < EPSILON) t = -b + raiz;    // câmera dentro da esfera: usa a saída
    if (t < EPSILON || t >= acerto.t) return false;

    acerto.t = t;
    acerto.normal = normalize(raio.pontoEm(t) - centro);
    acerto.material = material;
    acerto.objeto = objeto;
    return true;
}

#endif
