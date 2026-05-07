#ifndef CAPTURADO_H
#define CAPTURADO_H

/* ============================================================
 * capturado.h - Gerenciamento de Digimons capturados
 * ============================================================ */

#include <sqlite3.h>
#include "especie.h"

/* --- Estrutura representando um Digimon capturado --- */
typedef struct {
    int  id;
    int  especie_id;
    char apelido[64];
    char especie_nome[128];
    int  nivel_atual;
    int  amizade;
    int  hp;
    int  ataque;
    int  defesa;
    int  velocidade;
    char data_captura[32];
    char atributo[32];
    char familia[64];
} Capturado;

/* Captura um novo Digimon (menu interativo). */
void capturado_capturar(sqlite3 *db);

/* Lista todos os Digimons capturados em tabela. */
void capturado_listar(sqlite3 *db);

/* Exibe os detalhes completos de um capturado por id. */
void capturado_detalhes(sqlite3 *db, int capturado_id);

/* Exibe detalhes de um capturado (menu interativo). */
void capturado_menu_detalhes(sqlite3 *db);

/* Aumenta amizade em 10 pontos (menu interativo). */
void capturado_interagir(sqlite3 *db);

/* Tenta evoluir um Digimon capturado (menu interativo). */
void capturado_evoluir(sqlite3 *db);

/* Recalcula stats com base na espécie e nível.
 * Aplica bônus de evolução se evolucao=1. */
void capturado_calcular_stats(Especie *esp, int nivel,
                               int evolucao,
                               int *hp, int *atk, int *def, int *vel);

/* Busca um capturado por id.
 * Retorna 1 em sucesso, 0 se não encontrado. */
int capturado_buscar_por_id(sqlite3 *db, int capturado_id, Capturado *out);

#endif /* CAPTURADO_H */
