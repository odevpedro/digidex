#include "db.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>

/* ============================================================
 * db.c - Gerenciamento de conexão SQLite
 * ============================================================ */

/* SQL de criação de todas as tabelas */
static const char *SQL_SCHEMA =
    "PRAGMA foreign_keys = ON;"

    "CREATE TABLE IF NOT EXISTS especies ("
    "  id              INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  nome            TEXT UNIQUE NOT NULL,"
    "  nivel           TEXT CHECK(nivel IN ('Fresh','In-Training','Rookie','Champion','Ultimate','Mega','Ultra')),"
    "  atributo        TEXT CHECK(atributo IN ('Vaccine','Data','Virus','Free')),"
    "  familia         TEXT,"
    "  hp_base         INTEGER NOT NULL,"
    "  ataque_base     INTEGER NOT NULL,"
    "  defesa_base     INTEGER NOT NULL,"
    "  velocidade_base INTEGER NOT NULL,"
    "  descricao       TEXT"
    ");"

    "CREATE TABLE IF NOT EXISTS capturados ("
    "  id           INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  especie_id   INTEGER NOT NULL,"
    "  apelido      TEXT NOT NULL,"
    "  nivel_atual  INTEGER DEFAULT 1 CHECK(nivel_atual >= 1),"
    "  amizade      INTEGER DEFAULT 0 CHECK(amizade >= 0 AND amizade <= 100),"
    "  hp           INTEGER NOT NULL,"
    "  ataque       INTEGER NOT NULL,"
    "  defesa       INTEGER NOT NULL,"
    "  velocidade   INTEGER NOT NULL,"
    "  data_captura TEXT NOT NULL,"
    "  FOREIGN KEY (especie_id) REFERENCES especies(id) ON DELETE RESTRICT"
    ");"

    "CREATE TABLE IF NOT EXISTS evolucoes ("
    "  id                INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  origem_id         INTEGER NOT NULL,"
    "  destino_id        INTEGER NOT NULL,"
    "  nivel_requerido   INTEGER DEFAULT 1 CHECK(nivel_requerido >= 1),"
    "  amizade_requerida INTEGER DEFAULT 0 CHECK(amizade_requerida >= 0 AND amizade_requerida <= 100),"
    "  item_requerido    TEXT,"
    "  condicao_especial TEXT,"
    "  FOREIGN KEY (origem_id)  REFERENCES especies(id) ON DELETE RESTRICT,"
    "  FOREIGN KEY (destino_id) REFERENCES especies(id) ON DELETE RESTRICT,"
    "  UNIQUE(origem_id, destino_id)"
    ");"

    "CREATE TABLE IF NOT EXISTS itens ("
    "  id       INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  nome     TEXT UNIQUE NOT NULL,"
    "  descricao TEXT"
    ");"

    "CREATE TABLE IF NOT EXISTS inventario ("
    "  item_id    INTEGER PRIMARY KEY,"
    "  quantidade INTEGER DEFAULT 1 CHECK(quantidade >= 0),"
    "  FOREIGN KEY (item_id) REFERENCES itens(id) ON DELETE CASCADE"
    ");";

/* Abre a conexão com o banco de dados */
sqlite3 *db_abrir(const char *path) {
    sqlite3 *db = NULL;
    int rc = sqlite3_open(path, &db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[ERRO] Nao foi possivel abrir o banco '%s': %s\n",
                path, sqlite3_errmsg(db));
        sqlite3_close(db);
        return NULL;
    }
    /* Timeout para evitar travamentos em acessos concorrentes */
    sqlite3_busy_timeout(db, 3000);
    printf("[OK] Banco de dados '%s' aberto com sucesso.\n", path);
    return db;
}

/* Fecha a conexão com o banco de dados */
void db_fechar(sqlite3 *db) {
    if (db) {
        sqlite3_close(db);
        printf("[OK] Banco de dados fechado.\n");
    }
}

/* Imprime erro SQLite de forma amigável */
void db_erro(sqlite3 *db, const char *contexto) {
    if (db) {
        fprintf(stderr, "[ERRO SQLite] %s: %s (codigo %d)\n",
                contexto, sqlite3_errmsg(db), sqlite3_errcode(db));
    } else {
        fprintf(stderr, "[ERRO SQLite] %s: erro desconhecido\n", contexto);
    }
}

/* Executa SQL simples sem retorno de dados */
int db_exec(sqlite3 *db, const char *sql) {
    char *err_msg = NULL;
    int rc = sqlite3_exec(db, sql, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[ERRO SQLite] %s\n", err_msg ? err_msg : "erro desconhecido");
        sqlite3_free(err_msg);
        return 0;
    }
    return 1;
}

/* Habilita foreign keys */
int db_habilitar_fk(sqlite3 *db) {
    return db_exec(db, "PRAGMA foreign_keys = ON;");
}

/* Cria todas as tabelas do schema */
int db_criar_schema(sqlite3 *db) {
    if (!db_exec(db, SQL_SCHEMA)) {
        fprintf(stderr, "[ERRO] Falha ao criar schema do banco de dados.\n");
        return 0;
    }
    return 1;
}

/* Inicia uma transação */
int db_begin(sqlite3 *db) {
    return db_exec(db, "BEGIN TRANSACTION;");
}

/* Confirma uma transação */
int db_commit(sqlite3 *db) {
    return db_exec(db, "COMMIT;");
}

/* Cancela uma transação */
int db_rollback(sqlite3 *db) {
    return db_exec(db, "ROLLBACK;");
}
