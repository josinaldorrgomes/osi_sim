/* =============================================================
 *  SIMULADOR VISUAL DO MODELO OSI
 * =============================================================
 *  Este programa simula, camada por camada, o que acontece no
 *  "mundo real" quando uma mensagem é enviada de uma origem até
 *  um destino, seguindo rigorosamente a ordem de encapsulamento
 *  (Camada 7 -> Camada 1, na origem) e desencapsulamento
 *  (Camada 1 -> Camada 7, no destino) do modelo OSI.
 *
 *  O usuário informa: nome da origem, nome do destino e a
 *  mensagem (dado) a ser enviada. O programa então "desce" a
 *  pilha OSI na origem adicionando cabeçalhos reais de cada
 *  camada, transmite os bits pelo meio físico e "sobe" a pilha
 *  no destino removendo cada cabeçalho, até entregar a mensagem
 *  original à aplicação de destino.
 *
 *  Compilar:  gcc -Wall -o osi_simulator osi_simulator.c
 *  Executar:  ./osi_simulator
 * ============================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

/* ---------------------- Cores ANSI --------------------------- */
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"
#define BG_BLUE "\033[44m"

#define MAX_MSG 512
#define MAX_PKT 4096

/* Cor de cada uma das 7 camadas, para manter consistência visual */
static const char *cor_camada[8] = {
    "", /* índice 0 não usado */
    RED,      /* 1 Física       */
    YELLOW,   /* 2 Enlace       */
    GREEN,    /* 3 Rede         */
    CYAN,     /* 4 Transporte   */
    BLUE,     /* 5 Sessão       */
    MAGENTA,  /* 6 Apresentação */
    WHITE     /* 7 Aplicação    */
};

static const char *nome_camada[8] = {
    "",
    "Física",
    "Enlace de Dados",
    "Rede",
    "Transporte",
    "Sessao",
    "Apresentacao",
    "Aplicacao"
};

/* ---------------- Estrutura que guarda o estado da comunicação -- */
typedef struct {
    char origem[64];
    char destino[64];

    char mac_origem[18];
    char mac_destino[18];

    char ip_origem[16];
    char ip_destino[16];

    int  porta_origem;
    int  porta_destino;
    char protocolo_transporte[8]; /* TCP ou UDP */

    unsigned int session_id;
    unsigned int seq_num;

    char mensagem_original[MAX_MSG];
    char pacote[MAX_PKT]; /* representação textual do pacote sendo montado */
} Comunicacao;

/* ============================================================
 *  UTILITÁRIOS DE APRESENTAÇÃO
 * ============================================================ */

/* Pausa em milissegundos, usada para dar ritmo "tempo real" à
 * simulação, sem travar a interação do usuário. */
void pausa(int ms) {
    usleep(ms * 1000);
}

/* Imprime texto letra a letra, efeito "tempo real" de terminal. */
void imprime_gradual(const char *texto, int ms_por_char) {
    for (size_t i = 0; i < strlen(texto); i++) {
        putchar(texto[i]);
        fflush(stdout);
        if (ms_por_char > 0) pausa(ms_por_char);
    }
    printf("\n");
}

void linha_separadora(const char *cor) {
    printf("%s", cor);
    for (int i = 0; i < 70; i++) putchar('-');
    printf("%s\n", RESET);
}

/* Cabeçalho visual de cada camada, sempre no mesmo formato,
 * mostrando número, nome e sentido do fluxo (descida/subida). */
void cabecalho_camada(int n, const char *sentido_simbolo) {
    printf("\n%s%s┌──────────────────────────────────────────────────────────┐%s\n",
           cor_camada[n], BOLD, RESET);
    printf("%s%s│  %s CAMADA %d - %-30s               │%s\n",
           cor_camada[n], BOLD, sentido_simbolo, n, nome_camada[n], RESET);
    printf("%s%s└──────────────────────────────────────────────────────────┘%s\n",
           cor_camada[n], BOLD, RESET);
}

/* Imprime uma "ação real de mundo" que acontece naquela camada,
 * com um pequeno ícone e leve atraso para leitura. */
void acao(int n, const char *texto) {
    printf("%s   -> %s%s\n", cor_camada[n], texto, RESET);
    pausa(350);
}

