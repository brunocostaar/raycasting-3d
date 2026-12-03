/*
 * Projeto final de Computação Gráfica - Ray-casting 3D
 *
 * Etapa 1: janela + buffer de pixels.
 * Etapa 2: câmera e um raio por pixel.
 * Etapa 3: interseção com a sala, a mesa e a esfera (menor t vence).
 * Etapa 4: andar com WASD + mouse, com colisão feita por raios.
 * Etapa 5: iluminação de Phong por pixel e interruptor (picking por raio).
 *
 * Ideia geral: quem calcula a cor de cada pixel é o NOSSO código (na CPU),
 * não o OpenGL. Guardamos as cores num buffer na memória, enviamos esse
 * buffer para uma textura na GPU a cada quadro e desenhamos um quadrado
 * do tamanho da tela com essa textura. O OpenGL só serve para "mostrar"
 * a imagem que o ray-casting gerou.
 */

#include <GL/glut.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <vector>

#include "vec3.h"
#include "intersecao.h"
#include "cena.h"
#include "iluminacao.h"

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
    // Garante que cada componente fique entre 0 e 1.
    r = std::min(std::max(r, 0.0f), 1.0f);
    g = std::min(std::max(g, 0.0f), 1.0f);
    b = std::min(std::max(b, 0.0f), 1.0f);

    int i = (y * LARGURA_BUFFER + x) * 3;
    buffer[i + 0] = (unsigned char)(r * 255.0f);
    buffer[i + 1] = (unsigned char)(g * 255.0f);
    buffer[i + 2] = (unsigned char)(b * 255.0f);
}

// Decide a cor de um pixel. É aqui que o ray-casting acontece:
// 1. monta o raio que sai da câmera e passa pelo pixel;
// 2. testa contra todos os objetos e fica com o mais próximo;
// 3. calcula a iluminação nesse ponto (preto se não acertou nada).
Vec3 calcularCor(int x, int y)
{
    Raio raio;
    raio.origem  = camera.posicao;
    raio.direcao = direcaoDoRaio(x, y);

    Acerto acerto;
    if (!intersectarCena(raio, acerto))
        return Vec3(0.0f, 0.0f, 0.0f);

    return iluminar(raio, acerto);
}

