#include "globals.h"
#include <pthread.h>
#include <stdio.h>

// AQUI ocorre a alocação real na memória.
GameState jogo;

void init_globals(int qtd_tedax, int qtd_bancadas) {
    // 1. Inicializa a sincronização (Padrão POSIX)
    // Se isso falhar, o programa nem deve começar, mas vamos assumir sucesso.
    pthread_mutex_init(&jogo.mutex_geral, NULL);
    pthread_cond_init(&jogo.cond_bancada, NULL);

    // 2. Configura valores iniciais do jogo
    jogo.jogo_rodando = true;
    jogo.qtd_tedax = qtd_tedax;
    
    // Configuração das Bancadas (Recurso Crítico)
    jogo.qtd_bancadas_total = qtd_bancadas;
    jogo.bancadas_livres = qtd_bancadas; // Começa com todas livres

    // 3. Limpa listas e contadores
    jogo.qtd_modulos_ativos = 0;
    jogo.total_modulos_criados = 0;

    // Inicializa array de módulos com "vazio"
    for(int i = 0; i < MAX_MODULOS; i++) {
        jogo.modulos[i].id = -1; // -1 indica slot livre no buffer
        jogo.modulos[i].estado = MOD_PENDENTE;
        jogo.modulos[i].tedax_responsavel = -1;
    }

    // Inicializa array de Tedax
    for(int i = 0; i < MAX_TEDAX; i++) {
        jogo.lista_tedax[i].id = i;
        jogo.lista_tedax[i].estado = TEDAX_LIVRE;
        jogo.lista_tedax[i].modulo_alvo_id = -1; // Sem trabalho
        jogo.lista_tedax[i].bancada_id = -1;
    }
}

void destroy_globals() {
    // Destrói os objetos de sincronização para liberar recursos do SO
    pthread_mutex_destroy(&jogo.mutex_geral);
    pthread_cond_destroy(&jogo.cond_bancada);
}