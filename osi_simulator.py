import os
import random
import sys
import time
from dataclasses import dataclass, field


# =============================================================
#  SIMULADOR VISUAL DO MODELO OSI - PYTHON
# =============================================================

RESET = "\033[0m"
BOLD = "\033[1m"
DIM = "\033[2m"
RED = "\033[31m"
GREEN = "\033[32m"
YELLOW = "\033[33m"
BLUE = "\033[34m"
MAGENTA = "\033[35m"
CYAN = "\033[36m"
WHITE = "\033[37m"
BG_BLUE = "\033[44m"

MAX_MSG = 512
MAX_PKT = 4096

COR_CAMADA = {
    1: RED,
    2: YELLOW,
    3: GREEN,
    4: CYAN,
    5: BLUE,
    6: MAGENTA,
    7: WHITE,
}

NOME_CAMADA = {
    1: "Física",
    2: "Enlace de Dados",
    3: "Rede",
    4: "Transporte",
    5: "Sessão",
    6: "Apresentação",
    7: "Aplicação",
}


@dataclass
class Comunicacao:
    origem: str = ""
    destino: str = ""
    mac_origem: str = ""
    mac_destino: str = ""
    ip_origem: str = ""
    ip_destino: str = ""
    porta_origem: int = 0
    porta_destino: int = 0
    protocolo_transporte: str = ""
    session_id: int = 0
    seq_num: int = 0
    mensagem_original: str = ""
    pacote: str = ""


# =============================================================
# UTILITÁRIOS DE APRESENTAÇÃO
# =============================================================

def pausa(ms: int) -> None:
    """Pausa em milissegundos."""
    time.sleep(ms / 1000)


def imprime_gradual(texto: str, ms_por_char: int) -> None:
    """Imprime texto letra a letra."""
    for caractere in texto:
        print(caractere, end="", flush=True)
        if ms_por_char > 0:
            pausa(ms_por_char)
    print()


def linha_separadora(cor: str) -> None:
    print(cor + "-" * 70 + RESET)


def cabecalho_camada(n: int, sentido_simbolo: str) -> None:
    cor = COR_CAMADA[n]

    print(
        f"\n{cor}{BOLD}"
        "┌──────────────────────────────────────────────────────────┐"
        f"{RESET}"
    )
    print(
        f"{cor}{BOLD}│  {sentido_simbolo} CAMADA {n} - "
        f"{NOME_CAMADA[n]:<30}               │{RESET}"
    )
    print(
        f"{cor}{BOLD}"
        "└──────────────────────────────────────────────────────────┘"
        f"{RESET}"
    )


def acao(n: int, texto: str) -> None:
    print(f"{COR_CAMADA[n]}   -> {texto}{RESET}")
    pausa(350)


def dado_tecnico(n: int, rotulo: str, valor: str) -> None:
    print(f"{COR_CAMADA[n]}      [{rotulo}]: {BOLD}{valor}{RESET}")
    pausa(150)


# =============================================================
# GERADORES DE VALORES "REALISTAS"
# =============================================================

def gerar_mac() -> str:
    return ":".join(f"{random.randrange(256):02X}" for _ in range(6))


def gerar_ip() -> str:
    return f"192.168.1.{random.randint(10, 209)}"


# =============================================================
# ENTRADA DE DADOS
# =============================================================

def coletar_dados() -> Comunicacao:
    print(f"{BOLD}{CYAN}\n=== ENTRADA DE DADOS PARA TRANSMISSAO ==={RESET}")

    origem = input(f"{WHITE}Nome do computador de ORIGEM: {RESET}").strip()
    if not origem:
        origem = "PC-Origem"

    destino = input(f"{WHITE}Nome do computador de DESTINO: {RESET}").strip()
    if not destino:
        destino = "PC-Destino"

    mensagem = input(f"{WHITE}Mensagem (dado) a ser enviada: {RESET}").strip()
    if not mensagem:
        mensagem = "Ola, mundo!"

    opcao = input(
        f"{WHITE}Protocolo de transporte [1-TCP / 2-UDP]: {RESET}"
    ).strip()

    protocolo = "UDP" if opcao == "2" else "TCP"

    return Comunicacao(
        origem=origem[:63],
        destino=destino[:63],
        mac_origem=gerar_mac(),
        mac_destino=gerar_mac(),
        ip_origem=gerar_ip(),
        ip_destino=gerar_ip(),
        porta_origem=random.randint(1024, 61023),
        porta_destino=443 if protocolo == "TCP" else 53,
        protocolo_transporte=protocolo,
        session_id=random.randint(1000, 9999),
        seq_num=random.randint(0, 99999),
        mensagem_original=mensagem[:MAX_MSG - 1],
    )