void dado_tecnico(int n, const char *rotulo, const char *valor) {
    printf("%s      [%s]: %s%s%s\n", cor_camada[n], rotulo, BOLD, valor, RESET);
    pausa(150);
}

/* ============================================================
 *  GERADORES DE VALORES "REALISTAS" PARA A SIMULAÇÃO
 * ============================================================ */

void gerar_mac(char *buffer) {
    snprintf(buffer, 18, "%02X:%02X:%02X:%02X:%02X:%02X",
              rand() % 256, rand() % 256, rand() % 256,
              rand() % 256, rand() % 256, rand() % 256);
}

void gerar_ip(char *buffer) {
    snprintf(buffer, 16, "192.168.1.%d", (rand() % 200) + 10);
}

/* ============================================================
 *  ENTRADA DE DADOS DO USUÁRIO
 * ============================================================ */

void ler_linha(char *buffer, int tamanho) {
    if (fgets(buffer, tamanho, stdin) != NULL) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') buffer[len - 1] = '\0';
    }
}

void coletar_dados(Comunicacao *c) {
    printf(BOLD CYAN "\n=== ENTRADA DE DADOS PARA TRANSMISSAO ===\n" RESET);

    printf(WHITE "Nome do computador de ORIGEM: " RESET);
    ler_linha(c->origem, sizeof(c->origem));
    if (strlen(c->origem) == 0) strcpy(c->origem, "PC-Origem");

    printf(WHITE "Nome do computador de DESTINO: " RESET);
    ler_linha(c->destino, sizeof(c->destino));
    if (strlen(c->destino) == 0) strcpy(c->destino, "PC-Destino");

    printf(WHITE "Mensagem (dado) a ser enviada: " RESET);
    ler_linha(c->mensagem_original, sizeof(c->mensagem_original));
    if (strlen(c->mensagem_original) == 0) strcpy(c->mensagem_original, "Ola, mundo!");

    printf(WHITE "Protocolo de transporte [1-TCP / 2-UDP]: " RESET);
    char op[8];
    ler_linha(op, sizeof(op));
    if (strcmp(op, "2") == 0) strcpy(c->protocolo_transporte, "UDP");
    else strcpy(c->protocolo_transporte, "TCP");

    gerar_mac(c->mac_origem);
    gerar_mac(c->mac_destino);
    gerar_ip(c->ip_origem);
    gerar_ip(c->ip_destino);
    c->porta_origem  = 1024 + (rand() % 60000);
    c->porta_destino = (strcmp(c->protocolo_transporte, "TCP") == 0) ? 443 : 53;
    c->session_id    = 1000 + (rand() % 9000);
    c->seq_num       = rand() % 100000;
}

/* ============================================================
 *  ORIGEM: ENCAPSULAMENTO  (Camada 7 -> Camada 1)
 * ============================================================ */

