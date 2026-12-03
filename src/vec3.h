/*
 * vec3.h - vetor 3D usado em toda a matemática do ray-casting.
 *
 * Um Vec3 pode representar um PONTO (ex.: posição da câmera) ou uma
 * DIREÇÃO (ex.: para onde o raio vai). As operações são as mesmas.
 */

#ifndef VEC3_H
#define VEC3_H

#include <cmath>

struct Vec3 {
    float x, y, z;

    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    // Soma e subtração componente a componente.
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }

    // Multiplicação por escalar: muda o tamanho do vetor.
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }

    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
};

// Produto escalar (dot): mede o quanto dois vetores apontam para o mesmo lado.
// = |a||b|cos(ângulo). É zero quando são perpendiculares.
inline float dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Produto vetorial (cross): devolve um vetor perpendicular a a e b.
// Usado para montar a base da câmera (direita e cima).
inline Vec3 cross(const Vec3& a, const Vec3& b)
{
    return Vec3(a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x);
}

// Comprimento do vetor.
inline float length(const Vec3& v)
{
    return std::sqrt(dot(v, v));
}

// Mesmo sentido, mas com comprimento 1 (vetor unitário).
inline Vec3 normalize(const Vec3& v)
{
    return v * (1.0f / length(v));
}

#endif