# =============================================================
# ORIGEM: ENCAPSULAMENTO (Camada 7 -> Camada 1)
# =============================================================

def encapsular(c: Comunicacao) -> None:
    print(
        f"{BOLD}{BG_BLUE}{WHITE}\n\n"
        f"########## ORIGEM: {c.origem}  (ENCAPSULAMENTO) ##########"
        f"{RESET}"
    )

    c.pacote = c.mensagem_original

    # Camada 7: Aplicação
    cabecalho_camada(7, "DESCIDA")
    acao(7, "O usuario interage com o programa (navegador, e-mail, chat).")
    acao(
        7,
        "A aplicacao gera o dado a ser transmitido, usando um protocolo",
    )
    acao(7, "de aplicacao (HTTP, SMTP, FTP, DNS...).")
    dado_tecnico(7, "DADO DIGITADO", c.mensagem_original)

    # Camada 6: Apresentação
    cabecalho_camada(6, "DESCIDA")
    acao(6, "O dado e traduzido para um formato padrao de rede.")
    acao(6, "Pode envolver codificacao (ex: UTF-8), compressao e/ou")
    acao(6, "criptografia (ex: TLS) antes de seguir para a proxima camada.")
    c.pacote = f"<ENC:UTF8|TLS>{c.pacote}</ENC>"
    dado_tecnico(6, "DADO CODIFICADO", c.pacote)

    # Camada 5: Sessão
    cabecalho_camada(5, "DESCIDA")
    acao(5, "E estabelecida/mantida uma sessao logica entre origem e destino.")
    acao(5, "A camada controla o dialogo (abertura, sincronizacao e encerramento).")
    c.pacote = f"[SESSAO id={c.session_id}]{c.pacote}[/SESSAO]"
    dado_tecnico(5, "ID DE SESSAO", "definido para esta conversa")

    # Camada 4: Transporte
    cabecalho_camada(4, "DESCIDA")
    acao(4, "O dado e dividido em segmentos (se necessario).")

    if c.protocolo_transporte == "TCP":
        acao(4, "Protocolo TCP: conexao confiavel, com controle de fluxo,")
        acao(4, "numero de sequencia e confirmacao (ACK) de entrega.")
    else:
        acao(4, "Protocolo UDP: envio rapido, sem estabelecimento de conexao")
        acao(4, "e sem garantia de entrega (usado em streaming/DNS).")

    c.pacote = (
        f"[{c.protocolo_transporte} "
        f"porta_o={c.porta_origem} "
        f"porta_d={c.porta_destino} "
        f"seq={c.seq_num}]{c.pacote}"
    )

    dado_tecnico(4, "PORTA ORIGEM", str(c.porta_origem))
    dado_tecnico(4, "PORTA DESTINO", str(c.porta_destino))

    # Camada 3: Rede
    cabecalho_camada(3, "DESCIDA")
    acao(3, "E adicionado o cabecalho IP, com os enderecos logicos de")
    acao(3, "origem e destino, usados pelos roteadores para o roteamento.")

    c.pacote = (
        f"[IP origem={c.ip_origem} "
        f"destino={c.ip_destino} TTL=64]{c.pacote}"
    )

    dado_tecnico(3, "IP ORIGEM", c.ip_origem)
    dado_tecnico(3, "IP DESTINO", c.ip_destino)

    # Camada 2: Enlace
    cabecalho_camada(2, "DESCIDA")
    acao(2, "O pacote e encapsulado em um quadro (frame) com enderecos MAC")
    acao(2, "fisicos de origem e destino, alem de um FCS (checagem de erros).")

    c.pacote = f"[MAC_O={c.mac_origem} MAC_D={c.mac_destino}]{c.pacote}[FCS]"

    dado_tecnico(2, "MAC ORIGEM", c.mac_origem)
    dado_tecnico(2, "MAC DESTINO", c.mac_destino)

    # Camada 1: Física
    cabecalho_camada(1, "DESCIDA")
    acao(1, "O quadro e convertido em uma sequencia de bits (0s e 1s).")
    acao(1, "Esses bits sao transformados em sinais eletricos, opticos ou")
    acao(1, "ondas de radio, dependendo do meio fisico (cabo, fibra, Wi-Fi).")

    bits = "".join(str(random.randint(0, 1)) for _ in range(48))
    print(f"{RED}      [BITS]: {bits} ...{RESET}")


