/*
 * Projeto final de Computação Gráfica - Ray-casting 3D
 *
 * Etapa 1: janela + buffer de pixels.
 *
 * Ideia geral: quem calcula a cor de cada pixel é o NOSSO código (na CPU),
 * não o OpenGL. Guardamos as cores num buffer na memória, enviamos esse
 * buffer para uma textura na GPU a cada quadro e desenhamos um quadrado
 * do tamanho da tela com essa textura. O OpenGL só serve para "mostrar"
 * a imagem que o ray-casting gerou.
 */

#include <GL/glut.h>
#include <vector>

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

// Preenche o buffer inteiro. Por enquanto é só um degradê de teste:
// o vermelho cresce da esquerda para a direita e o verde de baixo para cima.
// Na etapa 2 este laço vai lançar um raio por pixel.
void renderizarCena()
{
    for (int y = 0; y < ALTURA_BUFFER; y++) {
        for (int x = 0; x < LARGURA_BUFFER; x++) {
            float r = (float)x / (LARGURA_BUFFER - 1);
            float g = (float)y / (ALTURA_BUFFER - 1);
            setPixel(x, y, r, g, 0.2f);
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

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutIdleFunc(idle);

    glutMainLoop();
    return 0;
}
