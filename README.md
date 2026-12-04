<h1 align="center">🔦 Ray-casting 3D</h1>

<p align="center">
  <b>Um renderizador por ray-casting escrito do zero em C++, exibido com OpenGL 2.1.</b><br>
  Projeto final de Introdução à Computação Gráfica — Prof. Davi Santos
</p>

<p align="center">
  <img src="docs/img/vista_inicial.png" width="640" alt="Vista inicial: mesa com esfera vermelha no centro da sala">
</p>

---

## ✨ O que o programa faz

O programa gera uma imagem 3D **lançando um raio para cada pixel da tela**. Cada raio sai da câmera, atravessa a sala e "descobre" qual objeto atinge primeiro; o pixel recebe a cor desse objeto.

> **O OpenGL não desenha a cena.** Quem decide a cor de cada um dos 76.800 pixels é o nosso código, na CPU. O OpenGL só recebe a imagem pronta como textura e a mostra na janela.

A cena é um cômodo de formato irregular (desenhado pelo grupo), com chão, teto, 10 paredes e uma mesa com uma esfera em cima, iluminado por uma lâmpada no teto. Dá para andar pela sala, olhar em qualquer direção e **apagar e acender a luz num interruptor na parede** — tudo calculado raio a raio.

<p align="center">
  <img src="docs/img/vista_canto.png" width="400" alt="Vista de um canto: parede próxima escondendo parte da sala">
  <img src="docs/img/vista_teto.png" width="400" alt="Olhando para cima: quinas das paredes encontrando o teto">
</p>

---

## 🚀 Como compilar e executar

**Dependências:** `g++` (C++17), `make` e freeglut (que traz GL, GLU e GLUT).

```bash
# Fedora
sudo dnf install gcc-c++ make freeglut-devel

# Ubuntu / Debian
sudo apt install g++ make freeglut3-dev
```

**Compilar e rodar:**

```bash
make        # compila e gera ./raycaster
make run    # compila e executa
make clean  # apaga o executável
```

### 🎮 Controles

| Tecla | Ação |
|---|---|
| `W` `A` `S` `D` | Andar (sempre no plano do chão) |
| Mouse | Olhar ao redor (cursor preso na janela) |
| `←` `→` `↑` `↓` | Girar a câmera sem o mouse |
| `E` | Usar o interruptor (mire nele com a cruz `+`, a até 2 m) |
| `L` | Pausar / retomar o movimento da lâmpada |
| `T` | Ligar / desligar o modo tour (curva de Bézier) |
| `F` ou `F11` | Alternar tela cheia (prende o mouse na mira central) |
| `Tab` | Prender / soltar o cursor do mouse |
| `Esc` | Sair |

---

## 🧠 Como funciona

### O ciclo de cada quadro

```mermaid
flowchart LR
    A[Para cada pixel x,y] --> B[Monta o raio<br/>câmera → pixel]
    B --> C[Testa contra<br/>todos os objetos]
    C --> D[Fica com o<br/>menor t]
    D --> E[Pinta o pixel<br/>no buffer]
    E --> A
    E -.quadro pronto.-> F[glTexSubImage2D<br/>buffer → textura]
    F --> G[Quadrado em<br/>tela cheia]
    G --> H[glutSwapBuffers]
```

### 1. A câmera e os raios

A câmera é um **olho** com uma **janela retangular** à sua frente. Cada pixel do buffer é um ponto dessa janela, e o raio vai do olho até ele.

A orientação vem de dois ângulos (**yaw** e **pitch**), que geram três vetores perpendiculares — a base da câmera:

```
frente  = (sin(yaw)·cos(pitch),  sin(pitch),  −cos(yaw)·cos(pitch))
direita = normalize(frente × cimaDoMundo)
cima    = direita × frente
```

O pixel `(x, y)` vira um deslocamento `(u, v)` na janela, ajustado pelo campo de visão (60°) e pela proporção da tela:

```
direção do raio = normalize(frente + u·direita + v·cima)
```

### 2. Interseção raio × objeto

Todo raio é a reta **`P(t) = origem + t · direção`**, onde `t` é a distância percorrida. Para cada tipo de objeto existe uma fórmula que diz em qual `t` o raio o atinge:

| Objeto | Usado para | Ideia da fórmula |
|---|---|---|
| **Plano** | chão e teto | `dot(n, P) = d` → equação do 1º grau em `t` |
| **Parede** | as 10 paredes | acha `t` no plano da parede e confere se o ponto está dentro do retângulo |
| **Caixa** | tampo e pés da mesa | método das *fatias* (slabs): interseção dos intervalos de `t` em x, y e z |
| **Esfera** | esfera sobre a mesa | `|P − c|² = r²` → equação do 2º grau (Bhaskara); Δ < 0 = errou |

