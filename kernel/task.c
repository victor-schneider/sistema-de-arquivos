// Implementacao do sistema de tarefas do kernel.
// Cada tarefa e descrita por um TCB (Task Control Block) que guarda o estado
// dos registradores do processador e informacoes da tarefa como pilha e prioridade.
// A criacao de uma tarefa prepara o contexto inicial para que o scheduler possa
// comecar a executa-la em algum momento futuro.

#include "task.h"    // inclui a definicao de TCB, MAX_TASKS e DEFAULT_STACK_SIZE
#include "memory.h"  // inclui kmalloc para alocar dinamicamente a pilha de cada tarefa
#include <stdint.h>  // inclui os tipos inteiros de tamanho fixo

TCB tasks[MAX_TASKS]; // array global com o TCB de cada tarefa; suporta ate MAX_TASKS tarefas simultaneas
int task_count = 0;   // quantidade de tarefas criadas ate agora; aumenta a cada chamada a xTaskCreate

// Cria uma nova tarefa registrando sua funcao de entrada, tamanho de pilha e prioridade.
// A tarefa nao executa imediatamente; ela sera chamada pelo scheduler quando for sua vez.
void xTaskCreate(void (*task)(void),   // ponteiro para a funcao que a tarefa vai executar quando iniciar
                 uint32_t stack_size,  // tamanho desejado para a pilha em bytes; 0 usa o valor padrao
                 int priority)         // nivel de prioridade da tarefa utilizado pelo scheduler
{
    if (task_count >= MAX_TASKS) // verifica se o numero maximo de tarefas ja foi atingido
        return;                  // encerra sem criar a tarefa se a tabela estiver cheia

    if (stack_size == 0)               // verifica se o tamanho de pilha nao foi especificado pelo chamador
        stack_size = DEFAULT_STACK_SIZE; // usa o tamanho padrao definido na constante em task.h

    TCB *t = &tasks[task_count]; // obtem o ponteiro para o proximo TCB livre no array global

    t->stack = (uint8_t*)kmalloc(stack_size); // aloca o bloco de memoria que sera usado como pilha da tarefa

    // calcula o topo da pilha: em RISC-V a pilha cresce de enderecos altos para enderecos baixos,
    // portanto o topo e o endereco mais alto (base da pilha + tamanho)
    uint64_t *sp = (uint64_t*)(t->stack + stack_size);

    t->regs[0] = (uint64_t)task; // configura ra (registrador de retorno, x1) com o endereco da funcao da tarefa
    t->regs[1] = (uint64_t)sp;   // configura sp (ponteiro de pilha, x2) com o topo da pilha recem alocada

    t->entry    = task;      // armazena o ponteiro da funcao de entrada no campo entry do TCB
    t->priority = priority;  // armazena a prioridade no campo priority do TCB

    task_count++; // incrementa o contador de tarefas para registrar que uma nova tarefa foi criada
}
