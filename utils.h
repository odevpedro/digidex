#ifndef UTILS_H
#define UTILS_H

/* ============================================================
 * utils.h - Constantes globais e utilitários
 * ============================================================ */

/* --- Limites de tamanho de strings --- */
#define MAX_NOME          128
#define MAX_APELIDO       64
#define MAX_DESCRICAO     512
#define MAX_ITEM_NOME     128
#define MAX_CONDICAO      256
#define MAX_LINHA_INPUT   256
#define MAX_LISTA_ITEMS   1000

/* --- Limites de stats --- */
#define STAT_MAX          9999
#define NIVEL_MAX         100
#define AMIZADE_MAX       100
#define MAX_TENTATIVAS    3

/* --- Bônus de evolução --- */
#define BONUS_HP          5
#define BONUS_ATAQUE      2
#define BONUS_DEFESA      2
#define BONUS_VELOCIDADE  1

/* --- Lê uma linha de forma segura (remove \n no final) ---
 * Retorna 1 em sucesso, 0 se entrada vazia ou erro */
int ler_linha(const char *prompt, char *buf, int tamanho);

/* --- Lê um inteiro validado ---
 * Retorna 1 em sucesso, 0 em falha
 * Se allow_zero=0, rejeita valores <= 0 */
int ler_inteiro(const char *prompt, int *out, int allow_zero);

/* --- Remove '\n' e '\r' do final de uma string --- */
void remover_newline(char *str);

/* --- Pausa a tela aguardando Enter --- */
void pausar(void);

/* --- Limpa a tela (cross-platform) --- */
void limpar_tela(void);

/* --- Gera data/hora atual em formato ISO-8601: YYYY-MM-DD HH:MM:SS ---
 * Escreve em buf (tamanho mínimo 20) */
void data_iso8601(char *buf, int tamanho);

/* --- Imprime mensagem de sucesso --- */
void msg_sucesso(const char *msg);

/* --- Imprime mensagem de erro --- */
void msg_erro(const char *msg);

/* --- Imprime mensagem de aviso --- */
void msg_aviso(const char *msg);

/* --- Pede confirmação s/n; retorna 1 para sim, 0 para não --- */
int confirmar(const char *pergunta);

/* --- Imprime linha separadora --- */
void separador(void);

#endif /* UTILS_H */
