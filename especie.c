#include "especie.h"
#include "db.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>

/* ============================================================
 * especie.c - Gerenciamento de espécies e evoluções
 * ============================================================ */

/* Lista todas as espécies em formato tabular */
void especie_listar(sqlite3 *db) {
    const char *sql =
        "SELECT id, nome, nivel, atributo FROM especies ORDER BY id;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "especie_listar");
        return;
    }

    separador();
    printf("  %-5s %-20s %-15s %-10s\n", "ID", "Nome", "Nivel", "Atributo");
    separador();

    int total = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        int   id       = sqlite3_column_int(stmt, 0);
        const char *nome     = (const char *)sqlite3_column_text(stmt, 1);
        const char *nivel    = (const char *)sqlite3_column_text(stmt, 2);
        const char *atributo = (const char *)sqlite3_column_text(stmt, 3);

        printf("  %-5d %-20s %-15s %-10s\n",
               id,
               nome     ? nome     : "-",
               nivel    ? nivel    : "-",
               atributo ? atributo : "-");
        total++;
    }

    sqlite3_finalize(stmt);

    if (total == 0) {
        msg_aviso("Nenhuma especie cadastrada. Use a opcao 9 para popular os dados.");
    } else {
        separador();
        printf("  Total: %d especie(s).\n", total);
    }
}

/* Busca espécies por nome usando LIKE */
void especie_buscar_por_nome(sqlite3 *db) {
    char termo[MAX_NOME];

    if (!ler_linha("  Digite o nome (ou parte): ", termo, sizeof(termo))) {
        msg_erro("Entrada invalida.");
        return;
    }

    /* Monta o padrão LIKE: %termo% */
    char padrao[MAX_NOME + 2];
    snprintf(padrao, sizeof(padrao), "%%%s%%", termo);

    const char *sql =
        "SELECT id FROM especies "
        "WHERE nome LIKE ? COLLATE NOCASE "
        "ORDER BY id;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "especie_buscar_por_nome");
        return;
    }

    sqlite3_bind_text(stmt, 1, padrao, -1, SQLITE_STATIC);

    int encontrou = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        int especie_id = sqlite3_column_int(stmt, 0);
        especie_exibir_detalhes(db, especie_id);
        encontrou = 1;
    }
    sqlite3_finalize(stmt);

    if (!encontrou) {
        msg_aviso("Nenhuma especie encontrada com esse nome.");
    }
}

/* Exibe os detalhes completos de uma espécie */
void especie_exibir_detalhes(sqlite3 *db, int especie_id) {
    Especie esp;
    if (!especie_buscar_por_id(db, especie_id, &esp)) {
        msg_erro("Especie nao encontrada.");
        return;
    }

    separador();
    printf("  ID       : %d\n",   esp.id);
    printf("  Nome     : %s\n",   esp.nome);
    printf("  Nivel    : %s\n",   esp.nivel);
    printf("  Atributo : %s\n",   esp.atributo);
    printf("  Familia  : %s\n",   esp.familia);
    printf("  HP base  : %d\n",   esp.hp_base);
    printf("  ATK base : %d\n",   esp.ataque_base);
    printf("  DEF base : %d\n",   esp.defesa_base);
    printf("  VEL base : %d\n",   esp.velocidade_base);
    printf("  Descricao: %s\n",   esp.descricao);

    /* Lista evoluções desta espécie */
    Evolucao evols[16];
    int n = especie_listar_evolucoes(db, especie_id, evols, 16);
    if (n > 0) {
        printf("\n  Evolucoes possiveis:\n");
        for (int i = 0; i < n; i++) {
            printf("    -> %-20s | Nivel: %-3d | Amizade: %-3d",
                   evols[i].destino_nome,
                   evols[i].nivel_requerido,
                   evols[i].amizade_requerida);
            if (evols[i].item_requerido[0])
                printf(" | Item: %s", evols[i].item_requerido);
            if (evols[i].condicao_especial[0])
                printf(" | Cond: %s", evols[i].condicao_especial);
            printf("\n");
        }
    } else {
        printf("\n  Sem evolucoes registradas para esta especie.\n");
    }
    separador();
}

