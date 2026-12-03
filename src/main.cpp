/*
 * Projeto final de Computação Gráfica - Ray-casting 3D
 *
 * Etapa 1: janela + buffer de pixels.
 * Etapa 2: câmera e um raio por pixel.
 * Etapa 3: interseção com a sala, a mesa e a esfera (menor t vence).
 *
 * Ideia geral: quem calcula a cor de cada pixel é o NOSSO código (na CPU),
 * não o OpenGL. Guardamos as cores num buffer na memória, enviamos esse
 * buffer para uma textura na GPU a cada quadro e desenhamos um quadrado
 * do tamanho da tela com essa textura. O OpenGL só serve para "mostrar"
 * a imagem que o ray-casting gerou.
 */

#include <GL/glut.h>
#include <cmath>
#include <vector>

#include "vec3.h"
#include "intersecao.h"
#include "cena.h"

// ---------------------------------------------------------------------------
// Configuração
// ---------------------------------------------------------------------------

// Resolução da imagem gerada pelo ray-casting (1 raio por pixel).
// É baixa de propósito: cada pixel custa um raio testado contra a cena toda.
const int LARGURA_BUFFER = 320;
const int ALTURA_BUFFER  = 240;

// Tamanho inicial da janela (3x o buffer, mantém a proporção 4:3).
const int LARGURA_JANELA = LARGURA_BUFFER * 3;
const int ALTURA_JANELA  = ALTURA_BUFFER * 3;

// ---------------------------------------------------------------------------
// Estado global
// ---------------------------------------------------------------------------

// Buffer de pixels na CPU: 3 bytes (R, G, B) por pixel, linha por linha.
// É global porque init() e display() precisam enxergar o mesmo buffer.
std::vector<unsigned char> buffer(LARGURA_BUFFER * ALTURA_BUFFER * 3);

// Identificador da textura na GPU onde a imagem é exibida.
GLuint textura = 0;

// ---------------------------------------------------------------------------
// Câmera
// ---------------------------------------------------------------------------
//
// A câmera é um "olho" (posicao) com uma janela retangular à sua frente.
// Cada pixel do buffer é um ponto dessa janela; o raio sai do olho e passa
// por ele. A orientação é dada por dois ângulos:
//   yaw   -> girar para os lados (em torno do eixo y)
//   pitch -> olhar para cima/baixo
// Com yaw = 0 e pitch = 0 a câmera olha para -z (convenção do OpenGL).

const float PI = 3.14159265f;
const float FOV_VERTICAL = 60.0f * PI / 180.0f;  // campo de visão (radianos)
const Vec3  CIMA_DO_MUNDO(0.0f, 1.0f, 0.0f);

struct Camera {
    Vec3  posicao;
    float yaw   = 0.0f;  // radianos
    float pitch = 0.0f;  // radianos

    // Base da câmera: três vetores unitários e perpendiculares entre si.
    Vec3 frente, direita, cima;
};

Camera camera;

// Recalcula a base da câmera a partir de yaw e pitch.
// Deve ser chamada sempre que os ângulos mudarem.
void atualizarCamera()
{
    // Coordenadas esféricas: converte os dois ângulos numa direção 3D.
    camera.frente = Vec3( std::sin(camera.yaw) * std::cos(camera.pitch),
                          std::sin(camera.pitch),
                         -std::cos(camera.yaw) * std::cos(camera.pitch));

    // "direita" é perpendicular à frente e ao "cima" do mundo.
    camera.direita = normalize(cross(camera.frente, CIMA_DO_MUNDO));

    // "cima" da câmera é perpendicular à frente e à direita
    // (inclina junto quando a câmera olha para cima ou para baixo).
    camera.cima = cross(camera.direita, camera.frente);
}

// Calcula a direção do raio que sai da câmera e passa pelo pixel (x, y).
Vec3 direcaoDoRaio(int x, int y)
{
    // Tamanho da metade da janela da câmera (a uma distância 1 do olho).
    float meiaAltura  = std::tan(FOV_VERTICAL / 2.0f);
    float meiaLargura = meiaAltura * (float)LARGURA_BUFFER / ALTURA_BUFFER;

    // Converte o pixel para [-1, 1] mirando no CENTRO do pixel (+0.5).
    float u = (2.0f * (x + 0.5f) / LARGURA_BUFFER - 1.0f) * meiaLargura;
    float v = (2.0f * (y + 0.5f) / ALTURA_BUFFER  - 1.0f) * meiaAltura;

    // Anda 1 para a frente, u para a direita e v para cima.
    return normalize(camera.frente + camera.direita * u + camera.cima * v);
}

// ---------------------------------------------------------------------------
// Geração da imagem
// ---------------------------------------------------------------------------