void encapsular(Comunicacao *c) {
    printf(BOLD BG_BLUE WHITE "\n\n########## ORIGEM: %s  (ENCAPSULAMENTO) ##########\n" RESET, c->origem);
    strcpy(c->pacote, c->mensagem_original);

    /* ---------- Camada 7: Aplicação ---------- */
    cabecalho_camada(7, "DESCIDA");
    acao(7, "O usuario interage com o programa (navegador, e-mail, chat).");
    acao(7, "A aplicacao gera o dado a ser transmitido, usando um protocolo");
    acao(7, "de aplicacao (HTTP, SMTP, FTP, DNS...).");
    dado_tecnico(7, "DADO DIGITADO", c->mensagem_original);

    /* ---------- Camada 6: Apresentação ---------- */
    cabecalho_camada(6, "DESCIDA");
    acao(6, "O dado e traduzido para um formato padrao de rede.");
    acao(6, "Pode envolver codificacao (ex: UTF-8), compressao e/ou");
    acao(6, "criptografia (ex: TLS) antes de seguir para a proxima camada.");
    char apresentado[MAX_PKT];
    snprintf(apresentado, MAX_PKT, "<ENC:UTF8|TLS>%s</ENC>", c->pacote);
    strcpy(c->pacote, apresentado);
    dado_tecnico(6, "DADO CODIFICADO", c->pacote);

    /* ---------- Camada 5: Sessão ---------- */
    cabecalho_camada(5, "DESCIDA");
    acao(5, "E estabelecida/mantida uma sessao logica entre origem e destino.");
    acao(5, "A camada controla o dialogo (abertura, sincronizacao e encerramento).");
    char sessao[MAX_PKT];
    snprintf(sessao, MAX_PKT, "[SESSAO id=%u]%s[/SESSAO]", c->session_id, c->pacote);
    strcpy(c->pacote, sessao);
    dado_tecnico(5, "ID DE SESSAO", "definido para esta conversa");

    /* ---------- Camada 4: Transporte ---------- */
    cabecalho_camada(4, "DESCIDA");
    acao(4, "O dado e dividido em segmentos (se necessario).");
    if (strcmp(c->protocolo_transporte, "TCP") == 0) {
        acao(4, "Protocolo TCP: conexao confiavel, com controle de fluxo,");
        acao(4, "numero de sequencia e confirmacao (ACK) de entrega.");
    } else {
        acao(4, "Protocolo UDP: envio rapido, sem estabelecimento de conexao");
        acao(4, "e sem garantia de entrega (usado em streaming/DNS).");
    }
    char transporte[MAX_PKT];
    snprintf(transporte, MAX_PKT, "[%s porta_o=%d porta_d=%d seq=%u]%s",
              c->protocolo_transporte, c->porta_origem, c->porta_destino,
              c->seq_num, c->pacote);
    strcpy(c->pacote, transporte);
    dado_tecnico(4, "PORTA ORIGEM", "");
    printf(CYAN "         %d\n" RESET, c->porta_origem);
    dado_tecnico(4, "PORTA DESTINO", "");
    printf(CYAN "         %d\n" RESET, c->porta_destino);

    /* ---------- Camada 3: Rede ---------- */
    cabecalho_camada(3, "DESCIDA");
    acao(3, "E adicionado o cabecalho IP, com os enderecos logicos de");
    acao(3, "origem e destino, usados pelos roteadores para o roteamento.");
    char rede[MAX_PKT];
    snprintf(rede, MAX_PKT, "[IP origem=%s destino=%s TTL=64]%s",
              c->ip_origem, c->ip_destino, c->pacote);
    strcpy(c->pacote, rede);
    dado_tecnico(3, "IP ORIGEM", c->ip_origem);
    dado_tecnico(3, "IP DESTINO", c->ip_destino);

    /* ---------- Camada 2: Enlace ---------- */
    cabecalho_camada(2, "DESCIDA");
    acao(2, "O pacote e encapsulado em um quadro (frame) com enderecos MAC");
    acao(2, "fisicos de origem e destino, alem de um FCS (checagem de erros).");
    char enlace[MAX_PKT];
    snprintf(enlace, MAX_PKT, "[MAC_O=%s MAC_D=%s]%s[FCS]",
              c->mac_origem, c->mac_destino, c->pacote);
    strcpy(c->pacote, enlace);
    dado_tecnico(2, "MAC ORIGEM", c->mac_origem);
    dado_tecnico(2, "MAC DESTINO", c->mac_destino);

    /* ---------- Camada 1: Física ---------- */
    cabecalho_camada(1, "DESCIDA");
    acao(1, "O quadro e convertido em uma sequencia de bits (0s e 1s).");
    acao(1, "Esses bits sao transformados em sinais eletricos, opticos ou");
    acao(1, "ondas de radio, dependendo do meio fisico (cabo, fibra, Wi-Fi).");
    printf(RED "      [BITS]: ");
    for (int i = 0; i < 48; i++) printf("%d", rand() % 2);
    printf(" ...%s\n", RESET);
}

/* ============================================================
 *  TRANSMISSÃO PELO MEIO FÍSICO (animação)
 * ============================================================ */