# =============================================================
# TRANSMISSÃO PELO MEIO FÍSICO
# =============================================================

def transmitir(c: Comunicacao) -> None:
    print(
        f"{BOLD}{YELLOW}\n\n"
        ">>> TRANSMISSAO PELO MEIO FISICO <<<"
        f"{RESET}"
    )

    print(f"{c.origem} -> [ CABO / FIBRA / WI-FI ] -> {c.destino}\n")

    quadro = "01100101 01101110 01110110 01101001 01101111"

    for pos in range(0, 41, 2):
        barra = "=" * pos
        print(
            f"\r{DIM}sinal: {RESET}{GREEN}{barra}>{RESET}",
            end="",
            flush=True,
        )
        pausa(40)

    print("\n")
    print(f"{GREEN}Bits transmitidos: {quadro} ...{RESET}")
    pausa(400)
    print(
        f"{BOLD}{GREEN}"
        "Sinal recebido com sucesso pela interface de rede do destino!"
        f"{RESET}"
    )
    pausa(500)


# =============================================================
# FUNÇÕES AUXILIARES DE DESENCAPSULAMENTO
# =============================================================

def remover_ate_colchete(pacote: str, marcador: str) -> str:
    """Remove do marcador até o primeiro ] encontrado."""
    inicio = pacote.find(marcador)

    if inicio == -1:
        return pacote

    fim = pacote.find("]", inicio)

    if fim == -1:
        return pacote

    return pacote[:inicio] + pacote[fim + 1:]


def remover_exato(pacote: str, marcador: str) -> str:
    """Remove a primeira ocorrência exata de uma substring."""
    return pacote.replace(marcador, "", 1)


# =============================================================
# DESTINO: DESENCAPSULAMENTO (Camada 1 -> Camada 7)
# =============================================================

def desencapsular(c: Comunicacao) -> None:
    print(
        f"{BOLD}{BG_BLUE}{WHITE}\n\n"
        f"########## DESTINO: {c.destino}  (DESENCAPSULAMENTO) ##########"
        f"{RESET}"
    )

    # Camada 1: Física
    cabecalho_camada(1, "SUBIDA")
    acao(1, "A NIC (placa de rede) do destino recebe os sinais eletricos,")
    acao(1, "opticos ou de radio e os converte novamente em bits.")
    acao(1, "Os bits sao entregues, organizados, para a camada de Enlace.")

    # Camada 2: Enlace
    cabecalho_camada(2, "SUBIDA")
    acao(2, "O FCS e conferido para verificar se houve erro na transmissao.")
    acao(2, "O endereco MAC de destino e validado (e este equipamento?).")
    acao(2, "O cabecalho MAC e removido, extraindo o pacote de rede.")

    c.pacote = remover_ate_colchete(c.pacote, "[MAC_O=")
    c.pacote = remover_exato(c.pacote, "[FCS]")
    dado_tecnico(2, "FCS", "Integridade confirmada (sem erros)")

    # Camada 3: Rede
    cabecalho_camada(3, "SUBIDA")
    acao(3, "O endereco IP de destino e verificado pelo roteador/host.")
    acao(3, "O cabecalho IP e removido, o segmento e enviado a Transporte.")

    c.pacote = remover_ate_colchete(c.pacote, "[IP ")
    dado_tecnico(3, "ROTEAMENTO", "Pacote confirmado para este host")

    # Camada 4: Transporte
    cabecalho_camada(4, "SUBIDA")

    if c.protocolo_transporte == "TCP":
        acao(4, "TCP confirma recebimento (ACK) e reordena segmentos,")
        acao(4, "se necessario, garantindo entrega confiavel e em ordem.")
    else:
        acao(4, "UDP entrega o datagrama diretamente, sem confirmacao.")

    acao(
        4,
        "A porta de destino identifica a aplicacao que deve receber o dado.",
    )

    c.pacote = remover_ate_colchete(
        c.pacote,
        f"[{c.protocolo_transporte} ",
    )

    dado_tecnico(4, "PORTA DE DESTINO", "")
    print(f"{CYAN}         {c.porta_destino} (aplicacao identificada){RESET}")

    # Camada 5: Sessão
    cabecalho_camada(5, "SUBIDA")
    acao(5, "A sessao logica correspondente e localizada e validada.")
    acao(5, "O dialogo entre origem e destino continua sincronizado.")

    c.pacote = remover_ate_colchete(c.pacote, "[SESSAO")
    c.pacote = remover_exato(c.pacote, "[/SESSAO]")

    # Camada 6: Apresentação
    cabecalho_camada(6, "SUBIDA")
    acao(6, "O dado e decodificado/descriptografado para o formato original")
    acao(6, "que a aplicacao de destino consegue interpretar.")

    c.pacote = remover_exato(c.pacote, "<ENC:UTF8|TLS>")
    c.pacote = remover_exato(c.pacote, "</ENC>")

    # Camada 7: Aplicação
    cabecalho_camada(7, "SUBIDA")
    acao(7, "A aplicacao de destino recebe o dado final e o exibe ao usuario")
    acao(7, "(ex: mensagem aparece na tela do chat, e-mail, navegador etc).")

    print(
        f"\n{BOLD}{GREEN}"
        ">>> MENSAGEM ENTREGUE COM SUCESSO A APLICACAO DE DESTINO <<<"
        f"{RESET}"
    )
    print(f'{BOLD}{WHITE}    "{c.pacote}"{RESET}')


