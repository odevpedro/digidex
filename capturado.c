#include "capturado.h"
#include "especie.h"
#include "item.h"
#include "db.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* ============================================================
 * capturado.c - Gerenciamento de Digimons capturados
 * ============================================================ */

/* Calcula os stats de um Digimon com base na espécie e nível */
void capturado_calcular_stats(Especie *esp, int nivel,
                               int evolucao,
                               int *hp, int *atk, int *def, int *vel) {
    *hp  = esp->hp_base         + nivel * 10;
    *atk = esp->ataque_base     + nivel * 3;
    *def = esp->defesa_base     + nivel * 3;
    *vel = esp->velocidade_base + nivel * 2;

    /* Bônus de evolução */
    if (evolucao) {
        *hp  += BONUS_HP;
        *atk += BONUS_ATAQUE;
        *def += BONUS_DEFESA;
        *vel += BONUS_VELOCIDADE;
    }

    /* Garante que stats não excedam o limite máximo */
    if (*hp  > STAT_MAX) *hp  = STAT_MAX;
    if (*atk > STAT_MAX) *atk = STAT_MAX;
    if (*def > STAT_MAX) *def = STAT_MAX;
    if (*vel > STAT_MAX) *vel = STAT_MAX;
}

/* Busca um capturado por id, preenchendo a struct Capturado */
int capturado_buscar_por_id(sqlite3 *db, int capturado_id, Capturado *out) {
    const char *sql =
        "SELECT c.id, c.especie_id, c.apelido, e.nome, "
        "       c.nivel_atual, c.amizade, c.hp, c.ataque, c.defesa, c.velocidade, "
        "       c.data_captura, e.atributo, e.familia "
        "FROM capturados c "
        "JOIN especies e ON e.id = c.especie_id "
        "WHERE c.id = ?;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "capturado_buscar_por_id");
        return 0;
    }

    sqlite3_bind_int(stmt, 1, capturado_id);

    int found = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *tmp;

        out->id         = sqlite3_column_int(stmt, 0);
        out->especie_id = sqlite3_column_int(stmt, 1);

        tmp = (const char *)sqlite3_column_text(stmt, 2);
        strncpy(out->apelido, tmp ? tmp : "", sizeof(out->apelido) - 1);
        out->apelido[sizeof(out->apelido) - 1] = '\0';

        tmp = (const char *)sqlite3_column_text(stmt, 3);
        strncpy(out->especie_nome, tmp ? tmp : "", sizeof(out->especie_nome) - 1);
        out->especie_nome[sizeof(out->especie_nome) - 1] = '\0';

        out->nivel_atual = sqlite3_column_int(stmt, 4);
        out->amizade     = sqlite3_column_int(stmt, 5);
        out->hp          = sqlite3_column_int(stmt, 6);
        out->ataque      = sqlite3_column_int(stmt, 7);
        out->defesa      = sqlite3_column_int(stmt, 8);
        out->velocidade  = sqlite3_column_int(stmt, 9);

        tmp = (const char *)sqlite3_column_text(stmt, 10);
        strncpy(out->data_captura, tmp ? tmp : "", sizeof(out->data_captura) - 1);
        out->data_captura[sizeof(out->data_captura) - 1] = '\0';

        tmp = (const char *)sqlite3_column_text(stmt, 11);
        strncpy(out->atributo, tmp ? tmp : "", sizeof(out->atributo) - 1);
        out->atributo[sizeof(out->atributo) - 1] = '\0';

        tmp = (const char *)sqlite3_column_text(stmt, 12);
        strncpy(out->familia, tmp ? tmp : "", sizeof(out->familia) - 1);
        out->familia[sizeof(out->familia) - 1] = '\0';

        found = 1;
    }
    sqlite3_finalize(stmt);
    return found;
}

/* Lista todos os Digimons capturados */
void capturado_listar(sqlite3 *db) {
    const char *sql =
        "SELECT c.id, c.apelido, e.nome, c.nivel_atual, c.amizade, "
        "       c.hp, c.ataque, c.defesa, c.velocidade "
        "FROM capturados c "
        "JOIN especies e ON e.id = c.especie_id "
        "ORDER BY c.id;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "capturado_listar");
        return;
    }

    separador();
    printf("  %-4s %-15s %-15s %-5s %-7s %-5s %-5s %-5s %-5s\n",
           "ID", "Apelido", "Especie", "Nivel", "Amizad", "HP", "ATK", "DEF", "VEL");
    separador();

    int total = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        printf("  %-4d %-15s %-15s %-5d %-7d %-5d %-5d %-5d %-5d\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               (const char *)sqlite3_column_text(stmt, 2),
               sqlite3_column_int(stmt, 3),
               sqlite3_column_int(stmt, 4),
               sqlite3_column_int(stmt, 5),
               sqlite3_column_int(stmt, 6),
               sqlite3_column_int(stmt, 7),
               sqlite3_column_int(stmt, 8));
        total++;
    }
    sqlite3_finalize(stmt);

    if (total == 0) {
        msg_aviso("Nenhum Digimon capturado. Use a opcao 3 para capturar.");
    } else {
        separador();
        printf("  Total: %d Digimon(s) capturado(s).\n", total);
    }
}

