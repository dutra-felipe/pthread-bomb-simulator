#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

// Nossos módulos
#include "globals.h"
#include "ui.h"
#include "threads.h"

int main() {
    // 1. Semente para aleatoriedade (Módulos e Tempos variados)
    srand(time(NULL));

    // 2. Configurações Iniciais
    // Aqui definimos a dificuldade: 3 Trabalhadores disputando 2 Bancadas.
    // Isso garante que haverá contenção (espera por recurso).
    int qtd_tedax = 3;
    int qtd_bancadas = 2;

    // Inicializa memória compartilhada e semáforos/mutexes
    init_globals(qtd_tedax, qtd_bancadas);

    // Inicializa a Interface Gráfica
    ui_init();

    // 3. Criação das Threads
    pthread_t th_mural;
    pthread_t th_coord;
    pthread_t th_tedax[MAX_TEDAX];

    // Thread do Mural (Produtor de tarefas)
    if (pthread_create(&th_mural, NULL, thread_mural, NULL) != 0) {
        ui_end();
        perror("Erro ao criar thread Mural");
        return 1;
    }

    // Thread do Coordenador (Input do usuário)
    if (pthread_create(&th_coord, NULL, thread_coordenador, NULL) != 0) {
        ui_end();
        perror("Erro ao criar thread Coordenador");
        return 1;
    }

    // Threads dos Tedax (Trabalhadores)
    for (int i = 0; i < qtd_tedax; i++) {
        // Alocamos o ID dinamicamente para evitar condição de corrida na criação
        int *id = malloc(sizeof(int));
        *id = i; 
        
        if (pthread_create(&th_tedax[i], NULL, thread_tedax, (void*)id) != 0) {
            ui_end();
            perror("Erro ao criar thread Tedax");
            return 1;
        }
    }

    // 4. Loop Principal (Atua como a "Thread de UI")
    // O main não morre; ele fica responsável por desenhar a tela
    while (jogo.jogo_rodando) {
        ui_draw_all();
        usleep(40000); // ~25 FPS (40ms)
    }

    // 5. Encerramento e Limpeza
    // Quando o loop acaba (usuário apertou 'q'), esperamos as threads morrerem
    
    // O Coordenador já saiu, falta o Mural e os Tedax.
    // Como eles estão em loops infinitos ou wait, o ideal seria usar flags
    // ou cancel, mas aqui vamos apenas esperar o join visualmente breve.
    // (Nota: Num sistema real, precisaríamos sinalizar todas as cond_vars para acordar quem dorme)
    
    // Força acordar qualquer Tedax que esteja preso esperando bancada para ele sair
    pthread_mutex_lock(&jogo.mutex_geral);
    pthread_cond_broadcast(&jogo.cond_bancada);
    pthread_mutex_unlock(&jogo.mutex_geral);

    pthread_join(th_mural, NULL);
    pthread_join(th_coord, NULL);
    for (int i = 0; i < qtd_tedax; i++) {
        pthread_join(th_tedax[i], NULL);
    }

    // Restaura o terminal
    ui_end();
    
    // Destrói mutexes
    destroy_globals();

    printf("Simulacao encerrada com sucesso.\n");
    return 0;
}