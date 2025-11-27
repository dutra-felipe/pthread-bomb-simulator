#ifndef UI_H
#define UI_H

/*
 * Inicializa ncurses, cores e configurações de teclado.
 */
void ui_init();

/*
 * Função principal de desenho.
 * 1. Bloqueia o Mutex (para ler dados consistentes).
 * 2. Limpa a tela.
 * 3. Desenha Mural, Bancadas e Tedax.
 * 4. Desbloqueia o Mutex.
 * 5. Atualiza (refresh).
 */
void ui_draw_all();

/*
 * Finaliza ncurses e restaura o terminal.
 */
void ui_end();

#endif // UI_H