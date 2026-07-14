#include <GL/glut.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h> 
#include <GL/freeglut_ext.h>

//Para adicionar a biblioteca stb_image.h colar o text abaixo no terminal linux
//wget https://raw.githubusercontent.com/nothings/stb/master/stb_image.h
// Incluindo a biblioteca para texturas
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Configurações da Janela
const int LARGURA = 800;
const int ALTURA = 600;

// --- Pontuação e Chances ---
int pontuacaoTotal = 0;
int tentativasRealizadas = 0;
const int MAX_TENTATIVAS = 5; // Você pode mudar para o número que quiser
bool fimDeJogo = false;

int framesEsperaFim = 0; // Conta os frames após o fim do jogo

// Variáveis da Mira (Guardam a posição exata do mouse na tela)
int mouseX = 400;
int mouseY = 300;
float anguloX = 0.0f; 
float anguloY = 0.0f; 

//Variáveis Alvo
float alvoX = 0.0f; // Posição X atual do alvo (começa no centro)
float velAlvoX = 0.15f; // Velocidade do movimento do alvo
const float LIMITE_ALVO = 8.0f; // O quanto ele pode ir para a esquerda/direita antes de voltar

bool flechaGrudadaNoAlvo = false; // Indica se a flecha atingiu o alvo
float flechaOffsetAlvoX = 0.0f;   // Guarda a distância horizontal relativa entre a flecha e o centro do alvo

// Estática da Física e da Flecha
bool flechaAtiva = false;
float flechaX = 0.0f, flechaY = 2.0f, flechaZ = 8.0f; 
float velX = 0.0f, velY = 0.0f, velZ = 0.0f;          
const float GRAVIDADE = 0.098f; 

// Sistema de Força do Tiro
float forcaTiro = 0.0f;
bool carregandoForca = false;
const float FORCA_MAXIMA = 30.0f; 

// IDs das texturas (geradas pelo OpenGL)
GLuint texturaAlvo;
GLuint texturaGrama;
GLuint texturaTronco;
GLuint texturaFolhagem;

// Carrega uma imagem do disco e cria uma textura OpenGL a partir dela.
// modoRepeticao: GL_CLAMP (textura única, ex: alvo) ou GL_REPEAT (textura repetida em mosaico, ex: grama/tronco)
GLuint carregarTextura(const char* caminhoArquivo, GLint modoRepeticao) {
    int largura, altura, canais;

    // stbi_set_flip_vertically_on_load corrige a inversão de eixo Y
    // (imagens são lidas de cima para baixo, OpenGL espera de baixo para cima)
    stbi_set_flip_vertically_on_load(true);

    unsigned char* dados = stbi_load(caminhoArquivo, &largura, &altura, &canais, 0);
    if (!dados) {
        printf("ERRO: nao foi possivel carregar a textura '%s'\n", caminhoArquivo);
        return 0;
    }

    GLuint idTextura;
    glGenTextures(1, &idTextura);
    glBindTexture(GL_TEXTURE_2D, idTextura);

    // Parâmetros de repetição e filtragem
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, modoRepeticao);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, modoRepeticao);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Define o formato de acordo com o número de canais da imagem (RGB ou RGBA)
    GLenum formato = (canais == 4) ? GL_RGBA : GL_RGB;

    glTexImage2D(GL_TEXTURE_2D, 0, formato, largura, altura, 0,
                 formato, GL_UNSIGNED_BYTE, dados);

    stbi_image_free(dados);

    printf("Textura '%s' carregada com sucesso (%dx%d, %d canais)\n",
           caminhoArquivo, largura, altura, canais);

    return idTextura;
}

void inicializar() {
    glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    // Carrega as texturas a partir dos arquivos de imagem
    texturaAlvo      = carregarTextura("alvo.png", GL_CLAMP);
    texturaGrama      = carregarTextura("grama.png", GL_REPEAT);
    texturaTronco     = carregarTextura("tronco.png", GL_REPEAT);
    texturaFolhagem   = carregarTextura("folhagem.png", GL_REPEAT);
}

