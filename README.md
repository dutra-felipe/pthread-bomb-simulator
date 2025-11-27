# Keep Solving and Nobody Explodes – Simulador Concorrente

Trabalho prático da disciplina de **Programação Concorrente**.  
Este projeto simula um ambiente de desarmamento de bombas utilizando a biblioteca `pthread` para gerenciar concorrência e `ncurses` para a interface gráfica no terminal.

---

## 📋 Pré-requisitos

Para compilar e rodar este projeto, você precisa de um ambiente Linux com compilador GCC e a biblioteca `ncurses`.

No Ubuntu/Debian/WSL, instale as dependências com:

```bash
sudo apt-get update
sudo apt-get install build-essential libncurses-dev
```

## 🚀 Compilação e Execução

O projeto utiliza um Makefile para facilitar o processo.

### Compilar
```bash
make
```

### Executar
```bash
./bomb_sim
```

## 🎮 Como Jogar

O jogo é uma simulação de gerenciamento de recursos.

> **Atenção:** A interface oculta o que você digita (modo `noecho`), então confie nos comandos.

### 🎯 Objetivo
Designar técnicos (Tedax) para resolver os módulos antes que a lista fique muito cheia.

### ⌨️ Comandos
A sintaxe é sequencial:

ID_DO_TEDAX + ID_DO_MODULO + ENTER


#### **Exemplo**
Para mandar o Tedax 0 resolver o Módulo 5:

1. Digite `0`
2. Digite `5`
3. Pressione **Enter**

### ❌ Sair
Pressione `q` para fechar o simulador.

---

## ⚙️ Arquitetura e Concorrência

O sistema foi implementado seguindo o padrão **Produtor–Consumidor** com gerenciamento de recursos limitados (Bancadas).

### 1. 🧵 Entidades (Threads)

#### **Mural (Produtor)**
- Gera novas tarefas (módulos) aleatoriamente e as coloca em uma lista compartilhada.

#### **Tedax (Consumidor)**
Aguarda ordens. Quando designado:
- tenta adquirir uma **Bancada**;
- se não houver bancadas livres, entra em **espera**.

#### **Coordenador**
- Lê o input do teclado e despacha as ordens.

#### **Interface (Main)**
- Lê o estado global periodicamente e desenha a tela.

---

### 2. 🔒 Mecanismos de Sincronização

Para evitar *race conditions* e *deadlocks*, foram utilizados:

#### **Mutex (`pthread_mutex_t`)**
- Um mutex global (`mutex_geral`) protege o acesso à struct do jogo.  
- Nenhuma thread lê ou escreve dados (lista de módulos, status dos Tedax, etc.) sem adquirir o lock.

#### **Variável de Condição (`pthread_cond_t`)**
Gerencia a fila de espera pelas bancadas:

- **Wait:**  
  Quando um Tedax precisa trabalhar e `bancadas_livres == 0`, ele executa  
  `pthread_cond_wait`.

- **Signal:**  
  Quando um Tedax termina e libera uma bancada, ele executa  
  `pthread_cond_signal`  
  para acordar o próximo da fila.

---

## 📂 Estrutura de Arquivos

| Arquivo            | Descrição                                                  |
|--------------------|--------------------------------------------------------------|
| `main.c`           | Inicialização das threads e loop de renderização.           |
| `threads.c`        | Lógica de concorrência (Mural, Tedax, Coordenador).         |
| `ui.c`             | Interface gráfica usando ncurses.                           |
| `globals.c`        | Alocação das variáveis compartilhadas.                      |
| `game_structs.h`   | Definição das structs (Modulo, Tedax, GameState).           |
| `Makefile`         | Script de compilação.                                       |