### 3. Visibilidade: o menor `t` vence

O raio é testado contra **todos** os objetos, e cada teste só substitui o resultado guardado se achar um `t` **menor**. No fim, sobra o objeto mais próximo da câmera — o único que ela realmente enxerga. É o mesmo problema que o z-buffer resolve no OpenGL, resolvido aqui raio a raio.

### 4. Iluminação de Phong por pixel

No OpenGL fixo (prática 04), a iluminação é calculada nos **vértices** e interpolada. Aqui ela é calculada **em cada pixel**, no ponto `P` exato que o raio atingiu, usando a normal da superfície:

```
cor = emissão + ambiente·cor
    + atenuação · ( cor·max(0, N·L)  +  ks·max(0, R·V)^brilho )
                    └─── difusa ───┘    └──── especular ────┘
atenuação = 1 / (kc + kl·d + kq·d²)
```

- `L` aponta de `P` para a lâmpada, `V` de `P` para a câmera, `R` é `L` refletido na normal `N`.
- Cada objeto tem um **material** (cor, intensidade especular e brilho): a esfera é bem polida, a mesa tem um reflexo suave e as paredes são foscas.
- O bulbo aceso tem **emissão** (luz própria). Com a lâmpada apagada sobra só uma luz ambiente fraca — e o interruptor brilha em laranja, para ser encontrado no escuro.

<p align="center">
  <img src="docs/img/luz_desligada.png" width="400" alt="Sala com a luz apagada">
  <img src="docs/img/vista_inicial.png" width="400" alt="Sala com a luz acesa">
</p>

### 5. Sombras com raio até a luz e luz em movimento

Para saber se um ponto `P` recebe luz direta ou está na sombra, o programa lança um **raio de sombra** de `P + N·0,001` em direção à lâmpada. Se esse raio atingir qualquer parede, caixa, esfera ou o interruptor antes de alcançar a lâmpada (`t < d`), `P` recebe apenas a luz ambiente.

A lâmpada também percorre continuamente uma trajetória fechada em formato de "8" (lemniscata) no vão central da sala, fazendo com que as sombras da esfera, da mesa e das quinas das paredes se movam em tempo real. A tecla `L` pausa ou retoma esse movimento.

### 6. Picking: o interruptor

Apertar `E` lança **um raio a partir do centro da tela** (a cruz `+`). Se o objeto mais próximo atingido for o interruptor, a menos de 2 m, a luz alterna. É o mesmo `intersectarCena` que desenha a imagem, usado para descobrir *em que* o jogador está mirando.

<p align="center">
  <img src="docs/img/interruptor_desligado.png" width="400" alt="Interruptor no escuro, brilhando em laranja">
  <img src="docs/img/interruptor_ligado.png" width="400" alt="Interruptor com a luz acesa">
</p>

### 7. Colisão: o ray-casting também é a física

Antes de mover a câmera, o programa lança uma **cortina de raios** na direção do movimento, do chão até a altura dos olhos, a cada 4 cm. Se algum raio bate em algo mais perto que o passo + 0,3 m (o "corpo"), o movimento é bloqueado. O espaçamento de 4 cm não é arbitrário: precisa ser menor que o objeto mais fino da cena (o tampo da mesa, com 5 cm), senão a câmera passaria entre dois raios. Os eixos x e z são testados separadamente, para que andar na diagonal contra uma parede faça a câmera **deslizar** ao longo dela.

### 8. Modo tour com curva de Bézier

Pressionar `T` ativa o modo *tour*: a câmera percorre automaticamente um caminho fechado formado por 7 segmentos de **curva de Bézier cúbica** com continuidade $C^1$ (sem trancos entre segmentos), visitando os nichos e contornando a mesa. O avanço do parâmetro `u` é escalado por `1 / |B'(u)|` para manter velocidade constante, enquanto uma segunda curva sincronizada orienta o olhar da câmera.

### 9. Da CPU para a tela

A imagem é gerada num buffer de **320 × 240** pixels RGB (resolução baixa de propósito: cada pixel custa um raio testado contra a cena inteira, a cada quadro). Esse buffer é enviado para uma textura criada uma única vez no `init()` e atualizada a cada quadro com `glTexSubImage2D`, e depois esticado numa janela de 960 × 720 com filtro `GL_NEAREST`.

---

## 🗂️ Estrutura do código

