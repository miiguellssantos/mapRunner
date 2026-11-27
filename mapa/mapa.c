#include "mapa.h"
#include <stdio.h>
#include <stdlib.h>

Mapa* mapa_carregar(const char *arquivo_txt, ALLEGRO_BITMAP *tileset) {
    FILE* f = fopen(arquivo_txt, "r");
    if (!f) {
        printf("Erro: nao abriu %s\n", arquivo_txt);
        return NULL;
    }

    Mapa* m = malloc(sizeof(Mapa));
    if (!m) { 
        fclose(f); 
        return NULL; 
    }


    if (fscanf(f, "%d %d", &m->linhas, &m->colunas) != 2) {
        printf("Erro: cabecalho invalido em %s\n", arquivo_txt);
        free(m);
        fclose(f);
        return NULL;
    }
    

    if (m->linhas != LINHAS_MAPA || m->colunas != COLUNAS_MAPA) {
    printf("Erro: %s deve ter %d x %d\n", arquivo_txt, LINHAS_MAPA, COLUNAS_MAPA);
    free(m);
    fclose(f);
    return NULL;
}

   m->tileset = tileset;

     
    m->tiles = malloc(m->linhas * sizeof(int*));

    if (!m->tiles) {
        free(m);
        fclose(f);
        return NULL;
    }
    
    for (int i = 0; i < m->linhas; i++)
        m->tiles[i] = NULL;
        
    for (int i = 0; i < m->linhas; i++) {
        m->tiles[i] = malloc(m->colunas * sizeof(int));

        if (!m->tiles[i]) {
            mapa_liberar(m);
            fclose(f);
            return NULL;
        }

        for (int j = 0; j < m->colunas; j++) {
            if (fscanf(f, "%d", &m->tiles[i][j]) != 1 || m->tiles[i][j] < 0 || m->tiles[i][j] >= NUM_TILES) {
                printf("Erro: valor invalido em %s (linha %d, coluna %d)\n", arquivo_txt, i + 1, j + 1);
                mapa_liberar(m);
                fclose(f);
                return NULL;
            }
        }
    }

    fclose(f);
    return m;
}

void mapa_desenhar(const Mapa* m) {

     if (!m || !m->tiles || !m->tileset)
        return;

    for (int i = 0; i < m->linhas; i++) {
        for (int j = 0; j < m->colunas; j++) {
            int tipo = m->tiles[i][j];
            al_draw_bitmap_region(m->tileset, tipo * TILE_SIZE, 0, TILE_SIZE, TILE_SIZE, j * TILE_SIZE, i * TILE_SIZE, 0);
        }
    }
}

void mapa_liberar(Mapa* m) {
    if (!m) 
      return;
    

    if (m->tiles) {
        for (int i = 0; i < m->linhas; i++)
            free(m->tiles[i]);

        free(m->tiles);
    }

    free(m);
}

// Carrega os cinco arquivos e liga os nós em uma lista encadeada.

int lista_niveis_carregar(ListaNiveis* lista, ALLEGRO_BITMAP* tileset) {
    const char* arquivos[TOTAL_MAPAS] = {
        CAMINHO_MAPA1,
        CAMINHO_MAPA2,
        CAMINHO_MAPA3,
        CAMINHO_MAPA4,
        CAMINHO_MAPA5
    };

    if (!lista || !tileset)
        return 0;

    NoNivel* ultimo = NULL;
    lista->inicio = NULL;
    lista->atual = NULL;

    for (int i = 0; i < TOTAL_MAPAS; i++) {
        // Carrega o cenário do arquivo.
        Mapa* mapa = mapa_carregar(arquivos[i], tileset);

        if (!mapa) {
            lista_niveis_liberar(lista);
            return 0;
        }

        // Cria um nó para guardar o cenário.
        NoNivel* novo = malloc(sizeof(NoNivel));

        if (!novo) {
            mapa_liberar(mapa);
            lista_niveis_liberar(lista);
            return 0;
        }

        novo->mapa = mapa;
        novo->proximo = NULL;

        // O primeiro nó vira o início; os outros são ligados ao final.
        if (!lista->inicio) {
            lista->inicio = novo;
        } else {
            ultimo->proximo = novo;
        }

        ultimo = novo;
    }

    // O jogo começa no primeiro nível
    lista->atual = lista->inicio;

    return 1;
}

// Passa para o próximo nível
int lista_niveis_proximo(ListaNiveis* lista) {
    if (!lista || !lista->atual || !lista->atual->proximo)
        return 0;

    lista->atual = lista->atual->proximo;

    return 1;
}

// Volta para o nível anterior.
int lista_niveis_anterior(ListaNiveis* lista) {
    if (!lista || !lista->inicio || !lista->atual)
        return 0;

    // Se já está no primeiro nível, não pode voltar.
    if (lista->atual == lista->inicio)
        return 0;

    NoNivel* auxiliar = lista->inicio;

    // Procura o nó que aponta para o nível atual.
    while (auxiliar->proximo != lista->atual) {
        auxiliar = auxiliar->proximo;
    }

    lista->atual = auxiliar;

    return 1;
}

// Libera os mapas e os nós que formam a lista encadeada.
void lista_niveis_liberar(ListaNiveis* lista) {
    if (!lista)
        return;

    NoNivel* auxiliar = lista->inicio;

    while (auxiliar != NULL) {
        NoNivel* proximo = auxiliar->proximo; // Guarda o próximo antes de liberar este nó.

        mapa_liberar(auxiliar->mapa);
        free(auxiliar);

        auxiliar = proximo;
    }

    lista->inicio = NULL;
    lista->atual = NULL;
}
