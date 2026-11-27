#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <curl/curl.h>
#include "personagem/personagem.h"
#include "mapa/mapa.h"
#include "inimigo/inimigo.h"

const float FPS = 60.0f;

// Posicao do bau no quinto mapa
#define BAU_X (25 * TILE_SIZE)
#define BAU_Y (9 * TILE_SIZE)
#define BAU_TAMANHO TILE_SIZE

int main() {
    // inicializando o allegro, os addons e o cURL
    al_init();
    al_init_image_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_install_keyboard();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    al_set_new_display_flags(ALLEGRO_OPENGL | ALLEGRO_WINDOWED);

    // usa as configs do mapa.h pra criar a janela do game
    ALLEGRO_DISPLAY *display = al_create_display(LARGURA_JANELA, ALTURA_JANELA);
    al_set_window_title(display, "Jogo Integrado - Mapa, Personagem e Inimigos");

    ALLEGRO_TIMER *timer = al_create_timer(1.0 / FPS);
    ALLEGRO_EVENT_QUEUE *fila_eventos = al_create_event_queue();

    // carregando os recursos (sprites, tileset e objetivo)
    ALLEGRO_BITMAP *spritesheet = al_load_bitmap("sprites.png");
    ALLEGRO_BITMAP *tileset = al_load_bitmap(CAMINHO_TILESET);
    ALLEGRO_BITMAP *bau = al_load_bitmap("imagens/bau.png");

    ALLEGRO_FONT *fonte_vitoria = al_load_ttf_font("C:/Windows/Fonts/arialbd.ttf", 48, 0);

    if (!spritesheet || !tileset || !bau || !fonte_vitoria) {
        printf("erro: falha ao carregar imagens (spritesheet, tileset, objetivo) ou fonte.\n");
        return -1;
    }

    // inicializando a lista encadeada com todos os mapas
    ListaNiveis niveis;
    if (!lista_niveis_carregar(&niveis, tileset)) {
        printf("erro: falha ao carregar a lista de niveis!\n");
        al_destroy_bitmap(tileset);
        al_destroy_bitmap(spritesheet);
        return -1;
    }

    // registrando as fontes de eventos
    al_register_event_source(fila_eventos, al_get_display_event_source(display));
    al_register_event_source(fila_eventos, al_get_timer_event_source(timer));
    al_register_event_source(fila_eventos, al_get_keyboard_event_source());

    // inicializando o player
    Personagem player;
    inicializar_personagem(&player);

    // inicializando os inimigos baixando sprites da PokeAPI
    printf("Baixando sprites dos inimigos da PokeAPI...\n");
    Inimigo inimigos[MAX_INIMIGOS];
    inicializar_inimigos(inimigos, MAX_INIMIGOS);

    int contador_animacao = 0;
    const int VELOCIDADE_ANIMACAO = 8;
    bool rodando = true;
    bool redesenhar = true;
    bool venceu = false;
    bool game_over = false;

    al_start_timer(timer);

    // loop principal do jogo
    while (rodando) {
        ALLEGRO_EVENT evento;
        al_wait_for_event(fila_eventos, &evento);

        if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            rodando = false;
        }
        else if (evento.type == ALLEGRO_EVENT_KEY_DOWN) {

            // tecla M: avanca para o proximo mapa da lista
            if (evento.keyboard.keycode == ALLEGRO_KEY_M) {
                if (!lista_niveis_proximo(&niveis)) {
                    // se chegou no ultimo mapa, permanece nele
                    printf("Voce ja esta no ultimo nivel!\n");
                }
            }

            // tecla R: recarrega todos os arquivos txt dos mapas (hot-reload)
            else if (evento.keyboard.keycode == ALLEGRO_KEY_R) {
                lista_niveis_liberar(&niveis);

                if (!lista_niveis_carregar(&niveis, tileset)) {
                    printf("erro ao recarregar os mapas!\n");
                    rodando = false;
                } else {
                    printf("todos os mapas foram atualizados com as mudancas dos txts!\n");
                }
            }
        }
        else if (evento.type == ALLEGRO_EVENT_TIMER) {
            if (!venceu && !game_over) {
                ALLEGRO_KEYBOARD_STATE teclado;
                al_get_keyboard_state(&teclado);

                // atualiza a posicao e animacao do boneco usando o mapa do nivel atual
                atualizar_personagem(&player, &teclado, &contador_animacao, VELOCIDADE_ANIMACAO, niveis.atual->mapa);

                // atualiza a movimentacao dos inimigos e verifica colisao com o player
                atualizar_inimigos(inimigos, MAX_INIMIGOS, player.x, player.y, SPRITE_LARGURA, SPRITE_ALTURA, &game_over);
                if (game_over) {
                    printf("GAME OVER! Voce encostou em um Pokemon selvagem!\n");
                }

                // --- logica de transicao de mapa pelas bordas ---
                bool trocar_mapa = false;
                bool voltar_mapa = false;

                if (player.x > LARGURA_JANELA) {
                    // saiu pela direita, aparece na esquerda
                    player.x = -SPRITE_LARGURA + player.velocidade;
                    trocar_mapa = true;
                }
                else if (player.x + SPRITE_LARGURA < 0) {
                    // saiu pela esquerda, aparece na direita
                    player.x = LARGURA_JANELA - player.velocidade;
                    trocar_mapa = true;
                    voltar_mapa = true;
                }

                // se bateu na borda, troca o cenario da lista
                if (trocar_mapa) {
                    if (voltar_mapa) {
                        if (!lista_niveis_anterior(&niveis)) {
                            // se chegou no primeiro mapa, permanece nele
                            player.x = 0;
                        }
                    }
                    else {
                        if (!lista_niveis_proximo(&niveis)) {
                            // se chegou no ultimo mapa, permanece nele
                            player.x = LARGURA_JANELA - SPRITE_LARGURA;
                        }
                    }
                }
                // ----------------------------------------

                // Verifica se o jogador chegou ao bau no ultimo nivel.
                if (niveis.atual->proximo == NULL) {
                    if (player.x < BAU_X + BAU_TAMANHO && player.x + SPRITE_LARGURA > BAU_X &&
                        player.y < BAU_Y + BAU_TAMANHO && player.y + SPRITE_ALTURA > BAU_Y) {
                        printf("PARABENS! VOCE ENCONTROU O BAU E VENCEU O JOGO!\n");
                        venceu = true;
                    }
                }
            }
            redesenhar = true;
        }

        // renderizacao na tela
        if (redesenhar && al_is_event_queue_empty(fila_eventos)) {
            redesenhar = false;

            if (venceu) {
                // Tela de vitoria
                al_clear_to_color(al_map_rgb(150, 145, 190));

                al_draw_text(
                    fonte_vitoria,
                    al_map_rgb(255, 255, 255),
                    LARGURA_JANELA / 2,
                    ALTURA_JANELA / 2 - al_get_font_line_height(fonte_vitoria) / 2,
                    ALLEGRO_ALIGN_CENTRE,
                    "Voce venceu!"
                );
            } 
            else if (game_over) {
                // Tela de derrota ao encostar em um inimigo
                al_clear_to_color(al_map_rgb(180, 40, 40));

                al_draw_text(
                    fonte_vitoria,
                    al_map_rgb(255, 255, 255),
                    LARGURA_JANELA / 2,
                    ALTURA_JANELA / 2 - al_get_font_line_height(fonte_vitoria) / 2,
                    ALLEGRO_ALIGN_CENTRE,
                    "Game Over!"
                );
            } 
            else {
                // desenha o mapa do nivel atual
                mapa_desenhar(niveis.atual->mapa);

                // Desenha o bau somente no ultimo nivel.
                if (niveis.atual->proximo == NULL) {
                    al_draw_scaled_bitmap(bau, 0, 0, al_get_bitmap_width(bau), al_get_bitmap_height(bau), BAU_X, BAU_Y, BAU_TAMANHO, BAU_TAMANHO, 0);
                }

                // desenha o player e os inimigos por cima
                desenhar_personagem(&player, spritesheet);
                desenhar_inimigos(inimigos, MAX_INIMIGOS);
            }
            al_flip_display();
        }
    }

    // limpando tudo e liberando memoria
    destruir_inimigos(inimigos, MAX_INIMIGOS);
    lista_niveis_liberar(&niveis);
    al_destroy_bitmap(tileset);
    al_destroy_bitmap(spritesheet);
    al_destroy_bitmap(bau);
    al_destroy_font(fonte_vitoria);
    al_destroy_timer(timer);
    al_destroy_event_queue(fila_eventos);
    al_destroy_display(display);
    curl_global_cleanup();

    return 0;
}