// Desenha uma pequena mira "+" no centro da imagem: mostra para onde
// aponta o raio usado para acionar o interruptor (tecla E).
void desenharMira()
{
    int cx = LARGURA_BUFFER / 2, cy = ALTURA_BUFFER / 2;
    for (int i = -3; i <= 3; i++) {
        if (i == 0) continue;  // deixa o centro vazado
        setPixel(cx + i, cy, 1.0f, 1.0f, 1.0f);
        setPixel(cx, cy + i, 1.0f, 1.0f, 1.0f);
    }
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
    desenharMira();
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

// ---------------------------------------------------------------------------
// Movimento: teclado, mouse e colisão
// ---------------------------------------------------------------------------
//
// Em vez de reagir a cada EVENTO de tecla (que depende da repetição
// automática do sistema e dá "trancos"), guardamos o ESTADO de cada tecla:
// pressionada ou solta. A cada quadro, a câmera anda velocidade * tempo
// na direção das teclas pressionadas, então a velocidade é a mesma em
// qualquer computador, independentemente do FPS.

const float VELOCIDADE_ANDAR = 2.0f;                // metros por segundo
const float VELOCIDADE_GIRO  = 90.0f * PI / 180.0f; // setas: radianos por segundo
const float SENSIBILIDADE_MOUSE = 0.0025f;          // radianos por pixel
const float RAIO_CORPO = 0.3f;   // distância mínima entre a câmera e um obstáculo

// Raios de colisão: uma "cortina" de raios do chão até os olhos, a cada
// 4 cm. O espaçamento precisa ser menor que o objeto mais fino da cena
// (o tampo da mesa, 5 cm), senão a câmera passaria entre dois raios.
// São ~40 raios por eixo por quadro: nada perto dos 76.800 da imagem.
const float COLISAO_ALTURA_MIN = 0.05f;
const float COLISAO_ALTURA_MAX = 1.60f;   // altura dos olhos
const float COLISAO_ESPACAMENTO = 0.04f;

bool teclaPressionada[256] = {false};   // W, A, S, D...
bool setaPressionada[4]    = {false};   // esquerda, direita, cima, baixo
bool mouseCapturado = true;             // cursor preso na janela?
int  tempoAnterior  = 0;                // em milissegundos

// Mantém o pitch entre -89° e 89°: em 90° a frente ficaria paralela ao
// cima do mundo e o produto vetorial da base da câmera daria zero.
void limitarPitch()
{
    const float limite = 89.0f * PI / 180.0f;
    if (camera.pitch >  limite) camera.pitch =  limite;
    if (camera.pitch < -limite) camera.pitch = -limite;
}

// COLISÃO USANDO O PRÓPRIO RAY-CASTING:
// lança uma cortina de raios a partir da câmera, na direção do movimento. Se algum
// bater em algo antes de "deslocamento + RAIO_CORPO", o caminho está
// bloqueado.
bool caminhoLivre(Vec3 deslocamento)
{
    float distancia = length(deslocamento);
    if (distancia < 1e-6f) return true;

    for (float altura = COLISAO_ALTURA_MIN; altura <= COLISAO_ALTURA_MAX;
         altura += COLISAO_ESPACAMENTO) {
        Raio raio;
        raio.origem  = Vec3(camera.posicao.x, altura, camera.posicao.z);
        raio.direcao = normalize(deslocamento);

        Acerto acerto;
        if (intersectarCena(raio, acerto) && acerto.t < distancia + RAIO_CORPO)
            return false;
    }
    return true;
}

// Atualiza posição e orientação da câmera; dt = segundos desde o último quadro.
void atualizarMovimento(float dt)
{
    // Setas: giram a câmera.
    if (setaPressionada[0]) camera.yaw   -= VELOCIDADE_GIRO * dt;
    if (setaPressionada[1]) camera.yaw   += VELOCIDADE_GIRO * dt;
    if (setaPressionada[2]) camera.pitch += VELOCIDADE_GIRO * dt;
    if (setaPressionada[3]) camera.pitch -= VELOCIDADE_GIRO * dt;
    limitarPitch();
    atualizarCamera();

    // Direções de caminhada no plano do chão (ignoram o pitch: olhar para
    // cima e apertar W não faz a câmera voar).
    Vec3 frenteChao(std::sin(camera.yaw), 0.0f, -std::cos(camera.yaw));
    Vec3 direitaChao(std::cos(camera.yaw), 0.0f, std::sin(camera.yaw));

    Vec3 direcao;
    if (teclaPressionada['w']) direcao += frenteChao;
    if (teclaPressionada['s']) direcao += frenteChao * -1.0f;
    if (teclaPressionada['d']) direcao += direitaChao;
    if (teclaPressionada['a']) direcao += direitaChao * -1.0f;
    if (length(direcao) < 1e-6f) return;

    // Normaliza para andar na diagonal não ser mais rápido.
    Vec3 deslocamento = normalize(direcao) * (VELOCIDADE_ANDAR * dt);

    // x e z são testados SEPARADAMENTE: andando na diagonal contra uma
    // parede, um dos dois continua livre e a câmera desliza ao longo dela.
    Vec3 dx(deslocamento.x, 0.0f, 0.0f);
    Vec3 dz(0.0f, 0.0f, deslocamento.z);
    if (caminhoLivre(dx)) camera.posicao += dx;
    if (caminhoLivre(dz)) camera.posicao += dz;
}

// Prende ou solta o cursor do mouse.
void definirCapturaMouse(bool capturar)
{
    mouseCapturado = capturar;
    glutSetCursor(capturar ? GLUT_CURSOR_NONE : GLUT_CURSOR_LEFT_ARROW);
    if (capturar)
        glutWarpPointer(glutGet(GLUT_WINDOW_WIDTH) / 2,
                        glutGet(GLUT_WINDOW_HEIGHT) / 2);
}

// PICKING POR RAY-CASTING: lança um raio do centro da tela (para onde a
// câmera olha). Se ele atingir o interruptor perto o bastante, alterna a luz.
const float ALCANCE_MAO = 2.0f;  // metros

void usarInterruptor()
{
    Raio raio;
    raio.origem  = camera.posicao;
    raio.direcao = camera.frente;

    Acerto acerto;
    if (intersectarCena(raio, acerto) &&
        acerto.objeto == OBJ_INTERRUPTOR && acerto.t <= ALCANCE_MAO)
        luzLigada = !luzLigada;
}

// Teclado (tecla apertada): ESC sai, TAB prende/solta o mouse, E usa o
// interruptor, o resto marca a tecla como pressionada.
void keyboard(unsigned char key, int, int)
{
    if (key == 27) exit(0);
    if (key == '\t') { definirCapturaMouse(!mouseCapturado); return; }
    if (key == 'e' || key == 'E') { usarInterruptor(); return; }
    teclaPressionada[std::tolower(key)] = true;
}

// Teclado (tecla solta).
void keyboardUp(unsigned char key, int, int)
{
    teclaPressionada[std::tolower(key)] = false;
}

// Converte o código de seta do GLUT para o índice em setaPressionada.
int indiceSeta(int key)
{
    switch (key) {
        case GLUT_KEY_LEFT:  return 0;
        case GLUT_KEY_RIGHT: return 1;
        case GLUT_KEY_UP:    return 2;
        case GLUT_KEY_DOWN:  return 3;
    }
    return -1;
}

void teclasEspeciais(int key, int, int)
{
    int i = indiceSeta(key);
    if (i >= 0) setaPressionada[i] = true;
}

void teclasEspeciaisUp(int key, int, int)
{
    int i = indiceSeta(key);
    if (i >= 0) setaPressionada[i] = false;
}

// Mouse: o quanto ele se afastou do centro da janela vira giro da câmera.
// Depois o cursor é devolvido ao centro, para nunca bater na borda da tela.
void movimentoMouse(int x, int y)
{
    if (!mouseCapturado) return;

    int cx = glutGet(GLUT_WINDOW_WIDTH) / 2;
    int cy = glutGet(GLUT_WINDOW_HEIGHT) / 2;
    int dx = x - cx;
    int dy = y - cy;
    if (dx == 0 && dy == 0) return;  // evento gerado pelo próprio warp

    camera.yaw   += dx * SENSIBILIDADE_MOUSE;
    camera.pitch -= dy * SENSIBILIDADE_MOUSE;  // y da tela cresce para baixo
    limitarPitch();
    atualizarCamera();

    glutWarpPointer(cx, cy);
}

// Chamado sempre que o programa está ocioso: mede o tempo desde o último
// quadro, move a câmera e pede um novo quadro.
void idle()
{
    int agora = glutGet(GLUT_ELAPSED_TIME);
    float dt = (agora - tempoAnterior) / 1000.0f;
    tempoAnterior = agora;
    if (dt > 0.1f) dt = 0.1f;  // evita "teleporte" depois de uma pausa longa

    atualizarMovimento(dt);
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
    // (a 0,3 m da parede de trás, respeitando o RAIO_CORPO da colisão)
    camera.posicao = Vec3(MESA_X, 1.6f, 4.9f);
    camera.yaw     = 0.0f;
    camera.pitch   = -15.0f * PI / 180.0f;
    atualizarCamera();  // monta a base inicial da câmera

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(teclasEspeciais);
    glutSpecialUpFunc(teclasEspeciaisUp);
    glutPassiveMotionFunc(movimentoMouse);  // mouse se movendo sem clique
    glutMotionFunc(movimentoMouse);         // ... e com botão pressionado
    glutIdleFunc(idle);

    glutIgnoreKeyRepeat(1);  // só queremos "apertou" e "soltou", sem repetição
    definirCapturaMouse(true);
    tempoAnterior = glutGet(GLUT_ELAPSED_TIME);

    glutMainLoop();
    return 0;
}
