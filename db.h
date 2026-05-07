#ifndef DB_H
#define DB_H

/* ============================================================
 * db.h - Gerenciamento de conexão SQLite
 * ============================================================ */

#include <sqlite3.h>

/* Abre a conexão com o banco de dados.
 * path: caminho do arquivo ou ":memory:"
 * Retorna ponteiro para sqlite3 em sucesso, NULL em falha. */
sqlite3 *db_abrir(const char *path);

/* Fecha a conexão com o banco de dados. */
void db_fechar(sqlite3 *db);

/* Cria todas as tabelas do schema (idempotente). */
int db_criar_schema(sqlite3 *db);

/* Habilita foreign keys (deve ser chamado após abrir). */
int db_habilitar_fk(sqlite3 *db);

/* Executa uma string SQL simples (DDL ou comandos sem retorno).
 * Retorna 1 em sucesso, 0 em falha. */
int db_exec(sqlite3 *db, const char *sql);

/* Imprime erro SQLite de forma amigável. */
void db_erro(sqlite3 *db, const char *contexto);

/* Inicia uma transação. */
int db_begin(sqlite3 *db);

/* Confirma uma transação. */
int db_commit(sqlite3 *db);

/* Cancela uma transação. */
int db_rollback(sqlite3 *db);

#endif /* DB_H */
