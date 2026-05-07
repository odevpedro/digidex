#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "db.h"
#include "utils.h"
#include "especie.h"
#include "capturado.h"
#include "item.h"

/* ============================================================
 * main.c - Ponto de entrada e menu principal da Digidex
 * ============================================================ */

/* Banco de dados global (para limpeza em signal handler) */
static sqlite3 *g_db = NULL;

/* Handler para SIGINT (Ctrl+C) — fecha o banco antes de sair */
static void handler_sinal(int sig) {
    (void)sig;
    printf("\n\n  Encerrando Digidex...\n");
    if (g_db) {
        db_fechar(g_db);
        g_db = NULL;
    }
    exit(0);
}

/* Exibe o cabeçalho da aplicação */
static void exibir_cabecalho(void) {
    printf("\n");
    printf("  ==========================================\n");
    printf("       DIGIDEX - Enciclopedia Digimon\n");
    printf("  ==========================================\n");
}

/* Exibe o menu principal */
static void exibir_menu(void) {
    exibir_cabecalho();
    printf("  1.  Visualizar todos os Digimons\n");
    printf("  2.  Buscar especie por nome\n");
    printf("  3.  Capturar novo Digimon\n");
    printf("  4.  Listar meus Digimons capturados\n");
    printf("  5.  Exibir detalhes de um capturado\n");
    printf("  6.  Tentar evoluir\n");
    printf("  7.  Interagir com Digimon\n");
    printf("  8.  Gerenciar inventario\n");
    printf("  9.  Preencher dados iniciais (seed)\n");
    printf("  10. Sair\n");
    separador();
}

/* Executa a opção do seed de dados iniciais */
static void executar_seed(sqlite3 *db) {
    printf("\n  Populando dados iniciais...\n");
    separador();
    especie_seed(db);
    evolucao_seed(db);
    item_seed(db);
    separador();
    msg_sucesso("Dados iniciais inseridos/verificados.");
}

int main(int argc, char *argv[]) {
    /* Define o banco a usar: padrão ou :memory: via argumento */
    const char *db_path = "digidex.db";
    if (argc >= 2) {
        db_path = argv[1];
    }

    /* Registra handler para SIGINT */
    signal(SIGINT, handler_sinal);

    /* Abre o banco de dados */
    g_db = db_abrir(db_path);
    if (!g_db) {
        fprintf(stderr, "[ERRO FATAL] Nao foi possivel abrir o banco de dados.\n");
        return 1;
    }

    /* Habilita foreign keys */
    if (!db_habilitar_fk(g_db)) {
        fprintf(stderr, "[AVISO] Nao foi possivel habilitar foreign keys.\n");
    }

    /* Cria o schema (tabelas), caso não existam */
    if (!db_criar_schema(g_db)) {
        fprintf(stderr, "[ERRO FATAL] Falha ao criar schema do banco.\n");
        db_fechar(g_db);
        return 1;
    }

    printf("  [OK] Schema verificado.\n");

    /* Loop principal do menu */
    int rodando = 1;
    while (rodando) {
        limpar_tela();
        exibir_menu();

        int opcao = 0;
        int tentativas = 0;
        int leu = 0;

        while (tentativas < MAX_TENTATIVAS) {
            if (ler_inteiro("  Escolha uma opcao: ", &opcao, 1)) {
                leu = 1;
                break;
            }
            tentativas++;
        }

        if (!leu) {
            msg_erro("Opcao invalida. Tente novamente.");
            pausar();
            continue;
        }

        printf("\n");

        switch (opcao) {
            case 1:
                printf("  === Todos os Digimons ===\n");
                especie_listar(g_db);
                break;

            case 2:
                printf("  === Buscar Especie por Nome ===\n");
                especie_buscar_por_nome(g_db);
                break;

            case 3:
                printf("  === Capturar Novo Digimon ===\n");
                capturado_capturar(g_db);
                break;

            case 4:
                printf("  === Meus Digimons Capturados ===\n");
                capturado_listar(g_db);
                break;

            case 5:
                printf("  === Detalhes de um Capturado ===\n");
                capturado_menu_detalhes(g_db);
                break;

            case 6:
                printf("  === Tentar Evoluir ===\n");
                capturado_evoluir(g_db);
                break;

            case 7:
                printf("  === Interagir com Digimon ===\n");
                capturado_interagir(g_db);
                break;

            case 8:
                printf("  === Gerenciar Inventario ===\n");
                menu_inventario(g_db);
                break;

            case 9:
                executar_seed(g_db);
                break;

            case 10:
                rodando = 0;
                break;

            default:
                msg_erro("Opcao invalida. Escolha entre 1 e 10.");
                break;
        }

        if (rodando) pausar();
    }

    /* Encerra corretamente */
    printf("\n  Ate logo, Tamer!\n");
    db_fechar(g_db);
    g_db = NULL;
    return 0;
}
