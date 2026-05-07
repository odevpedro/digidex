#ifndef ITEM_H
#define ITEM_H

/* ============================================================
 * item.h - Gerenciamento de itens e inventário
 * ============================================================ */

#include <sqlite3.h>

/* --- Estrutura representando um item --- */
typedef struct {
    int  id;
    char nome[128];
    char descricao[256];
    int  quantidade; /* -1 se não está no inventário */
} Item;

/* Lista todos os itens cadastrados com quantidade no inventário. */
void item_listar_inventario(sqlite3 *db);

/* Adiciona quantidade de um item ao inventário (menu interativo). */
void item_adicionar_inventario(sqlite3 *db);

/* Remove 1 unidade de um item do inventário (manual). */
void item_consumir_manual(sqlite3 *db);

/* Verifica se um item existe no inventário com quantidade >= 1.
 * Retorna 1 se disponível, 0 caso contrário. */
int item_verificar_disponivel(sqlite3 *db, const char *nome_item);

/* Consome 1 unidade de um item do inventário pelo nome.
 * Retorna 1 em sucesso, 0 em falha. */
int item_consumir(sqlite3 *db, const char *nome_item);

/* Insere os dados iniciais de itens no banco (idempotente). */
int item_seed(sqlite3 *db);

/* Exibe o submenu de gerenciamento de inventário. */
void menu_inventario(sqlite3 *db);

#endif /* ITEM_H */
