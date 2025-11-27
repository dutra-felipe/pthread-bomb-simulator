#include "ui.h"
#include "globals.h"
#include <ncurses.h>
#include <pthread.h>
#include <string.h>

// Cores
#define COR_PADRAO 1
#define COR_VERDE  2
#define COR_VERMELHO 3
#define COR_AMARELO 4
#define COR_AZUL 5
#define COR_TITULO 6
#define COR_BANCADA_LIVRE 7
#define COR_BANCADA_OCUPADA 8

void ui_init() {
    initscr();            
    start_color();        
    cbreak();             
    noecho();             
    curs_set(0);          
    keypad(stdscr, TRUE); 

    // Definição de Pares de Cores (Texto, Fundo)
    init_pair(COR_PADRAO, COLOR_WHITE, COLOR_BLACK);
    init_pair(COR_VERDE, COLOR_GREEN, COLOR_BLACK);
    init_pair(COR_VERMELHO, COLOR_RED, COLOR_BLACK);
    init_pair(COR_AMARELO, COLOR_YELLOW, COLOR_BLACK);
    init_pair(COR_AZUL, COLOR_CYAN, COLOR_BLACK);
    
    // Cores novas para visual mais bonito
    init_pair(COR_TITULO, COLOR_WHITE, COLOR_BLUE);     // Barra azul no topo
    init_pair(COR_BANCADA_LIVRE, COLOR_BLACK, COLOR_GREEN); // Fundo verde
    init_pair(COR_BANCADA_OCUPADA, COLOR_WHITE, COLOR_RED); // Fundo vermelho
}

void ui_end() {
    endwin();
}

// --- Funções de Desenho Melhoradas ---

void desenhar_caixa(int y, int x, int height, int width, const char* titulo) {
    // Desenha bordas simples
    attron(COLOR_PAIR(COR_AZUL));
    mvhline(y, x, 0, width);
    mvhline(y + height - 1, x, 0, width);
    mvvline(y, x, 0, height);
    mvvline(y, x + width - 1, 0, height);
    
    // Cantos (Simples para compatibilidade)
    mvaddch(y, x, '+');
    mvaddch(y, x + width - 1, '+');
    mvaddch(y + height - 1, x, '+');
    mvaddch(y + height - 1, x + width - 1, '+');
    attroff(COLOR_PAIR(COR_AZUL));

    // Título da caixa centralizado na borda superior
    if (titulo) {
        attron(COLOR_PAIR(COR_PADRAO) | A_BOLD);
        mvprintw(y, x + 2, " %s ", titulo);
        attroff(COLOR_PAIR(COR_PADRAO) | A_BOLD);
    }
}

void desenhar_titulo() {
    // Desenha uma barra sólida no topo
    attron(COLOR_PAIR(COR_TITULO) | A_BOLD);
    mvhline(0, 0, ' ', COLS); // Preenche a linha inteira com a cor de fundo
    mvprintw(0, 1, "BOMB SQUAD SIMULATOR 2025  |  Modo: Treino  |  [Q] Sair");
    attroff(COLOR_PAIR(COR_TITULO) | A_BOLD);

    // Instruções abaixo
    attron(A_DIM);
    mvprintw(1, 1, "Comando: <ID_TEDAX> + <ID_MODULO> + <ENTER>");
    attroff(A_DIM);
}

void desenhar_bancadas() {
    int y_start = 3;
    desenhar_caixa(y_start, 0, 5, 50, "BANCADAS DE DESARME");

    for(int i=0; i < jogo.qtd_bancadas_total; i++) {
        int x_pos = 2 + (i * 15); // Espaçamento entre bancadas
        
        if (i < (jogo.qtd_bancadas_total - jogo.bancadas_livres)) {
            // Bancada OCUPADA (Bloco vermelho sólido)
            attron(COLOR_PAIR(COR_BANCADA_OCUPADA) | A_BOLD);
            mvprintw(y_start + 2, x_pos, " [ OCUPADA ] ");
            attroff(COLOR_PAIR(COR_BANCADA_OCUPADA) | A_BOLD);
            
            mvprintw(y_start + 3, x_pos + 4, "B-%02d", i+1);
        } else {
            // Bancada LIVRE (Bloco verde sólido)
            attron(COLOR_PAIR(COR_BANCADA_LIVRE) | A_BOLD);
            mvprintw(y_start + 2, x_pos, " [  LIVRE  ] ");
            attroff(COLOR_PAIR(COR_BANCADA_LIVRE) | A_BOLD);
            
            mvprintw(y_start + 3, x_pos + 4, "B-%02d", i+1);
        }
    }
}

void desenhar_tedax() {
    int y_start = 9;
    int altura = jogo.qtd_tedax + 2;
    desenhar_caixa(y_start, 0, altura, 50, "EQUIPE TEDAX");

    for(int i=0; i < jogo.qtd_tedax; i++) {
        Tedax t = jogo.lista_tedax[i];
        int linha = y_start + 1 + i;

        mvprintw(linha, 2, "Agente %02d: ", t.id);
        
        switch(t.estado) {
            case TEDAX_LIVRE:
                attron(COLOR_PAIR(COR_VERDE));
                printw("( ^_^ ) - Aguardando...");
                attroff(COLOR_PAIR(COR_VERDE));
                break;
            case TEDAX_AGUARDANDO_BANCADA:
                attron(COLOR_PAIR(COR_AMARELO) | A_BOLD | A_BLINK);
                printw("( O_O ) - ! ESPERANDO !");
                attroff(COLOR_PAIR(COR_AMARELO) | A_BOLD | A_BLINK);
                break;
            case TEDAX_TRABALHANDO:
                attron(COLOR_PAIR(COR_VERMELHO));
                // ASCII simples de ferramenta
                printw("( >_< ) - Trabalhando [Mod %02d]", t.modulo_alvo_id);
                attroff(COLOR_PAIR(COR_VERMELHO));
                break;
        }
    }
}

void desenhar_mural() {
    int y_start = 9 + jogo.qtd_tedax + 3;
    int altura = 15; // Altura fixa para o mural
    desenhar_caixa(y_start, 0, altura, 50, "MURAL DE AMEACAS");

    // Cabeçalho da tabela
    attron(A_UNDERLINE);
    mvprintw(y_start + 1, 2, "ID   | TIPO      | TEMPO ESTIMADO");
    attroff(A_UNDERLINE);

    int cont = 0;
    for(int i=0; i < MAX_MODULOS; i++) {
        Modulo m = jogo.modulos[i];
        if (m.id != -1 && m.estado == MOD_PENDENTE) {
            if (cont >= altura - 3) break; // Não desenha se passar da caixa
            
            mvprintw(y_start + 2 + cont, 2, "#%02d  | Classe %d  | %02d segundos", 
                     m.id, m.tipo, m.tempo_resolucao);
            cont++;
        }
    }
    
    if (cont == 0) {
        attron(COLOR_PAIR(COR_VERDE) | A_DIM);
        mvprintw(y_start + 2, 2, ">> Nenhuma ameaca ativa. <<");
        attroff(COLOR_PAIR(COR_VERDE) | A_DIM);
    }
}

void ui_draw_all() {
    pthread_mutex_lock(&jogo.mutex_geral);

    erase(); 
    desenhar_titulo();
    desenhar_bancadas();
    desenhar_tedax();
    desenhar_mural();

    pthread_mutex_unlock(&jogo.mutex_geral);

    refresh(); 
}