/* Busca uma espécie por id, preenchendo a struct Especie */
int especie_buscar_por_id(sqlite3 *db, int especie_id, Especie *out) {
    const char *sql =
        "SELECT id, nome, nivel, atributo, familia, "
        "       hp_base, ataque_base, defesa_base, velocidade_base, descricao "
        "FROM especies WHERE id = ?;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "especie_buscar_por_id");
        return 0;
    }

    sqlite3_bind_int(stmt, 1, especie_id);

    int found = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        out->id             = sqlite3_column_int(stmt, 0);

        /* Copia strings com segurança */
        const char *tmp;

        tmp = (const char *)sqlite3_column_text(stmt, 1);
        strncpy(out->nome, tmp ? tmp : "", sizeof(out->nome) - 1);
        out->nome[sizeof(out->nome) - 1] = '\0';

        tmp = (const char *)sqlite3_column_text(stmt, 2);
        strncpy(out->nivel, tmp ? tmp : "", sizeof(out->nivel) - 1);
        out->nivel[sizeof(out->nivel) - 1] = '\0';

        tmp = (const char *)sqlite3_column_text(stmt, 3);
        strncpy(out->atributo, tmp ? tmp : "", sizeof(out->atributo) - 1);
        out->atributo[sizeof(out->atributo) - 1] = '\0';

        tmp = (const char *)sqlite3_column_text(stmt, 4);
        strncpy(out->familia, tmp ? tmp : "", sizeof(out->familia) - 1);
        out->familia[sizeof(out->familia) - 1] = '\0';

        out->hp_base         = sqlite3_column_int(stmt, 5);
        out->ataque_base     = sqlite3_column_int(stmt, 6);
        out->defesa_base     = sqlite3_column_int(stmt, 7);
        out->velocidade_base = sqlite3_column_int(stmt, 8);

        tmp = (const char *)sqlite3_column_text(stmt, 9);
        strncpy(out->descricao, tmp ? tmp : "", sizeof(out->descricao) - 1);
        out->descricao[sizeof(out->descricao) - 1] = '\0';

        found = 1;
    }
    sqlite3_finalize(stmt);
    return found;
}

/* Lista evoluções disponíveis a partir de uma espécie */
int especie_listar_evolucoes(sqlite3 *db, int especie_id,
                              Evolucao *evols, int max) {
    const char *sql =
        "SELECT e.id, e.origem_id, e.destino_id, sp.nome, "
        "       e.nivel_requerido, e.amizade_requerida, "
        "       COALESCE(e.item_requerido,''), COALESCE(e.condicao_especial,'') "
        "FROM evolucoes e "
        "JOIN especies sp ON sp.id = e.destino_id "
        "WHERE e.origem_id = ? "
        "ORDER BY e.nivel_requerido;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "especie_listar_evolucoes");
        return 0;
    }

    sqlite3_bind_int(stmt, 1, especie_id);

    int n = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW && n < max) {
        evols[n].id                = sqlite3_column_int(stmt, 0);
        evols[n].origem_id         = sqlite3_column_int(stmt, 1);
        evols[n].destino_id        = sqlite3_column_int(stmt, 2);

        const char *tmp;

        tmp = (const char *)sqlite3_column_text(stmt, 3);
        strncpy(evols[n].destino_nome, tmp ? tmp : "", sizeof(evols[n].destino_nome) - 1);
        evols[n].destino_nome[sizeof(evols[n].destino_nome) - 1] = '\0';

        evols[n].nivel_requerido   = sqlite3_column_int(stmt, 4);
        evols[n].amizade_requerida = sqlite3_column_int(stmt, 5);

        tmp = (const char *)sqlite3_column_text(stmt, 6);
        strncpy(evols[n].item_requerido, tmp ? tmp : "", sizeof(evols[n].item_requerido) - 1);
        evols[n].item_requerido[sizeof(evols[n].item_requerido) - 1] = '\0';

        tmp = (const char *)sqlite3_column_text(stmt, 7);
        strncpy(evols[n].condicao_especial, tmp ? tmp : "", sizeof(evols[n].condicao_especial) - 1);
        evols[n].condicao_especial[sizeof(evols[n].condicao_especial) - 1] = '\0';

        n++;
    }
    sqlite3_finalize(stmt);
    return n;
}

