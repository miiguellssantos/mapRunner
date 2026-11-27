#ifndef INIMIGO_H
#define INIMIGO_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include "../mapa/mapa.h"

#define MAX_INIMIGOS 3

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    bool ativo;
    ALLEGRO_BITMAP *sprite;
    char nome[64];
} Inimigo;

// Baixa o JSON da PokeAPI, extrai a URL da imagem com cJSON e baixa o PNG
ALLEGRO_BITMAP* baixar_sprite_pokemon(const char *nome_ou_id, const char *arquivo_destino);

// Inicializa os inimigos de um nivel
void inicializar_inimigos(Inimigo inimigos[], int qtd);

// Atualiza a movimentacao (patrulha simples) e checa colisao com o player
void atualizar_inimigos(Inimigo inimigos[], int qtd, float player_x, float player_y, int player_w, int player_h, bool *jogador_atingido);

// Desenha os inimigos ativos na tela
void desenhar_inimigos(Inimigo inimigos[], int qtd);

// Libera a memoria das imagens baixadas
void destruir_inimigos(Inimigo inimigos[], int qtd);

#endif
