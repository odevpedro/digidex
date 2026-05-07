#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ============================================================
 * utils.c - Implementação das funções utilitárias
 * ============================================================ */

/* Remove '\n' e '\r' do final de uma string */
void remover_newline(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}

/* Lê uma linha de forma segura.
 * Exibe o prompt, lê em buf, remove newline.
 * Retorna 1 se leu algo, 0 se vazio ou erro. */
int ler_linha(const char *prompt, char *buf, int tamanho) {
    if (prompt && prompt[0] != '\0') {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(buf, tamanho, stdin)) {
        buf[0] = '\0';
        return 0;
    }
    remover_newline(buf);
    /* Verifica se a entrada não está vazia */
    if (buf[0] == '\0') {
        return 0;
    }
    return 1;
}

/* Lê um inteiro validado.
 * allow_zero=1: aceita 0; allow_zero=0: rejeita <= 0.
 * Retorna 1 em sucesso, 0 em falha. */
int ler_inteiro(const char *prompt, int *out, int allow_zero) {
    char buf[MAX_LINHA_INPUT];
    char *endptr;
    long val;

    if (!ler_linha(prompt, buf, sizeof(buf))) {
        msg_erro("Entrada vazia. Informe um número.");
        return 0;
    }

    val = strtol(buf, &endptr, 10);

    /* Verifica se houve conversão válida e nenhum caractere extra */
    if (endptr == buf || *endptr != '\0') {
        msg_erro("Informe um número válido.");
        return 0;
    }

    if (!allow_zero && val <= 0) {
        msg_erro("Informe um número positivo.");
        return 0;
    }

    *out = (int)val;
    return 1;
}

/* Pausa a tela aguardando Enter */
void pausar(void) {
    printf("\nPressione Enter para continuar...");
    fflush(stdout);
    /* Consome qualquer caractere restante e aguarda Enter */
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* Limpa a tela de forma cross-platform */
void limpar_tela(void) {
    /* Comentário: system() é portável mas não é a forma mais segura.
     * Em produção, prefira sequências de escape ANSI. */
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* Gera data/hora atual em formato ISO-8601 */
void data_iso8601(char *buf, int tamanho) {
    time_t agora = time(NULL);
    struct tm *t = localtime(&agora);
    if (t) {
        strftime(buf, (size_t)tamanho, "%Y-%m-%d %H:%M:%S", t);
    } else {
        strncpy(buf, "1970-01-01 00:00:00", (size_t)tamanho);
        buf[tamanho - 1] = '\0';
    }
}

/* Imprime mensagem de sucesso */
void msg_sucesso(const char *msg) {
    printf("  [OK] %s\n", msg);
}

/* Imprime mensagem de erro */
void msg_erro(const char *msg) {
    printf("  [ERRO] %s\n", msg);
}

/* Imprime mensagem de aviso */
void msg_aviso(const char *msg) {
    printf("  [AVISO] %s\n", msg);
}

/* Solicita confirmação do usuário (s/n) */
int confirmar(const char *pergunta) {
    char buf[MAX_LINHA_INPUT];
    printf("%s (s/n): ", pergunta);
    fflush(stdout);
    if (!fgets(buf, sizeof(buf), stdin)) return 0;
    remover_newline(buf);
    return (buf[0] == 's' || buf[0] == 'S');
}

/* Imprime linha separadora */
void separador(void) {
    printf("------------------------------------------------------------\n");
}
