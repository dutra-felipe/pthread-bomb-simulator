#ifndef GAME_STRUCTS_H
#define GAME_STRUCTS_H

#include <pthread.h>
#include <stdbool.h>

// --- Constantes do Jogo ---
#define MAX_MODULOS 15      // Tamanho do buffer de módulos
#define MAX_TEDAX 5         // Máximo de threads trabalhadoras
#define MAX_BANCADAS 5      // Recurso limitado (seções críticas)

// --- Estados Possíveis ---
typedef enum {
    MOD_PENDENTE = 0,
    MOD_EM_ANDAMENTO = 1,
    MOD_RESOLVIDO = 2
} EstadoModulo;

typedef enum {
    TEDAX_LIVRE = 0,
    TEDAX_AGUARDANDO_BANCADA = 1, // Bloqueado na cond_variable
    TEDAX_TRABALHANDO = 2         // Ocupando bancada e dormindo
} EstadoTedax;

// --- Entidades ---

// 1. O Módulo (A Tarefa)
// Representa o problema que precisa ser resolvido.
typedef struct {
    int id;                 // Identificador único (1, 2, 3...)
    int tipo;               // Tipo do desafio (apenas visual/lógico simples)
    int tempo_resolucao;    // Tempo (segundos) que o Tedax vai gastar
    EstadoModulo estado;
    int tedax_responsavel;  // ID do Tedax que pegou (ou -1)
} Modulo;

// 2. O Tedax (O Trabalhador)
// Thread que consome módulos e ocupa bancadas.
typedef struct {
    int id;                 // 0, 1, 2...
    pthread_t thread_id;    // Handle da thread POSIX
    EstadoTedax estado;
    int modulo_alvo_id;     // ID do módulo que ele foi designado a fazer
    int bancada_id;         // Qual bancada ele está usando (-1 se nenhuma)
} Tedax;

// 3. O Estado Global (Recursos Compartilhados)
// TUDO aqui dentro precisa ser acessado com MUTEX LOCK.
typedef struct {
    // Listas de entidades
    Modulo modulos[MAX_MODULOS];
    Tedax lista_tedax[MAX_TEDAX];
    
    // Contadores e Limites
    int qtd_modulos_ativos;     // Quantos módulos existem no mural agora
    int total_modulos_criados;  // Para gerar IDs únicos
    
    int qtd_tedax;              // Configuração atual (ex: 3)
    int qtd_bancadas_total;     // Configuração atual (ex: 2)
    int bancadas_livres;        // O RECURSO CRÍTICO (Semáforo lógico)
    
    // Controle de Fluxo
    bool jogo_rodando;          // Flag para parar as threads (while(jogo_rodando))
    
    // --- Sincronização (O coração da concorrência) ---
    
    // Mutex "Gordão": Protege TODO o struct GameState.
    // Simples e evita deadlocks complexos para este nível de trabalho.
    pthread_mutex_t mutex_geral;
    
    // Variável de Condição: Fila de espera pelas bancadas.
    // Tedax esperam aqui se (bancadas_livres == 0).
    pthread_cond_t cond_bancada;
    
} GameState;

#endif // GAME_STRUCTS_H