/* Captura um novo Digimon */
void capturado_capturar(sqlite3 *db) {
    /* Mostra lista de espécies */
    printf("\n  === Especies disponiveis ===\n");
    especie_listar(db);

    int especie_id = 0;
    int tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Escolha o ID da especie: ", &especie_id, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Muitas tentativas invalidas. Voltando ao menu.");
        return;
    }

    /* Valida se a espécie existe */
    Especie esp;
    if (!especie_buscar_por_id(db, especie_id, &esp)) {
        msg_erro("Especie nao encontrada.");
        return;
    }

    /* Pede apelido */
    char apelido[MAX_APELIDO];
    tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_linha("  Informe o apelido (max 64 chars): ", apelido, sizeof(apelido))) break;
        msg_erro("Apelido nao pode ser vazio.");
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Apelido invalido. Voltando ao menu.");
        return;
    }

    /* Calcula stats iniciais (nivel 1, sem bônus de evolução) */
    int hp, atk, def, vel;
    capturado_calcular_stats(&esp, 1, 0, &hp, &atk, &def, &vel);

    /* Gera data atual */
    char data[32];
    data_iso8601(data, sizeof(data));

    /* INSERT com transação */
    if (!db_begin(db)) return;

    const char *sql =
        "INSERT INTO capturados "
        "(especie_id, apelido, nivel_atual, amizade, hp, ataque, defesa, velocidade, data_captura) "
        "VALUES (?, ?, 1, 0, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "capturado_capturar prepare");
        db_rollback(db);
        return;
    }

    sqlite3_bind_int (stmt, 1, especie_id);
    sqlite3_bind_text(stmt, 2, apelido, -1, SQLITE_STATIC);
    sqlite3_bind_int (stmt, 3, hp);
    sqlite3_bind_int (stmt, 4, atk);
    sqlite3_bind_int (stmt, 5, def);
    sqlite3_bind_int (stmt, 6, vel);
    sqlite3_bind_text(stmt, 7, data,    -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        db_erro(db, "capturado_capturar step");
        db_rollback(db);
        return;
    }

    if (!db_commit(db)) {
        db_rollback(db);
        return;
    }

    printf("\n  Parabens! %s (%s) foi capturado!\n", apelido, esp.nome);
    printf("  HP: %d | ATK: %d | DEF: %d | VEL: %d\n", hp, atk, def, vel);
    msg_sucesso("Digimon capturado com sucesso!");
}

/* Exibe os detalhes completos de um capturado */
void capturado_detalhes(sqlite3 *db, int capturado_id) {
    Capturado cap;
    if (!capturado_buscar_por_id(db, capturado_id, &cap)) {
        msg_erro("Digimon capturado nao encontrado.");
        return;
    }

    separador();
    printf("  === %s ===\n", cap.apelido);
    printf("  ID capturado : %d\n",  cap.id);
    printf("  Especie      : %s\n",  cap.especie_nome);
    printf("  Nivel atual  : %d\n",  cap.nivel_atual);
    printf("  Amizade      : %d/100\n", cap.amizade);
    printf("  HP           : %d\n",  cap.hp);
    printf("  Ataque       : %d\n",  cap.ataque);
    printf("  Defesa       : %d\n",  cap.defesa);
    printf("  Velocidade   : %d\n",  cap.velocidade);
    printf("  Atributo     : %s\n",  cap.atributo);
    printf("  Familia      : %s\n",  cap.familia);
    printf("  Capturado em : %s\n",  cap.data_captura);

    /* Mostra evoluções disponíveis com status de requisitos */
    Evolucao evols[16];
    int n = especie_listar_evolucoes(db, cap.especie_id, evols, 16);

    if (n > 0) {
        printf("\n  Evolucoes possiveis:\n");
        separador();
        for (int i = 0; i < n; i++) {
            int ok_nivel    = cap.nivel_atual >= evols[i].nivel_requerido;
            int ok_amizade  = cap.amizade     >= evols[i].amizade_requerida;
            int ok_item     = 1;
            if (evols[i].item_requerido[0])
                ok_item = item_verificar_disponivel(db, evols[i].item_requerido);

            printf("  [ID:%d] -> %-18s\n", evols[i].id, evols[i].destino_nome);
            printf("    Nivel  req: %-3d  %s\n",
                   evols[i].nivel_requerido, ok_nivel ? "[OK]" : "[FALTA]");
            printf("    Amizade req: %-3d %s\n",
                   evols[i].amizade_requerida, ok_amizade ? "[OK]" : "[FALTA]");
            if (evols[i].item_requerido[0])
                printf("    Item req: %-20s %s\n",
                       evols[i].item_requerido, ok_item ? "[OK]" : "[FALTA]");
            if (evols[i].condicao_especial[0])
                printf("    Condicao: %s\n", evols[i].condicao_especial);
        }
        separador();
    } else {
        printf("\n  Sem evolucoes registradas para esta especie.\n");
        separador();
    }
}

