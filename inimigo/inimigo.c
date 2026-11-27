#include "inimigo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <cjson/cJSON.h>

// Estrutura auxiliar para guardar o JSON baixado na memoria
struct Memoria {
    char *dados;
    size_t tamanho;
};

// Callback do cURL para salvar texto (JSON) na memoria
static size_t escrever_memoria_cb(void *conteudo, size_t tamanho, size_t nmemb, void *userp) {
    size_t tamanho_real = tamanho * nmemb;
    struct Memoria *mem = (struct Memoria *)userp;

    char *ptr = realloc(mem->dados, mem->tamanho + tamanho_real + 1);
    if (!ptr) return 0;

    mem->dados = ptr;
    memcpy(&(mem->dados[mem->tamanho]), conteudo, tamanho_real);
    mem->tamanho += tamanho_real;
    mem->dados[mem->tamanho] = 0;

    return tamanho_real;
}

// Callback do cURL para salvar imagem (.png) direto no disco
static size_t escrever_arquivo_cb(void *ptr, size_t tamanho, size_t nmemb, FILE *stream) {
    return fwrite(ptr, tamanho, nmemb, stream);
}

// Funcao auxiliar para baixar um arquivo a partir de uma URL
static bool baixar_arquivo(const char *url, const char *caminho_arquivo) {
    CURL *curl = curl_easy_init();
    if (!curl) return false;

    FILE *fp = fopen(caminho_arquivo, "wb");
    if (!fp) {
        curl_easy_cleanup(curl);
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, escrever_arquivo_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // Evita erro de certificado no Windows/MSYS2

    CURLcode res = curl_easy_perform(curl);
    fclose(fp);
    curl_easy_cleanup(curl);

    return (res == CURLE_OK);
}

ALLEGRO_BITMAP* baixar_sprite_pokemon(const char *nome_ou_id, const char *arquivo_destino) {
    CURL *curl = curl_easy_init();
    if (!curl) return NULL;

    struct Memoria chunk;
    chunk.dados = malloc(1);
    chunk.tamanho = 0;

    char url_api[256];
    snprintf(url_api, sizeof(url_api), "https://pokeapi.co/api/v2/pokemon/%s", nome_ou_id);


    curl_easy_setopt(curl, CURLOPT_URL, url_api);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, escrever_memoria_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        printf("Erro ao acessar PokeAPI para %s\n", nome_ou_id);
        free(chunk.dados);
        return NULL;
    }

    // Analisa o JSON usando cJSON
    cJSON *json = cJSON_Parse(chunk.dados);
    free(chunk.dados);

    if (!json) {
        printf("Erro ao interpretar JSON do Pokemon %s\n", nome_ou_id);
        return NULL;
    }

    ALLEGRO_BITMAP *sprite = NULL;
    cJSON *sprites = cJSON_GetObjectItemCaseSensitive(json, "sprites");
    if (sprites) {
        cJSON *front_default = cJSON_GetObjectItemCaseSensitive(sprites, "front_default");
        if (cJSON_IsString(front_default) && (front_default->valuestring != NULL)) {
            printf("Baixando imagem de %s: %s\n", nome_ou_id, front_default->valuestring);
            if (baixar_arquivo(front_default->valuestring, arquivo_destino)) {
                sprite = al_load_bitmap(arquivo_destino);
            }
        }
    }

    cJSON_Delete(json);
    return sprite;
}

void inicializar_inimigos(Inimigo inimigos[], int qtd) {
    const char *pokemons[] = {"gengar", "zubat", "haunter"};
    const char *arquivos[] = {"inimigo_0.png", "inimigo_1.png", "inimigo_2.png"};

    for (int i = 0; i < qtd; i++) {
        const char *poke = pokemons[i % 3];
        strcpy(inimigos[i].nome, poke);
        inimigos[i].sprite = baixar_sprite_pokemon(poke, arquivos[i % 3]);
        
        // Posicoes iniciais dentro da tela (ajuste conforme seus mapas)
        inimigos[i].x = (5 + i * 6) * TILE_SIZE;
        inimigos[i].y = (4 + i * 3) * TILE_SIZE;
        inimigos[i].vx = (i % 2 == 0) ? 2.0f : 0.0f;
        inimigos[i].vy = (i % 2 != 0) ? 2.0f : 0.0f;
        inimigos[i].ativo = (inimigos[i].sprite != NULL);
    }
}

void atualizar_inimigos(Inimigo inimigos[], int qtd, float player_x, float player_y, int player_w, int player_h, bool *jogador_atingido) {
    for (int i = 0; i < qtd; i++) {
        if (!inimigos[i].ativo) continue;

        // Movimentacao de patrulha
        inimigos[i].x += inimigos[i].vx;
        inimigos[i].y += inimigos[i].vy;

        // Bate e volta nas bordas da janela
        if (inimigos[i].x < TILE_SIZE || inimigos[i].x > LARGURA_JANELA - TILE_SIZE * 2) {
            inimigos[i].vx = -inimigos[i].vx;
        }
        if (inimigos[i].y < TILE_SIZE || inimigos[i].y > ALTURA_JANELA - TILE_SIZE * 2) {
            inimigos[i].vy = -inimigos[i].vy;
        }

        // Checa colisao (AABB) com o jogador (usando margem interna de 8px para ser mais justo)
        int margem = 8;
        if (player_x + margem < inimigos[i].x + TILE_SIZE - margem &&
            player_x + player_w - margem > inimigos[i].x + margem &&
            player_y + margem < inimigos[i].y + TILE_SIZE - margem &&
            player_y + player_h - margem > inimigos[i].y + margem) {
            *jogador_atingido = true;
        }
    }
}

void desenhar_inimigos(Inimigo inimigos[], int qtd) {
    for (int i = 0; i < qtd; i++) {
        if (inimigos[i].ativo && inimigos[i].sprite) {
            // Redimensiona o sprite de 96x96 da PokeAPI para o tamanho do TILE_SIZE
            al_draw_scaled_bitmap(
                inimigos[i].sprite,
                0, 0,
                al_get_bitmap_width(inimigos[i].sprite),
                al_get_bitmap_height(inimigos[i].sprite),
                inimigos[i].x,
                inimigos[i].y,
                TILE_SIZE * 1.5f, // Um pouco maior que o tile para ficar visivel
                TILE_SIZE * 1.5f,
                0
            );
        }
    }
}

void destruir_inimigos(Inimigo inimigos[], int qtd) {
    for (int i = 0; i < qtd; i++) {
        if (inimigos[i].sprite) {
            al_destroy_bitmap(inimigos[i].sprite);
            inimigos[i].sprite = NULL;
        }
    }
}