void atualizarJogo(int valor) {
    // ---movimento do Alvo---
    alvoX += velAlvoX;

    // Se o alvo passar do limite na direita ou na esquerda, inverte o sentido
    if (alvoX > LIMITE_ALVO) {
        alvoX = LIMITE_ALVO;
        velAlvoX = -velAlvoX; // Inverte para a esquerda
    }
    if (alvoX < -LIMITE_ALVO) {
        alvoX = -LIMITE_ALVO;
        velAlvoX = -velAlvoX; // Inverte para a direita
    }

    // Se a flecha colidiu, ela passa a atualizar a posição X junto com o alvo
    if (flechaGrudadaNoAlvo) {
        flechaX = alvoX + flechaOffsetAlvoX;
    }

    if (carregandoForca) {
        forcaTiro += 0.5f; 
        if (forcaTiro > FORCA_MAXIMA) forcaTiro = FORCA_MAXIMA;
    }

    if (flechaAtiva) {
        flechaX += velX;
        flechaY += velY;
        flechaZ += velZ; 

        velY -= GRAVIDADE * 0.05f; 

        if (flechaZ <= -20.0f) {
            flechaZ = -20.0f; 
            flechaAtiva = false;
            tentativasRealizadas++; // Conta a tentativa
            
            float distCentro = sqrt(pow(flechaX - alvoX, 2) + pow(flechaY - 3.5f, 2));
            if (distCentro <= 3.0f) {

                flechaGrudadaNoAlvo = true;
                flechaOffsetAlvoX = flechaX - alvoX;

                if (distCentro <= 0.6f) {
                    printf("NA MOSCA! 100 Pontos!\n");
                    pontuacaoTotal += 100;
                } else if (distCentro <= 1.8f) {
                    printf("Boa! 50 Pontos!\n");
                    pontuacaoTotal += 50;
                } else {
                    printf("Acertou a borda! 20 Pontos!\n");
                    pontuacaoTotal += 20;
                }

            } else {
                printf("Passou perto mas errou!\n");
            }
        }
        else if (flechaY <= 0.0f) {
            flechaY = 0.0f;
            flechaAtiva = false;
            tentativasRealizadas++;
            printf("A flecha caiu na grama!\n");
        }
        if (tentativasRealizadas >= MAX_TENTATIVAS) fimDeJogo = true;
    }


    // --- Encerramento Automático ---
    if (fimDeJogo) {
        framesEsperaFim++;
        //4 segundos de espera
        if (framesEsperaFim >= 250) {
            printf("  PROGRAMA ENCERRADO \n");
            printf("  Pontuacao Final: %d pontos\n", pontuacaoTotal);
            glutLeaveMainLoop(); // Fecha a janela e encerra a execução do terminal
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, atualizarJogo, 0); 
}

void moverMiraMouse(int x, int y) {
    // Guarda as posições do mouse para desenhar a mira 2D
    mouseX = x;
    mouseY = y;

    // Transforma a posição do mouse em ângulos reais para impulsionar a física da flecha
    anguloX = ((float)x - (LARGURA / 2.0f)) * 0.06f;
    anguloY = ((ALTURA / 2.0f) - (float)y) * 0.06f;

    // Limites angulares
    if (anguloY > 35.0f)  anguloY = 35.0f;
    if (anguloY < -10.0f) anguloY = -10.0f;
    if (anguloX > 45.0f)  anguloX = 45.0f;
    if (anguloX < -45.0f) anguloX = -45.0f;
}

void tecladoPressionado(unsigned char tecla, int x, int y) {
    if (fimDeJogo) return; // Não faz nada se o jogo acabou

    if (tecla == ' ' && !flechaAtiva && !carregandoForca) { 
        carregandoForca = true;
        forcaTiro = 0.0f; 
        flechaGrudadaNoAlvo = false;
    }
}

void tecladoSolto(unsigned char tecla, int x, int y) {
    if (tecla == ' ' && carregandoForca) {
        carregandoForca = false;
        flechaAtiva = true;
        flechaGrudadaNoAlvo = false;

        flechaX = 0.0f; flechaY = 2.0f; flechaZ = 8.0f;

        float radX = (anguloX * M_PI) / 180.0f;
        float radY = (anguloY * M_PI) / 180.0f;

        velX =  sin(radX) * forcaTiro * 0.12f;
        velY =  sin(radY) * forcaTiro * 0.12f;
        velZ = -cos(radX) * cos(radY) * forcaTiro * 0.12f;
    }
}

void desenharArvore(float x, float z) {
    glPushMatrix();
        glTranslatef(x, 0.0f, z);

        // --- TRONCO (com textura de madeira) ---
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texturaTronco);
        glColor3f(1.0f, 1.0f, 1.0f);

        glPushMatrix();
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); 
            GLUquadric* quadricoTronco = gluNewQuadric();
            gluQuadricTexture(quadricoTronco, GL_TRUE);
            gluQuadricNormals(quadricoTronco, GLU_SMOOTH);
            // repete a textura 3x ao longo da altura do tronco (eixo V) para não esticar demais
            glMatrixMode(GL_TEXTURE);
            glPushMatrix();
                glScalef(1.0f, 3.0f, 1.0f);
                gluCylinder(quadricoTronco, 0.4, 0.4, 3.5, 16, 4);
            glPopMatrix();
            glMatrixMode(GL_MODELVIEW);
            gluDeleteQuadric(quadricoTronco);
        glPopMatrix();

        // --- FOLHAGEM (com textura de folhas, usando gluSphere para ter coordenadas UV) ---
        glBindTexture(GL_TEXTURE_2D, texturaFolhagem);

        GLUquadric* quadricoFolha = gluNewQuadric();
        gluQuadricTexture(quadricoFolha, GL_TRUE);
        gluQuadricNormals(quadricoFolha, GLU_SMOOTH);

        glPushMatrix(); glTranslatef(0.0f, 3.5f, 0.0f); glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); gluSphere(quadricoFolha, 1.5, 16, 16); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 4.8f, 0.0f); glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); gluSphere(quadricoFolha, 1.1, 16, 16); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 5.8f, 0.0f); glRotatef(-90.0f, 1.0f, 0.0f, 0.0f); gluSphere(quadricoFolha, 0.8, 16, 16); glPopMatrix();

        gluDeleteQuadric(quadricoFolha);

        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void desenharHUD2D() {
    // 1. Muda para matriz de Projeção Ortográfica (2D)
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, LARGURA, ALTURA, 0); // Mapeia pixel por pixel da janela

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Desativa o teste de profundidade para o HUD não sumir atrás das árvores
    glDisable(GL_DEPTH_TEST);

    // --- DESENHAR MIRA EM 2D ---
    glColor3f(1.0f, 1.0f, 1.0f); 
    glLineWidth(2.0f);
    glBegin(GL_LINES);
        // Linha Horizontal centralizada no cursor
        glVertex2f(mouseX - 15, mouseY);
        glVertex2f(mouseX + 15, mouseY);
        // Linha Vertical centralizada no cursor
        glVertex2f(mouseX, mouseY - 15);
        glVertex2f(mouseX, mouseY + 15);
    glEnd();

    // --- DESENHAR BARRA DE FORÇA NO HUD ---
    if (carregandoForca) {
        glColor3f(1.0f, 1.0f, 0.0f);
        if (forcaTiro >= FORCA_MAXIMA) glColor3f(1.0f, 0.0f, 0.0f); 
        
        glBegin(GL_QUADS);
            glVertex2f(20, ALTURA - 40);
            glVertex2f(20 + (forcaTiro / FORCA_MAXIMA) * 200, ALTURA - 40);
            glVertex2f(20 + (forcaTiro / FORCA_MAXIMA) * 200, ALTURA - 20);
            glVertex2f(20, ALTURA - 20);
        glEnd();
    }

    // --- DESENHAR PLACAR DE TEXTO NA TELA ---
    char textoPlacar[50];
    
    if (!fimDeJogo) {
        // Mostra os pontos e quantas flechas restam
        sprintf(textoPlacar, "Pontos: %d  |  Flechas: %d/%d", pontuacaoTotal, (MAX_TENTATIVAS - tentativasRealizadas), MAX_TENTATIVAS);
        glColor3f(1.0f, 1.0f, 1.0f); // Texto Branco
    } else {
        // Mostra a tela de fim de jogo
        sprintf(textoPlacar, "FIM DE JOGO! Pontuacao Final: %d", pontuacaoTotal);
        glColor3f(1.0f, 0.2f, 0.2f); // Texto Vermelho
    }

    // Posiciona o texto no canto superior esquerdo (X=20, Y=30)
    glRasterPos2f(20, 30);
    for (int i = 0; textoPlacar[i] != '\0'; i++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, textoPlacar[i]);
    }

    // Restaura as configurações originais 3D
    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void desenharCena() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    gluLookAt(0.0, 2.0, 10.0,  
              0.0, 2.0, 0.0,  
              0.0, 1.0, 0.0);

    // 1. Chão (com textura de grama repetida em mosaico)
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texturaGrama);
    glColor3f(1.0f, 1.0f, 1.0f);

    // Repete a textura 25x em cada direção (plano de 100x100 -> ladrilhos de 4x4 unidades)
    const float repeticoesGrama = 25.0f;
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f);             glVertex3f(-50.0f, 0.0f, -50.0f);
        glTexCoord2f(0.0f, repeticoesGrama);  glVertex3f(-50.0f, 0.0f,  50.0f);
        glTexCoord2f(repeticoesGrama, repeticoesGrama); glVertex3f( 50.0f, 0.0f,  50.0f);
        glTexCoord2f(repeticoesGrama, 0.0f);  glVertex3f( 50.0f, 0.0f, -50.0f);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    // 2. Floresta
    desenharArvore(-8.0f, -15.0f); desenharArvore(-12.0f, -10.0f); desenharArvore(-6.0f, -5.0f);
    desenharArvore(8.0f, -15.0f);  desenharArvore(12.0f, -10.0f);  desenharArvore(6.0f, -5.0f);
    desenharArvore(-5.0f, -25.0f); desenharArvore(5.0f, -25.0f);   desenharArvore(0.0f, -28.0f);

    // 3. Alvo (com textura)
    glPushMatrix();
        glTranslatef(alvoX, 3.5f, -20.0f);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texturaAlvo);
        glColor3f(1.0f, 1.0f, 1.0f); // branco para não tingir a textura

        GLUquadric* quadrico = gluNewQuadric();
        gluQuadricTexture(quadrico, GL_TRUE);   // ativa geração de coordenadas de textura
        gluQuadricNormals(quadrico, GLU_SMOOTH);
        gluDisk(quadrico, 0.0, 3.0, 32, 1);
        gluDeleteQuadric(quadrico);

        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // 4. Desenhar a Flecha
    if (flechaAtiva || (!flechaAtiva && flechaZ <= -20.0f) || (!flechaAtiva && flechaY <= 0.1f)) {
        glPushMatrix();
            glTranslatef(flechaX, flechaY, flechaZ);
            glColor3f(0.9f, 0.7f, 0.2f); 
            glutSolidSphere(0.15, 8, 8); 
        glPopMatrix();
    }

    // 5. Renderiza a Interface por cima de tudo
    desenharHUD2D();

    glutSwapBuffers();
}

void gerenciarRedimensionamento(int largura, int altura) {
    if (altura == 0) altura = 1;
    float aspecto = (float)largura / (float)altura;
    glViewport(0, 0, largura, altura);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, aspecto, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(LARGURA, ALTURA);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Demo: Arco e Flecha");

    inicializar();

    glutDisplayFunc(desenharCena);
    glutReshapeFunc(gerenciarRedimensionamento);
    glutPassiveMotionFunc(moverMiraMouse);
    glutKeyboardFunc(tecladoPressionado);
    glutKeyboardUpFunc(tecladoSolto);
    glutTimerFunc(16, atualizarJogo, 0);

    glutIgnoreKeyRepeat(1); 

    glutMainLoop();
    return 0;
}