#include "item.h"
#include "db.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>

/* ============================================================
 * item.c - Gerenciamento de itens e inventário
 * ============================================================ */

/* Lista todos os itens cadastrados e suas quantidades no inventário */
void item_listar_inventario(sqlite3 *db) {
    /* LEFT JOIN para incluir itens mesmo sem entrada no inventário */
    const char *sql =
        "SELECT i.id, i.nome, COALESCE(inv.quantidade, 0) as qtd "
        "FROM itens i "
        "LEFT JOIN inventario inv ON inv.item_id = i.id "
        "ORDER BY i.nome;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "item_listar_inventario");
        return;
    }

    separador();
    printf("  %-5s %-25s %-10s\n", "ID", "Nome", "Quantidade");
    separador();

    int total = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        int         id   = sqlite3_column_int(stmt, 0);
        const char *nome = (const char *)sqlite3_column_text(stmt, 1);
        int         qtd  = sqlite3_column_int(stmt, 2);
        printf("  %-5d %-25s %-10d\n",
               id, nome ? nome : "-", qtd);
        total++;
    }
    sqlite3_finalize(stmt);

    if (total == 0) {
        msg_aviso("Nenhum item cadastrado.");
    } else {
        separador();
        printf("  Total: %d tipo(s) de item.\n", total);
    }
}

/* Adiciona quantidade de um item ao inventário */
void item_adicionar_inventario(sqlite3 *db) {
    /* Mostra itens disponíveis */
    item_listar_inventario(db);

    int item_id = 0;
    int tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Escolha o ID do item: ", &item_id, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Muitas tentativas invalidas. Voltando ao menu.");
        return;
    }

    /* Valida se o item existe */
    const char *sql_check = "SELECT nome FROM itens WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(db, sql_check, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, item_id);
    int existe = (sqlite3_step(stmt) == SQLITE_ROW);
    char nome_item[MAX_ITEM_NOME] = "";
    if (existe) {
        const char *tmp = (const char *)sqlite3_column_text(stmt, 0);
        strncpy(nome_item, tmp ? tmp : "", sizeof(nome_item) - 1);
    }
    sqlite3_finalize(stmt);

    if (!existe) {
        msg_erro("Item nao encontrado.");
        return;
    }

    int quantidade = 0;
    tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Quantidade a adicionar: ", &quantidade, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS || quantidade <= 0) {
        msg_erro("Quantidade invalida.");
        return;
    }

    /* INSERT OR REPLACE incrementando quantidade */
    const char *sql_upsert =
        "INSERT INTO inventario (item_id, quantidade) VALUES (?, ?) "
        "ON CONFLICT(item_id) DO UPDATE SET quantidade = quantidade + excluded.quantidade;";

    sqlite3_prepare_v2(db, sql_upsert, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, item_id);
    sqlite3_bind_int(stmt, 2, quantidade);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc == SQLITE_DONE) {
        char msg[256];
        snprintf(msg, sizeof(msg), "%dx %s adicionado(s) ao inventario.", quantidade, nome_item);
        msg_sucesso(msg);
    } else {
        db_erro(db, "item_adicionar_inventario");
    }
}

/* Remove 1 unidade de um item do inventário (manual) */
void item_consumir_manual(sqlite3 *db) {
    item_listar_inventario(db);

    int item_id = 0;
    int tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Escolha o ID do item para consumir: ", &item_id, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Muitas tentativas invalidas.");
        return;
    }

    /* Verifica quantidade disponível */
    const char *sql_qtd =
        "SELECT i.nome, inv.quantidade FROM inventario inv "
        "JOIN itens i ON i.id = inv.item_id "
        "WHERE inv.item_id = ?;";

    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(db, sql_qtd, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, item_id);

    char nome_item[MAX_ITEM_NOME] = "";
    int qtd = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *tmp = (const char *)sqlite3_column_text(stmt, 0);
        strncpy(nome_item, tmp ? tmp : "", sizeof(nome_item) - 1);
        qtd = sqlite3_column_int(stmt, 1);
    }
    sqlite3_finalize(stmt);

    if (nome_item[0] == '\0') {
        msg_erro("Item nao encontrado no inventario.");
        return;
    }
    if (qtd <= 0) {
        msg_aviso("Voce nao possui este item.");
        return;
    }

    /* Decrementa 1 unidade */
    const char *sql_upd =
        "UPDATE inventario SET quantidade = quantidade - 1 WHERE item_id = ?;";
    sqlite3_prepare_v2(db, sql_upd, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, item_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc == SQLITE_DONE) {
        char msg[256];
        snprintf(msg, sizeof(msg), "1x %s consumido. Restam %d.", nome_item, qtd - 1);
        msg_sucesso(msg);
    } else {
        db_erro(db, "item_consumir_manual");
    }
}

/* Verifica se um item está disponível no inventário */
int item_verificar_disponivel(sqlite3 *db, const char *nome_item) {
    const char *sql =
        "SELECT inv.quantidade FROM inventario inv "
        "JOIN itens i ON i.id = inv.item_id "
        "WHERE i.nome = ? COLLATE NOCASE AND inv.quantidade >= 1;";

    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    sqlite3_bind_text(stmt, 1, nome_item, -1, SQLITE_STATIC);

    int disponivel = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return disponivel;
}

/* Consome 1 unidade de um item do inventário pelo nome */
int item_consumir(sqlite3 *db, const char *nome_item) {
    if (!item_verificar_disponivel(db, nome_item)) {
        return 0;
    }

    const char *sql =
        "UPDATE inventario SET quantidade = quantidade - 1 "
        "WHERE item_id = (SELECT id FROM itens WHERE nome = ? COLLATE NOCASE);";

    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    sqlite3_bind_text(stmt, 1, nome_item, -1, SQLITE_STATIC);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return (rc == SQLITE_DONE && sqlite3_changes(db) > 0);
}

/* Seed de itens */
int item_seed(sqlite3 *db) {
    static const struct {
        const char *nome, *descricao;
    } itens[] = {
        {"Digivice",      "Cristal antigo que evolui Digimons em sua forma perfeita."},
        {"Coragem Crest", "Emblema de coragem para evolucoes de padrao Vaccine."},
        {"Amizade Crest", "Emblema de amizade para evolucoes mais poderosas."},
    };

    const char *sql =
        "INSERT OR IGNORE INTO itens (nome, descricao) VALUES (?, ?);";

    int n = (int)(sizeof(itens) / sizeof(itens[0]));
    int inseridos = 0;

    for (int i = 0; i < n; i++) {
        sqlite3_stmt *stmt = NULL;
        sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        sqlite3_bind_text(stmt, 1, itens[i].nome,     -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, itens[i].descricao,-1, SQLITE_STATIC);
        int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) inseridos++;
        sqlite3_finalize(stmt);
    }

    printf("  Itens: %d inserido(s), %d ja existia(m).\n",
           inseridos, n - inseridos);
    return 1;
}

/* Submenu de gerenciamento de inventário */
void menu_inventario(sqlite3 *db) {
    int opcao = 0;
    int tentativas;

    printf("\n  === Gerenciar Inventario ===\n");
    printf("  1. Listar inventario\n");
    printf("  2. Adicionar item\n");
    printf("  3. Consumir item (manual)\n");
    printf("  0. Voltar\n");

    tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Opcao: ", &opcao, 1)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) opcao = 0;

    switch (opcao) {
        case 1: item_listar_inventario(db);  break;
        case 2: item_adicionar_inventario(db); break;
        case 3: item_consumir_manual(db);    break;
        case 0: break;
        default: msg_erro("Opcao invalida."); break;
    }
}