/* Menu interativo de detalhes */
void capturado_menu_detalhes(sqlite3 *db) {
    capturado_listar(db);

    int cap_id = 0;
    int tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Informe o ID do Digimon: ", &cap_id, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Muitas tentativas invalidas.");
        return;
    }

    capturado_detalhes(db, cap_id);
}

/* Aumenta amizade em 10 pontos */
void capturado_interagir(sqlite3 *db) {
    capturado_listar(db);

    int cap_id = 0;
    int tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Informe o ID do Digimon para interagir: ", &cap_id, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Muitas tentativas invalidas.");
        return;
    }

    Capturado cap;
    if (!capturado_buscar_por_id(db, cap_id, &cap)) {
        msg_erro("Digimon nao encontrado.");
        return;
    }

    int nova_amizade = cap.amizade + 10;
    if (nova_amizade > AMIZADE_MAX) nova_amizade = AMIZADE_MAX;

    const char *sql = "UPDATE capturados SET amizade = ? WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, nova_amizade);
    sqlite3_bind_int(stmt, 2, cap_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc == SQLITE_DONE) {
        printf("\n  %s ficou mais feliz! Amizade: %d/100\n",
               cap.apelido, nova_amizade);

        /* Frase temática por nível de amizade */
        if (nova_amizade == AMIZADE_MAX)
            printf("  \"%s te adora! Voce e o melhor parceiro do mundo Digital!\"\n", cap.apelido);
        else if (nova_amizade >= 70)
            printf("  \"%s confia em voce de verdade.\"\n", cap.apelido);
        else if (nova_amizade >= 40)
            printf("  \"%s esta se acostumando com voce.\"\n", cap.apelido);
        else
            printf("  \"%s esta aprendendo a te conhecer.\"\n", cap.apelido);

        msg_sucesso("Amizade aumentada!");
    } else {
        db_erro(db, "capturado_interagir");
    }
}

