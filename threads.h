#ifndef THREADS_H
#define THREADS_H

// Produtor: Cria módulos e coloca no mural
void *thread_mural(void *arg);

// Consumidor: Pega módulo, briga por bancada, resolve
void *thread_tedax(void *arg);

// Interface: Captura input do usuário
void *thread_coordenador(void *arg);

#endif // THREADS_H