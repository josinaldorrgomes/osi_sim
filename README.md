# Simulador Visual do Modelo OSI (em C e em Python)

Programa de terminal, escrito em C puro e Python, que simula visualmente e em
"tempo real" (com pausas e animações) tudo o que acontece nas 7
camadas do modelo OSI quando uma mensagem é enviada de uma origem até
um destino.

## O que o programa faz

1. **Coleta os dados de entrada** interativamente:
   - Nome do computador de origem
   - Nome do computador de destino
   - Mensagem (dado) a ser enviada
   - Protocolo de transporte (TCP ou UDP)

2. **Encapsulamento na origem** — desce a pilha OSI da Camada 7 até a
   Camada 1, mostrando, para cada camada, tanto a ação que ocorre no
   mundo real quanto os dados técnicos adicionados:
   - **7 – Aplicação**: geração do dado pelo usuário/programa.
   - **6 – Apresentação**: codificação/criptografia do dado.
   - **5 – Sessão**: abertura e identificação da sessão lógica.
   - **4 – Transporte**: segmentação, portas de origem/destino, TCP ou UDP.
   - **3 – Rede**: endereçamento IP de origem e destino.
   - **2 – Enlace**: endereçamento MAC e checagem de erros (FCS).
   - **1 – Física**: conversão do quadro em bits e sinais.

3. **Transmissão pelo meio físico** — animação simulando o envio dos
   bits pelo cabo/fibra/Wi-Fi entre origem e destino.

4. **Desencapsulamento no destino** — sobe a pilha OSI da Camada 1 até
   a Camada 7, removendo cada cabeçalho na ordem inversa em que foi
   adicionado, até entregar a mensagem original, intacta, à aplicação
   de destino.

5. **Resumo final** com todos os endereços, portas, sessão e
   confirmação de integridade da mensagem (compara o dado original
   com o dado efetivamente entregue).

6. Ao final, o programa pergunta se o usuário deseja simular um novo
   envio, permitindo repetir o processo quantas vezes quiser.

## Como compilar e executar

### Usando o Makefile
```bash
make        # compila e gera o binário "osi_simulator"
make run    # compila (se necessário) e já executa o programa
make clean  # remove o binário gerado
```

### Compilando manualmente
```bash
gcc -Wall -O2 -o osi_simulator osi_simulator.c
./osi_simulator
```

### Para Python
```bash
py osi_simulator.py
```

## Requisitos

- Compilador `gcc` (ou compatível com C99/C11).
- Terminal com suporte a códigos de cores ANSI (padrão em Linux e
  macOS; no Windows, use WSL, Git Bash ou um terminal moderno como o
  Windows Terminal).

## Estrutura do projeto

```
osi_simulator.c   -> código-fonte completo do simulador (C)
osi_simulator.py  -> código-fonte completo do simulador (Python)
Makefile          -> automação de build
README.md         -> este arquivo
```

## Observações sobre a simulação

- Os endereços MAC e IP, portas e identificadores de sessão são
  gerados aleatoriamente a cada execução, apenas para tornar a
  simulação mais realista visualmente — não correspondem a uma
  captura de tráfego real de rede.
- O "meio físico" é representado por uma animação textual de
  transmissão de bits, já que o objetivo é didático (visualizar a
  lógica das camadas), e não implementar sockets/rede real.
- A lógica de encapsulamento/desencapsulamento é fiel à ordem e à
  responsabilidade de cada camada do modelo OSI: cada cabeçalho
  adicionado na origem (Camada N) é removido, na ordem inversa, pela
  mesma Camada N no destino.