/* Tenta evoluir um Digimon capturado */
void capturado_evoluir(sqlite3 *db) {
    /* Inicializa seed aleatório para condições especiais */
    srand((unsigned int)time(NULL));

    capturado_listar(db);

    int cap_id = 0;
    int tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Informe o ID do Digimon: ", &cap_id, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Muitas tentativas invalidas.");
        return;
    }

    Capturado cap;
    if (!capturado_buscar_por_id(db, cap_id, &cap)) {
        msg_erro("Digimon nao encontrado.");
        return;
    }

    /* Busca evoluções disponíveis */
    Evolucao evols[16];
    int n = especie_listar_evolucoes(db, cap.especie_id, evols, 16);

    if (n == 0) {
        msg_aviso("Este Digimon nao possui evolucoes registradas.");
        return;
    }

    /* Exibe evoluções */
    printf("\n  Evolucoes de %s (%s):\n", cap.apelido, cap.especie_nome);
    separador();
    for (int i = 0; i < n; i++) {
        int ok_nivel   = cap.nivel_atual >= evols[i].nivel_requerido;
        int ok_amizade = cap.amizade     >= evols[i].amizade_requerida;
        int ok_item    = 1;
        if (evols[i].item_requerido[0])
            ok_item = item_verificar_disponivel(db, evols[i].item_requerido);

        printf("  [%d] -> %-18s | Nivel: %d %s | Amizade: %d %s",
               evols[i].id,
               evols[i].destino_nome,
               evols[i].nivel_requerido, ok_nivel ? "[OK]" : "[FALTA]",
               evols[i].amizade_requerida, ok_amizade ? "[OK]" : "[FALTA]");

        if (evols[i].item_requerido[0])
            printf(" | Item: %s %s", evols[i].item_requerido, ok_item ? "[OK]" : "[FALTA]");
        if (evols[i].condicao_especial[0])
            printf(" | Cond: %s", evols[i].condicao_especial);
        printf("\n");
    }
    separador();

    int evo_id = 0;
    tentativas = 0;
    while (tentativas < MAX_TENTATIVAS) {
        if (ler_inteiro("  Escolha o ID da evolucao: ", &evo_id, 0)) break;
        tentativas++;
    }
    if (tentativas == MAX_TENTATIVAS) {
        msg_erro("Muitas tentativas invalidas.");
        return;
    }

    /* Encontra a evolução escolhida */
    Evolucao *evo = NULL;
    for (int i = 0; i < n; i++) {
        if (evols[i].id == evo_id) {
            evo = &evols[i];
            break;
        }
    }
    if (!evo) {
        msg_erro("Evolucao nao encontrada.");
        return;
    }

    /* Valida todos os requisitos */
    int pode_evoluir = 1;

    if (cap.nivel_atual < evo->nivel_requerido) {
        printf("  [FALTA] Nivel insuficiente. Necessario: %d, Atual: %d\n",
               evo->nivel_requerido, cap.nivel_atual);
        pode_evoluir = 0;
    }
    if (cap.amizade < evo->amizade_requerida) {
        printf("  [FALTA] Amizade insuficiente. Necessario: %d, Atual: %d\n",
               evo->amizade_requerida, cap.amizade);
        pode_evoluir = 0;
    }
    if (evo->item_requerido[0] && !item_verificar_disponivel(db, evo->item_requerido)) {
        printf("  [FALTA] Item '%s' nao disponivel no inventario.\n",
               evo->item_requerido);
        pode_evoluir = 0;
    }

    if (!pode_evoluir) {
        msg_erro("Requisitos nao atendidos. Evolucao cancelada.");
        return;
    }

    /* Condição especial: 30% de chance de falha */
    if (evo->condicao_especial[0]) {
        printf("\n  [AVISO] Condicao especial: %s\n", evo->condicao_especial);
        printf("  Ha 30%% de chance de falha!\n");
        if (!confirmar("  Deseja tentar mesmo assim?")) return;

        int sorte = rand() % 10;
        if (sorte < 3) {
            /* Falha! */
            printf("\n  A digievolucao FALHOU! %s nao conseguiu evoluir.\n", cap.apelido);
            /* Consome o item mesmo na falha (se houver) */
            if (evo->item_requerido[0]) {
                item_consumir(db, evo->item_requerido);
            }
            return;
        }
        printf("  A energia foi suficiente! A evolucao vai acontecer!\n");
    }

    /* Busca dados da nova espécie */
    Especie nova_esp;
    if (!especie_buscar_por_id(db, evo->destino_id, &nova_esp)) {
        msg_erro("Especie de destino nao encontrada. Abortando.");
        return;
    }

    /* Recalcula stats com bônus de evolução */
    int novo_hp, novo_atk, novo_def, novo_vel;
    capturado_calcular_stats(&nova_esp, cap.nivel_atual, 1,
                              &novo_hp, &novo_atk, &novo_def, &novo_vel);

    /* Executa a evolução em transação */
    if (!db_begin(db)) return;

    /* Atualiza especie_id e stats */
    const char *sql_upd =
        "UPDATE capturados SET especie_id=?, hp=?, ataque=?, defesa=?, velocidade=? "
        "WHERE id=?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql_upd, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        db_erro(db, "capturado_evoluir update prepare");
        db_rollback(db);
        return;
    }
    sqlite3_bind_int(stmt, 1, evo->destino_id);
    sqlite3_bind_int(stmt, 2, novo_hp);
    sqlite3_bind_int(stmt, 3, novo_atk);
    sqlite3_bind_int(stmt, 4, novo_def);
    sqlite3_bind_int(stmt, 5, novo_vel);
    sqlite3_bind_int(stmt, 6, cap_id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        db_erro(db, "capturado_evoluir update step");
        db_rollback(db);
        return;
    }

    /* Consome o item, se necessário */
    if (evo->item_requerido[0]) {
        if (!item_consumir(db, evo->item_requerido)) {
            msg_erro("Falha ao consumir item. Abortando evolucao.");
            db_rollback(db);
            return;
        }
    }

    if (!db_commit(db)) {
        db_rollback(db);
        return;
    }

    printf("\n  DIGIVOLUCAO!\n");
    printf("  %s evoluiu de %s para %s!\n",
           cap.apelido, cap.especie_nome, nova_esp.nome);
    printf("  HP: %d | ATK: %d | DEF: %d | VEL: %d\n",
           novo_hp, novo_atk, novo_def, novo_vel);
    msg_sucesso("Evolucao realizada com sucesso!");
}
