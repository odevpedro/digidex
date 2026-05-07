#ifndef ESPECIE_H
#define ESPECIE_H

/* ============================================================
 * especie.h - Gerenciamento de espécies e evoluções
 * ============================================================ */

#include <sqlite3.h>

/* --- Estrutura representando uma espécie de Digimon --- */
typedef struct {
    int  id;
    char nome[128];
    char nivel[32];
    char atributo[32];
    char familia[64];
    int  hp_base;
    int  ataque_base;
    int  defesa_base;
    int  velocidade_base;
    char descricao[512];
} Especie;

/* --- Estrutura representando uma evolução --- */
typedef struct {
    int  id;
    int  origem_id;
    int  destino_id;
    char destino_nome[128];
    int  nivel_requerido;
    int  amizade_requerida;
    char item_requerido[128];
    char condicao_especial[256];
} Evolucao;

/* Lista todas as espécies em formato tabular. */
void especie_listar(sqlite3 *db);

/* Busca espécies por nome (LIKE parcial, case-insensitive). */
void especie_buscar_por_nome(sqlite3 *db);

/* Exibe os detalhes completos de uma espécie pelo id. */
void especie_exibir_detalhes(sqlite3 *db, int especie_id);

/* Lista evoluções disponíveis a partir de uma espécie.
 * Preenche o array evols[] e retorna a quantidade. */
int especie_listar_evolucoes(sqlite3 *db, int especie_id,
                              Evolucao *evols, int max);

/* Busca uma espécie por id.
 * Retorna 1 em sucesso, 0 se não encontrada. */
int especie_buscar_por_id(sqlite3 *db, int especie_id, Especie *out);

/* Insere os dados iniciais de espécies no banco (idempotente). */
int especie_seed(sqlite3 *db);

/* Insere os dados iniciais de evoluções no banco (idempotente). */
int evolucao_seed(sqlite3 *db);

#endif /* ESPECIE_H */
