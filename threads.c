#include "threads.h"
#include "globals.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ncurses.h> // Para getch()

// --- Função Auxiliar (Interna) ---
void criar_novo_modulo() {
    // Busca slot vazio
    for (int i = 0; i < MAX_MODULOS; i++) {
        if (jogo.modulos[i].id == -1) {
            jogo.modulos[i].id = ++jogo.total_modulos_criados;
            jogo.modulos[i].tipo = rand() % 3; // Tipos 0, 1, 2
            jogo.modulos[i].tempo_resolucao = 5 + (rand() % 10); // 5 a 15 seg
            jogo.modulos[i].estado = MOD_PENDENTE;
            jogo.modulos[i].tedax_responsavel = -1;
            jogo.qtd_modulos_ativos++;
            break;
        }
    }
}

// --- 1. Thread MURAL (Produtor) ---
void *thread_mural(void *arg) {
    (void)arg;
    while (jogo.jogo_rodando) {
        int tempo_espera = 2 + (rand() % 4); // Cria módulo a cada 2-5 seg
        sleep(tempo_espera);

        pthread_mutex_lock(&jogo.mutex_geral);
        
        // Só cria se tiver espaço no buffer
        if (jogo.qtd_modulos_ativos < MAX_MODULOS) {
            criar_novo_modulo();
        }
        
        pthread_mutex_unlock(&jogo.mutex_geral);
    }
    return NULL;
}

// --- 2. Thread TEDAX (Consumidor & Trabalhador) ---
void *thread_tedax(void *arg) {
    int meu_id = *(int*)arg;
    free(arg); // Libera a memória alocada no main para o ID

    while (jogo.jogo_rodando) {
        int tempo_para_trabalhar = 0;

        // --- INÍCIO DA REGIÃO CRÍTICA ---
        pthread_mutex_lock(&jogo.mutex_geral);

        // Verifica se fui designado para algo (pelo coordenador)
        int index_tedax = -1;
        for(int i=0; i<MAX_TEDAX; i++){
            if(jogo.lista_tedax[i].id == meu_id) {
                index_tedax = i;
                break;
            }
        }

        if (index_tedax != -1 && jogo.lista_tedax[index_tedax].modulo_alvo_id != -1) {
            
            // Tenho trabalho! Agora preciso de uma bancada.
            // WHILE em vez de IF para garantir que não foi um "falso despertar"
            while (jogo.bancadas_livres <= 0 && jogo.jogo_rodando) {
                jogo.lista_tedax[index_tedax].estado = TEDAX_AGUARDANDO_BANCADA;
                
                // O PULO DO GATO:
                // Libera o mutex e dorme. Quando acorda (sinal), pega o mutex de volta.
                pthread_cond_wait(&jogo.cond_bancada, &jogo.mutex_geral);
            }

            if (!jogo.jogo_rodando) {
                pthread_mutex_unlock(&jogo.mutex_geral);
                break;
            }

            // Consegui a bancada!
            jogo.bancadas_livres--;
            jogo.lista_tedax[index_tedax].estado = TEDAX_TRABALHANDO;
            
            // Pego informações do módulo para saber quanto tempo dormir
            int mod_alvo = jogo.lista_tedax[index_tedax].modulo_alvo_id;
            for(int i=0; i<MAX_MODULOS; i++) {
                if(jogo.modulos[i].id == mod_alvo) {
                    tempo_para_trabalhar = jogo.modulos[i].tempo_resolucao;
                    jogo.modulos[i].estado = MOD_EM_ANDAMENTO;
                    break;
                }
            }
            
            // Libero o mutex para outros trabalharem enquanto eu "trabalho" (durmo)
            pthread_mutex_unlock(&jogo.mutex_geral);

            // --- TRABALHO SIMULADO (Fora da região crítica) ---
            sleep(tempo_para_trabalhar);

            // --- FIM DO TRABALHO ---
            pthread_mutex_lock(&jogo.mutex_geral);
            
            // Devolve a bancada
            jogo.bancadas_livres++;
            
            // Finaliza a tarefa
            jogo.lista_tedax[index_tedax].estado = TEDAX_LIVRE;
            int id_resolvido = jogo.lista_tedax[index_tedax].modulo_alvo_id;
            jogo.lista_tedax[index_tedax].modulo_alvo_id = -1;

            // Remove o módulo da lista (marca como livre)
            for(int i=0; i<MAX_MODULOS; i++) {
                if(jogo.modulos[i].id == id_resolvido) {
                    jogo.modulos[i].id = -1; // Remove do mural
                    jogo.qtd_modulos_ativos--;
                    break;
                }
            }

            // AVISA OUTROS TEDAX QUE A BANCADA LIBEROU
            pthread_cond_signal(&jogo.cond_bancada); // Ou cond_broadcast para acordar todos
            
        }

        pthread_mutex_unlock(&jogo.mutex_geral);
        // Pequena pausa para não fritar a CPU em loop infinito se estiver ocioso
        usleep(100000); // 100ms
    }
    return NULL;
}

// --- 3. Thread COORDENADOR (Input) ---
void *thread_coordenador(void *arg) {
    (void)arg;
    // Buffer simples para input: "T M" (Tedax Modulo)
    int estado_input = 0; // 0=Lendo Tedax, 1=Lendo Modulo
    int tedax_selecionado = -1;
    int modulo_selecionado = -1;

    while (jogo.jogo_rodando) {
        int ch = getch(); // Lê caractere (pode bloquear dependendo da config do ncurses)
        
        if (ch == 'q' || ch == 'Q') {
            jogo.jogo_rodando = false;
            // Acorda todo mundo para sair
            pthread_cond_broadcast(&jogo.cond_bancada); 
            break;
        }

        // Lógica simplificada de input numérico
        if (ch >= '0' && ch <= '9') {
            int digito = ch - '0';
            if (estado_input == 0) {
                tedax_selecionado = digito;
                estado_input = 1; // Agora espera o módulo
            } else {
                modulo_selecionado = (modulo_selecionado == -1 ? 0 : modulo_selecionado);
                modulo_selecionado = modulo_selecionado * 10 + digito; // Permite IDs > 9
            }
        } else if (ch == 10) { // Enter
            if (tedax_selecionado != -1 && modulo_selecionado != -1) {
                // Tenta despachar a ordem
                pthread_mutex_lock(&jogo.mutex_geral);
                
                // Validações básicas
                int idx_tedax = -1;
                for(int i=0; i<MAX_TEDAX; i++) {
                    if (jogo.lista_tedax[i].id == tedax_selecionado) idx_tedax = i;
                }

                bool modulo_existe = false;
                for(int i=0; i<MAX_MODULOS; i++) {
                    if (jogo.modulos[i].id == modulo_selecionado && jogo.modulos[i].estado == MOD_PENDENTE) 
                        modulo_existe = true;
                }

                if (idx_tedax != -1 && modulo_existe && jogo.lista_tedax[idx_tedax].estado == TEDAX_LIVRE) {
                     jogo.lista_tedax[idx_tedax].modulo_alvo_id = modulo_selecionado;
                }

                pthread_mutex_unlock(&jogo.mutex_geral);
            }
            // Reseta input
            estado_input = 0;
            tedax_selecionado = -1;
            modulo_selecionado = -1;
        }
        
        usleep(50000); // 50ms polling
    }
    return NULL;
}