void transmitir(Comunicacao *c) {
    printf(BOLD YELLOW "\n\n>>> TRANSMISSAO PELO MEIO FISICO <<<\n" RESET);
    printf("%s -> [ CABO / FIBRA / WI-FI ] -> %s\n\n", c->origem, c->destino);

    const char *quadro = "01100101 01101110 01110110 01101001 01101111";
    printf(DIM "sinal: " RESET);
    for (int pos = 0; pos <= 40; pos += 2) {
        printf("\r%s%s", DIM "sinal: " RESET, GREEN);
        for (int i = 0; i < pos; i++) putchar('=');
        printf(">%s", RESET);
        fflush(stdout);
        pausa(40);
    }
    printf("\n\n");
    printf(GREEN "Bits transmitidos: %s ...\n" RESET, quadro);
    pausa(400);
    printf(BOLD GREEN "Sinal recebido com sucesso pela interface de rede do destino!\n" RESET);
    pausa(500);
}

/* ============================================================
 *  DESTINO: DESENCAPSULAMENTO (Camada 1 -> Camada 7)
 * ============================================================ */

/* Funções auxiliares simples para "remover" as marcações textuais
 * que foram adicionadas durante o encapsulamento, simulando a
 * retirada de cada cabeçalho pela camada correspondente.
 *
 * remover_ate_colchete: remove tudo desde "marcador" (inclusive)
 * até o primeiro ']' encontrado (inclusive). Usado para tirar um
 * cabeçalho do tipo "[NOME campo=valor ...]" que fica no INICIO
 * do pacote, preservando o conteudo que vem depois dele.
 *
 * remover_exato: remove a primeira ocorrencia exata de uma
 * substring (usada para marcadores de fechamento como "[FCS]",
 * "[/SESSAO]" ou "</ENC>"), preservando tudo o que estiver antes
 * e depois dela. */
void remover_ate_colchete(char *pacote, const char *marcador) {
    char *inicio = strstr(pacote, marcador);
    if (!inicio) return;
    char *fim = strchr(inicio, ']');
    if (!fim) return;
    fim++; /* inclui o ']' na remocao */
    memmove(inicio, fim, strlen(fim) + 1);
}

void remover_exato(char *pacote, const char *marcador) {
    char *pos = strstr(pacote, marcador);
    if (!pos) return;
    char *resto = pos + strlen(marcador);
    memmove(pos, resto, strlen(resto) + 1);
}

void desencapsular(Comunicacao *c) {
    printf(BOLD BG_BLUE WHITE "\n\n########## DESTINO: %s  (DESENCAPSULAMENTO) ##########\n" RESET, c->destino);

    /* ---------- Camada 1: Física ---------- */
    cabecalho_camada(1, "SUBIDA");
    acao(1, "A NIC (placa de rede) do destino recebe os sinais eletricos,");
    acao(1, "opticos ou de radio e os converte novamente em bits.");
    acao(1, "Os bits sao entregues, organizados, para a camada de Enlace.");

    /* ---------- Camada 2: Enlace ---------- */
    cabecalho_camada(2, "SUBIDA");
    acao(2, "O FCS e conferido para verificar se houve erro na transmissao.");
    acao(2, "O endereco MAC de destino e validado (e este equipamento?).");
    acao(2, "O cabecalho MAC e removido, extraindo o pacote de rede.");
    /* remove "[MAC_O=... MAC_D=...]" do inicio e "[FCS]" do final */
    remover_ate_colchete(c->pacote, "[MAC_O=");
    remover_exato(c->pacote, "[FCS]");
    dado_tecnico(2, "FCS", "Integridade confirmada (sem erros)");

    /* ---------- Camada 3: Rede ---------- */
    cabecalho_camada(3, "SUBIDA");
    acao(3, "O endereco IP de destino e verificado pelo roteador/host.");
    acao(3, "O cabecalho IP e removido, o segmento e enviado a Transporte.");
    remover_ate_colchete(c->pacote, "[IP ");
    dado_tecnico(3, "ROTEAMENTO", "Pacote confirmado para este host");

    /* ---------- Camada 4: Transporte ---------- */
    cabecalho_camada(4, "SUBIDA");
    if (strcmp(c->protocolo_transporte, "TCP") == 0) {
        acao(4, "TCP confirma recebimento (ACK) e reordena segmentos,");
        acao(4, "se necessario, garantindo entrega confiavel e em ordem.");
    } else {
        acao(4, "UDP entrega o datagrama diretamente, sem confirmacao.");
    }
    acao(4, "A porta de destino identifica a aplicacao que deve receber o dado.");
    char marcador_transp[16];
    snprintf(marcador_transp, sizeof(marcador_transp), "[%s ", c->protocolo_transporte);
    remover_ate_colchete(c->pacote, marcador_transp);
    dado_tecnico(4, "PORTA DE DESTINO", "");
    printf(CYAN "         %d (aplicacao identificada)\n" RESET, c->porta_destino);

    /* ---------- Camada 5: Sessão ---------- */
    cabecalho_camada(5, "SUBIDA");
    acao(5, "A sessao logica correspondente e localizada e validada.");
    acao(5, "O dialogo entre origem e destino continua sincronizado.");
    remover_ate_colchete(c->pacote, "[SESSAO");
    remover_exato(c->pacote, "[/SESSAO]");

    /* ---------- Camada 6: Apresentação ---------- */
    cabecalho_camada(6, "SUBIDA");
    acao(6, "O dado e decodificado/descriptografado para o formato original");
    acao(6, "que a aplicacao de destino consegue interpretar.");
    remover_exato(c->pacote, "<ENC:UTF8|TLS>");
    remover_exato(c->pacote, "</ENC>");

    /* ---------- Camada 7: Aplicação ---------- */
    cabecalho_camada(7, "SUBIDA");
    acao(7, "A aplicacao de destino recebe o dado final e o exibe ao usuario");
    acao(7, "(ex: mensagem aparece na tela do chat, e-mail, navegador etc).");

    printf("\n%s%s>>> MENSAGEM ENTREGUE COM SUCESSO A APLICACAO DE DESTINO <<<%s\n",
           BOLD, GREEN, RESET);
    printf(BOLD WHITE "    \"%s\"%s\n", c->pacote, RESET);
}