// Escreve a cor (r, g, b), com valores entre 0 e 1, no pixel (x, y) do buffer.
// y = 0 é a linha de baixo, como nas coordenadas de textura do OpenGL.
void setPixel(int x, int y, float r, float g, float b)
{
    int i = (y * LARGURA_BUFFER + x) * 3;
    buffer[i + 0] = (unsigned char)(r * 255.0f);
    buffer[i + 1] = (unsigned char)(g * 255.0f);
    buffer[i + 2] = (unsigned char)(b * 255.0f);
}

// Decide a cor de um pixel. É aqui que o ray-casting acontece:
// 1. monta o raio que sai da câmera e passa pelo pixel;
// 2. testa contra todos os objetos e fica com o mais próximo;
// 3. o pixel recebe a cor desse objeto (preto se não acertou nada).
Vec3 calcularCor(int x, int y)
{
    Raio raio;
    raio.origem  = camera.posicao;
    raio.direcao = direcaoDoRaio(x, y);

    Acerto acerto;
    if (!intersectarCena(raio, acerto))
        return Vec3(0.0f, 0.0f, 0.0f);

    return acerto.cor;
}

// Preenche o buffer inteiro: um raio por pixel.
void renderizarCena()
{
    for (int y = 0; y < ALTURA_BUFFER; y++) {
        for (int x = 0; x < LARGURA_BUFFER; x++) {
            Vec3 cor = calcularCor(x, y);
            setPixel(x, y, cor.x, cor.y, cor.z);
        }
    }
}

// ---------------------------------------------------------------------------
// Callbacks do GLUT
// ---------------------------------------------------------------------------

// Executado uma única vez: cria e configura a textura.
void init()
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    glGenTextures(1, &textura);             // cria a textura (só uma vez!)
    glBindTexture(GL_TEXTURE_2D, textura);  // passa a trabalhar com ela

    // GL_NEAREST: ao esticar a imagem, cada pixel vira um bloco nítido.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

    // Linhas do buffer não têm preenchimento extra (3 bytes por pixel).
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Reserva o espaço da textura na GPU (sem dados ainda).
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, LARGURA_BUFFER, ALTURA_BUFFER, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, nullptr);

    // REPLACE: a cor final é exatamente a cor da textura.
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable(GL_TEXTURE_2D);
}

// Executado a cada quadro: gera a imagem e a mostra na tela.
void display()
{
    // 1. Ray-casting na CPU: preenche o buffer.
    renderizarCena();

    // 2. Envia o buffer para a textura já existente (só troca o conteúdo).
    glBindTexture(GL_TEXTURE_2D, textura);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LARGURA_BUFFER, ALTURA_BUFFER,
                    GL_RGB, GL_UNSIGNED_BYTE, buffer.data());

    // 3. Desenha um quadrado cobrindo a tela inteira com a textura.
    //    As matrizes são identidade, então a tela vai de -1 a 1 em x e y.
    glClear(GL_COLOR_BUFFER_BIT);
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex2f( 1.0f, -1.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex2f( 1.0f,  1.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f,  1.0f);
    glEnd();

    // 4. Mostra o quadro pronto (double buffering).
    glutSwapBuffers();
}

// Ajusta a área de desenho quando a janela muda de tamanho.
void reshape(int w, int h)
{
    glViewport(0, 0, w, h);
}

// Teclado: ESC fecha o programa.
void keyboard(unsigned char key, int, int)
{
    if (key == 27) exit(0);
}

// Setas: giram a câmera (teste da etapa 2; o WASD vem na etapa 4).
void teclasEspeciais(int key, int, int)
{
    const float passo = 3.0f * PI / 180.0f;  // 3 graus por toque
    const float limitePitch = 89.0f * PI / 180.0f;

    switch (key) {
        case GLUT_KEY_LEFT:  camera.yaw   -= passo; break;
        case GLUT_KEY_RIGHT: camera.yaw   += passo; break;
        case GLUT_KEY_UP:    camera.pitch += passo; break;
        case GLUT_KEY_DOWN:  camera.pitch -= passo; break;
    }

    // Limita o pitch para não "dar cambalhota": em 90° a frente ficaria
    // paralela ao cima do mundo e o produto vetorial daria zero.
    if (camera.pitch >  limitePitch) camera.pitch =  limitePitch;
    if (camera.pitch < -limitePitch) camera.pitch = -limitePitch;

    atualizarCamera();
}

// Pede um novo quadro continuamente (necessário quando a câmera se mover).
void idle()
{
    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(LARGURA_JANELA, ALTURA_JANELA);
    glutCreateWindow("Ray-casting 3D");

    init();

    // Posição inicial: na altura dos olhos, de frente para a mesa e para
    // a parede do recorte de cima, olhando um pouco para baixo.
    camera.posicao = Vec3(MESA_X, 1.6f, 5.0f);
    camera.yaw     = 0.0f;
    camera.pitch   = -15.0f * PI / 180.0f;
    atualizarCamera();  // monta a base inicial da câmera

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(teclasEspeciais);
    glutIdleFunc(idle);

    glutMainLoop();
    return 0;
}