# =============================================================
# RESUMO FINAL
# =============================================================

def resumo(c: Comunicacao) -> None:
    linha_separadora(CYAN)
    print(f"{BOLD}{CYAN}RESUMO DA COMUNICACAO{RESET}")
    linha_separadora(CYAN)

    print(f" Origem ............ {c.origem} ({c.ip_origem} / {c.mac_origem})")
    print(f" Destino ........... {c.destino} ({c.ip_destino} / {c.mac_destino})")
    print(
        f" Protocolo Transporte {c.protocolo_transporte} "
        f"(porta {c.porta_origem} -> {c.porta_destino})"
    )
    print(f" Sessao ............. {c.session_id}")
    print(f' Mensagem original .. "{c.mensagem_original}"')
    print(f' Mensagem entregue .. "{c.pacote}"')

    if c.mensagem_original == c.pacote:
        integridade = f"{GREEN}OK - identica a original{RESET}"
    else:
        integridade = f"{RED}DIVERGENTE{RESET}"

    print(f" Integridade ........ {integridade}")
    linha_separadora(CYAN)


# =============================================================
# TELA DE ABERTURA
# =============================================================

def banner() -> None:
    print(f"{BOLD}{MAGENTA}")
    print("╔══════════════════════════════════════════════════════════════╗")
    print("║        SIMULADOR VISUAL DO MODELO OSI - EM TEMPO REAL       ║")
    print("║   Encapsulamento (Origem) -> Meio Fisico -> Desencapsulamento║")
    print("║                        (Destino)                             ║")
    print("╚══════════════════════════════════════════════════════════════╝")
    print(RESET)

    print(
        f"{DIM}"
        "As 7 camadas: 7-Aplicacao 6-Apresentacao 5-Sessao 4-Transporte\n"
        "              3-Rede 2-Enlace 1-Fisica"
        f"{RESET}"
    )


# =============================================================
# MAIN
# =============================================================

def main() -> None:
    banner()

    while True:
        c = coletar_dados()

        print(f"{YELLOW}\nIniciando simulacao...{RESET}")
        pausa(500)

        encapsular(c)
        transmitir(c)
        desencapsular(c)
        resumo(c)

        continuar = input(
            f"{WHITE}\nDeseja simular outro envio? [s/n]: {RESET}"
        ).strip()

        if not continuar or continuar[0].lower() != "s":
            break

    print(
        f"{BOLD}{CYAN}"
        "\nEncerrando o simulador OSI. Ate a proxima!"
        f"{RESET}"
    )


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print(f"\n\n{YELLOW}Simulacao interrompida pelo usuario.{RESET}")
        sys.exit(0)