/* ============================================================
 *  RESUMO FINAL
 * ============================================================ */

void resumo(Comunicacao *c) {
    linha_separadora(CYAN);
    printf(BOLD CYAN "RESUMO DA COMUNICACAO\n" RESET);
    linha_separadora(CYAN);
    printf(" Origem ............ %s (%s / %s)\n", c->origem, c->ip_origem, c->mac_origem);
    printf(" Destino ............ %s (%s / %s)\n", c->destino, c->ip_destino, c->mac_destino);
    printf(" Protocolo Transporte %s (porta %d -> %d)\n",
           c->protocolo_transporte, c->porta_origem, c->porta_destino);
    printf(" Sessao ............. %u\n", c->session_id);
    printf(" Mensagem original .. \"%s\"\n", c->mensagem_original);
    printf(" Mensagem entregue .. \"%s\"\n", c->pacote);
    printf(" Integridade ........ %s\n",
           strcmp(c->mensagem_original, c->pacote) == 0 ? GREEN "OK - identica a original" RESET
                                                          : RED "DIVERGENTE" RESET);
    linha_separadora(CYAN);
}

/* ============================================================
 *  TELA DE ABERTURA
 * ============================================================ */

void banner(void) {
    printf(BOLD MAGENTA);
    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║        SIMULADOR VISUAL DO MODELO OSI - EM TEMPO REAL          ║\n");
    printf("║   Encapsulamento (Origem) -> Meio Fisico -> Desencapsulamento  ║\n");
    printf("║                        (Destino)                                ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n");
    printf(RESET);
    printf(DIM "As 7 camadas: 7-Aplicacao 6-Apresentacao 5-Sessao 4-Transporte\n");
    printf("              3-Rede 2-Enlace 1-Fisica\n" RESET);
}

/* ============================================================
 *  MAIN
 * ============================================================ */

int main(void) {
    srand((unsigned int) time(NULL));

    banner();

    char continuar[8];
    do {
        Comunicacao c;
        memset(&c, 0, sizeof(c));

        coletar_dados(&c);

        printf(YELLOW "\nIniciando simulacao...\n" RESET);
        pausa(500);

        encapsular(&c);
        transmitir(&c);
        desencapsular(&c);
        resumo(&c);

        printf(WHITE "\nDeseja simular outro envio? [s/n]: " RESET);
        ler_linha(continuar, sizeof(continuar));

    } while (strlen(continuar) > 0 && (continuar[0] == 's' || continuar[0] == 'S'));

    printf(BOLD CYAN "\nEncerrando o simulador OSI. Ate a proxima!\n" RESET);
    return 0;
}
