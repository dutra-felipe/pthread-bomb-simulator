#ifndef GLOBALS_H
#define GLOBALS_H

#include "game_structs.h"

/*
 * Declaração EXTERNA da variável global.
 * O 'extern' avisa ao compilador: "Essa variável 'jogo' existe em algum lugar,
 * não crie uma nova aqui, apenas use a referência."
 */
extern GameState jogo;

/*
 * Inicializa mutexes, variáveis de condição e zera os contadores.
 * Deve ser chamada ANTES de criar qualquer thread.
 */
void init_globals(int qtd_tedax, int qtd_bancadas);

/*
 * Destrói mutexes e limpa recursos ao sair.
 */
void destroy_globals();

#endif // GLOBALS_H