/* ---- Seed de espécies ---- */
int especie_seed(sqlite3 *db) {
    /* Dados das espécies: nome, nivel, atributo, familia,
       hp_base, atk_base, def_base, vel_base, descricao */
    const char *sql =
        "INSERT OR IGNORE INTO especies "
        "(nome, nivel, atributo, familia, hp_base, ataque_base, defesa_base, velocidade_base, descricao) "
        "VALUES (?,?,?,?,?,?,?,?,?);";

    static const struct {
        const char *nome, *nivel, *atributo, *familia;
        int hp, atk, def, vel;
        const char *descricao;
    } dados[] = {
        {"Botamon",       "Fresh",       "Free",    "Botamon",
         20,  10,  8,  5,
         "A forma recém-nascida de Agumon. Um pequeno ser coberto de pelos pretos."},
        {"Koromon",       "In-Training", "Free",    "Botamon",
         30,  15, 12,  8,
         "A forma infantil de Agumon. Tem um corpo arredondado com orelhas grandes."},
        {"Agumon",        "Rookie",      "Vaccine", "Botamon",
         50,  30, 25, 15,
         "Digimon reptiliano de tipo Vaccine. Lanca bolas de fogo com suas garras afiadas."},
        {"Greymon",       "Champion",    "Vaccine", "Botamon",
         80,  50, 40, 25,
         "A forma adulta de Agumon. Um poderoso dinossauro de tipo Vaccine com um casco osseo no cranio."},
        {"MetalGreymon",  "Ultimate",    "Vaccine", "Botamon",
        120,  75, 60, 35,
         "A forma perfeita de Greymon. Possui um brao metalico e lancadores de misseis."},
        {"WarGreymon",    "Mega",        "Vaccine", "Botamon",
        150, 100, 80, 45,
         "A forma definitiva de MetalGreymon. Usa as Garras de Dramon para destruir qualquer inimigo."},
        {"SkullGreymon",  "Ultimate",    "Virus",   "Botamon",
        110,  85, 45, 30,
         "A forma corrompida de Greymon. Resultado de uma digievolucao fracassada causada por excesso de combate."},
        {"Gabumon",       "Rookie",      "Data",    "Gabumon",
         45,  28, 30, 18,
         "Digimon que usa a pele de um Garurumon como casaco. Leal e gentil por natureza."},
        {"Garurumon",     "Champion",    "Data",    "Gabumon",
         75,  48, 50, 28,
         "Lobo Digimon de tipo Data. Extremamente veloz e poderoso com seu Lobisomem Congelante."},
        {"WereGarurumon", "Ultimate",    "Data",    "Gabumon",
        115,  70, 70, 40,
         "A forma perfeita de Garurumon. Digimon humanoide lobo com poder e agilidade impressionantes."},
        {"MetalGarurumon","Mega",        "Data",    "Gabumon",
        145,  95, 90, 50,
         "A forma definitiva de WereGarurumon. Um lobo metalico com sistemas de armas avancados."},
    };

    int n = (int)(sizeof(dados) / sizeof(dados[0]));
    int inseridos = 0;

    for (int i = 0; i < n; i++) {
        sqlite3_stmt *stmt = NULL;
        int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        if (rc != SQLITE_OK) {
            db_erro(db, "especie_seed prepare");
            continue;
        }
        sqlite3_bind_text(stmt, 1, dados[i].nome,     -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, dados[i].nivel,    -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 3, dados[i].atributo, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 4, dados[i].familia,  -1, SQLITE_STATIC);
        sqlite3_bind_int (stmt, 5, dados[i].hp);
        sqlite3_bind_int (stmt, 6, dados[i].atk);
        sqlite3_bind_int (stmt, 7, dados[i].def);
        sqlite3_bind_int (stmt, 8, dados[i].vel);
        sqlite3_bind_text(stmt, 9, dados[i].descricao,-1, SQLITE_STATIC);

        rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) {
            /* Verifica se realmente inseriu (não foi ignorado) */
            if (sqlite3_changes(db) > 0) inseridos++;
        } else {
            db_erro(db, "especie_seed step");
        }
        sqlite3_finalize(stmt);
    }

    printf("  Especies: %d inserida(s), %d ja existia(m).\n",
           inseridos, n - inseridos);
    return 1;
}