```
src/
├── main.cpp        # janela GLUT, câmera, laço de pixels, envio para a textura
├── vec3.h          # vetor 3D: soma, escala, produto escalar e vetorial, normalização
├── intersecao.h    # Raio, Acerto, Material e as interseções com plano, parede, caixa e esfera
├── cena.h          # planta da sala, mesa, esfera, lâmpada móvel, interruptor e raios de sombra
├── iluminacao.h    # modelo de Phong por pixel (ambiente, difusa, especular, atenuação e sombras)
└── curva.h         # curvas de Bézier cúbicas C1 para o modo tour
```

A planta da sala é só uma lista de vértices `(x, z)` em `cena.h` — as paredes são geradas ligando cada vértice ao seguinte. Mudar o formato do cômodo é editar essa lista.

---

## 📚 Elementos das atividades práticas

| Prática | Tema | Onde aparece no projeto | Status |
|---|---|---|---|
| **03** | Transformações e visibilidade | Base da câmera (mudança de sistema de coordenadas, papel do `gluLookAt`); visibilidade pelo menor `t`, equivalente ao z-buffer | ✅ |
| **04** | Iluminação e sombreamento | Phong (ambiente + difusa + especular) calculado **por pixel**; luz pontual com atenuação `kc/kl/kq`; materiais com brilho; ligar/desligar a luz por interruptor | ✅ |
| **05** | Texturas | A imagem gerada é enviada como textura (`glTexImage2D` / `glTexSubImage2D`) e aplicada a um quadrado em tela cheia | ✅ |
| **06** | Curvas paramétricas | Modo *tour*: câmera percorrendo a sala por um caminho fechado de Bézier cúbica com continuidade $C^1$ | ✅ |

---

## 🛣️ Roteiro

- [x] **Etapa 1** — Janela + buffer de pixels exibido como textura
- [x] **Etapa 2** — Câmera (yaw/pitch) e um raio por pixel
- [x] **Etapa 3** — Interseção com a sala, a mesa e a esfera
- [x] **Etapa 4** — Andar pela sala (WASD + mouse) com colisão por raios
- [x] **Etapa 5** — Iluminação de Phong por pixel + interruptor (picking por raio)
- [x] **Etapa 6** — Sombras com raio até a luz e luz em movimento
- [x] **Etapa 7** — Modo tour com curva de Bézier

---

## 🧩 Principais desafios

- **3D de verdade, não 2.5D.** O ray-casting "clássico" de labirintos lança um raio por *coluna* sobre um mapa 2D — exatamente o 2.5D que o enunciado proíbe. Optamos por um raio por *pixel* com direção 3D, o que permite olhar para cima e para baixo e ter objetos em alturas diferentes.
- **Desempenho.** Ray-casting na CPU é caro: pixels × objetos × quadros por segundo. Por isso a imagem é gerada em 320 × 240 e esticada na janela.
- **Atravessando a mesa.** A primeira versão da colisão usava só dois raios (olhos e joelhos), e a câmera passava direto pela mesa: o tampo, a 0,75 m, ficava entre os dois raios, e o raio dos joelhos passava entre os pés. Um teste automático simulando a tecla W revelou o problema; a solução foi a cortina de raios espaçados menos que a espessura do tampo.
- **A sala no escuro.** Com a lâmpada apagada e pouca luz ambiente, a imagem ficava praticamente preta e o interruptor sumia — impossível de achar para acender de novo. Aumentamos o ambiente residual e demos ao interruptor desligado uma pequena emissão laranja, como nos interruptores reais.
- **Validar cada camada separadamente.** Antes de qualquer raio, a etapa 1 exibiu só um degradê, para garantir que indexação, orientação e envio da textura estavam corretos. Assim, erros nas etapas seguintes só podiam estar na matemática nova.

## 🔭 O que pode ser melhorado

- **Paralelizar o laço de pixels** (por exemplo, com OpenMP): cada pixel é independente, então o ganho seria quase proporcional ao número de núcleos — permitindo resoluções maiores.
- **Estrutura de aceleração** (grade uniforme ou BVH), para não testar todo raio contra todos os objetos.
- **Ray tracing completo**: reflexões e refrações lançando novos raios a partir do ponto atingido.
- **Anti-aliasing**: vários raios por pixel para suavizar as bordas serrilhadas.

---

## 👥 Equipe

| Integrante | Contribuições |
|---|---|
| Bruno Costa Lucena de Araújo | _a preencher_ |
| Jorge Alberto Valle Evangelista Filho | _a preencher_ |
