#pragma once

#include <allegro5/allegro.h>

// ---------- tamanho dos blocos ---------- 
#define TILE_SIZE 20            // Em pixels 

// Quantidade de linhas e colunas de cada cenário
#define COLUNAS_MAPA 30
#define LINHAS_MAPA  20

// Calcula o tamanho da janela a partir do tamanho do mapa
#define LARGURA_JANELA (COLUNAS_MAPA * TILE_SIZE)   // 600 
#define ALTURA_JANELA  (LINHAS_MAPA  * TILE_SIZE)   // 400 
// Ambos os mapas tem o mesmo tamanho: 30 colunas x 20 linhas
// Entao a janela tem tamanho fixo: 600 por 400

// ---------- caminhos dos arquivos  ---------- 
#define CAMINHO_TILESET "imagens/tileset.png"

#define CAMINHO_MAPA1 "mapas/mapa1.txt"
#define CAMINHO_MAPA2 "mapas/mapa2.txt"
#define CAMINHO_MAPA3 "mapas/mapa3.txt"
#define CAMINHO_MAPA4 "mapas/mapa4.txt"
#define CAMINHO_MAPA5 "mapas/mapa5.txt"

#define TOTAL_MAPAS 5

// ---------- tipos de bloco ----------

#define TILE_CHAO   0
#define TILE_PAREDE 1
#define TILE_AGUA   2
#define NUM_TILES   3
// O numero no .txt e a posicao do bloco no tileset

typedef struct {
    int linhas;
    int colunas;
    int** tiles;              // matriz linhas x colunas com os blocos do mapa
    ALLEGRO_BITMAP* tileset;  // Imagem usada para desenhar os blocos
} Mapa;
// Guarda os dados de um cenário


// ---------- lista encadeada de niveis ----------


typedef struct NoNivel {
    Mapa* mapa;
    struct NoNivel* proximo;
}NoNivel;
// Cada nó guarda um mapa e aponta para o próximo nível

typedef struct {
    NoNivel* inicio;
    NoNivel* atual;
} ListaNiveis;
// A lista guarda o primeiro nível e o nível que está sendo jogado

// Funções para carregar, desenhar e liberar um mapa.
Mapa *mapa_carregar(const char* arquivo_txt, ALLEGRO_BITMAP* tileset);
void mapa_desenhar(const Mapa* mapa);
void mapa_liberar(Mapa* mapa);

// Funções para carregar os cinco níveis, avançar, voltar e liberar a lista.
int lista_niveis_carregar(ListaNiveis* lista, ALLEGRO_BITMAP* tileset);
int lista_niveis_proximo(ListaNiveis* lista);
int lista_niveis_anterior(ListaNiveis* lista);
void lista_niveis_liberar(ListaNiveis* lista);