/* ---- Seed de evoluções ---- */
int evolucao_seed(sqlite3 *db) {
    /* Busca o id de uma espécie pelo nome */
    const char *sql_id = "SELECT id FROM especies WHERE nome = ?;";

    /* Dados das evoluções:
       origem, destino, nivel_req, amizade_req, item_req, condicao */
    static const struct {
        const char *origem, *destino;
        int nivel_req, amizade_req;
        const char *item_req, *condicao;
    } evo[] = {
        {"Botamon",       "Koromon",        3,  0, NULL,           NULL},
        {"Koromon",       "Agumon",         5,  0, NULL,           NULL},
        {"Agumon",        "Greymon",       15, 30, NULL,           NULL},
        {"Greymon",       "MetalGreymon",  30,  0, "Digivice",     NULL},
        {"Greymon",       "SkullGreymon",  25,  0, NULL,           "Falha na Digievolucao"},
        {"MetalGreymon",  "WarGreymon",    45,  0, "Coragem Crest",NULL},
        {"Gabumon",       "Garurumon",     15, 30, NULL,           NULL},
        {"Garurumon",     "WereGarurumon", 30,  0, "Digivice",     NULL},
        {"WereGarurumon", "MetalGarurumon",45,  0, "Amizade Crest",NULL},
    };

    const char *sql_ins =
        "INSERT OR IGNORE INTO evolucoes "
        "(origem_id, destino_id, nivel_requerido, amizade_requerida, item_requerido, condicao_especial) "
        "VALUES (?,?,?,?,?,?);";

    int n = (int)(sizeof(evo) / sizeof(evo[0]));
    int inseridos = 0;

    for (int i = 0; i < n; i++) {
        /* Busca o id da espécie de origem */
        int origem_id = 0;
        {
            sqlite3_stmt *s = NULL;
            sqlite3_prepare_v2(db, sql_id, -1, &s, NULL);
            sqlite3_bind_text(s, 1, evo[i].origem, -1, SQLITE_STATIC);
            if (sqlite3_step(s) == SQLITE_ROW) origem_id = sqlite3_column_int(s, 0);
            sqlite3_finalize(s);
        }
        /* Busca o id da espécie de destino */
        int destino_id = 0;
        {
            sqlite3_stmt *s = NULL;
            sqlite3_prepare_v2(db, sql_id, -1, &s, NULL);
            sqlite3_bind_text(s, 1, evo[i].destino, -1, SQLITE_STATIC);
            if (sqlite3_step(s) == SQLITE_ROW) destino_id = sqlite3_column_int(s, 0);
            sqlite3_finalize(s);
        }

        if (!origem_id || !destino_id) {
            fprintf(stderr, "  [AVISO] Especie nao encontrada para evolucao: %s -> %s\n",
                    evo[i].origem, evo[i].destino);
            continue;
        }

        sqlite3_stmt *stmt = NULL;
        int rc = sqlite3_prepare_v2(db, sql_ins, -1, &stmt, NULL);
        if (rc != SQLITE_OK) {
            db_erro(db, "evolucao_seed prepare");
            continue;
        }
        sqlite3_bind_int (stmt, 1, origem_id);
        sqlite3_bind_int (stmt, 2, destino_id);
        sqlite3_bind_int (stmt, 3, evo[i].nivel_req);
        sqlite3_bind_int (stmt, 4, evo[i].amizade_req);
        if (evo[i].item_req)
            sqlite3_bind_text(stmt, 5, evo[i].item_req, -1, SQLITE_STATIC);
        else
            sqlite3_bind_null(stmt, 5);
        if (evo[i].condicao)
            sqlite3_bind_text(stmt, 6, evo[i].condicao, -1, SQLITE_STATIC);
        else
            sqlite3_bind_null(stmt, 6);

        rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) inseridos++;
        else if (rc != SQLITE_DONE) db_erro(db, "evolucao_seed step");

        sqlite3_finalize(stmt);
    }

    printf("  Evolucoes: %d inserida(s), %d ja existia(m).\n",
           inseridos, n - inseridos);
    return 1;
}
