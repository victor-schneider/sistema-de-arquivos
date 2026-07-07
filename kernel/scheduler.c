// Implementacao do escalonador de tarefas do kernel.
// O algoritmo padrao e o Round-Robin: as tarefas se revezam em ordem circular,
// cada uma recebendo o processador quando a tarefa atual chama yield().
// E possivel substituir o algoritmo chamando scheduler_set_algorithm().

#include "scheduler.h" // inclui a definicao de sched_algo_t e os prototipos do escalonador
#include "task.h"      // inclui a definicao de TCB, o array tasks[] e task_count

extern void context_switch(void*, void*); // funcao em assembly definida em kernel/context.S
                                          // salva os registradores da tarefa atual e carrega os da proxima

static int current = 0; // indice dentro de tasks[] da tarefa que esta executando no momento

// Algoritmo Round-Robin: calcula o indice da proxima tarefa em ordem circular.
// Quando chega na ultima tarefa, volta para a primeira (indice 0).
static int round_robin()
{
    return (current + 1) % task_count; // soma 1 ao indice atual e aplica modulo para voltar ao inicio quando necessario
}

// Ponteiro para a funcao de escalonamento atualmente configurada.
// Inicializado com round_robin, mas pode ser substituido via scheduler_set_algorithm.
static sched_algo_t current_algo = round_robin;

// Substitui o algoritmo de escalonamento atualmente em uso pelo novo algoritmo informado.
// Ignora o pedido se o ponteiro for NULL para evitar comportamento indefinido.
void scheduler_set_algorithm(sched_algo_t algo)
{
    if (algo)                // verifica se o ponteiro do novo algoritmo e valido (nao nulo)
        current_algo = algo; // substitui o algoritmo atual pelo novo algoritmo
}

// Cede voluntariamente o processador para a proxima tarefa determinada pelo algoritmo.
// Salva o contexto da tarefa atual na memoria e restaura o contexto da proxima tarefa.
void yield()
{
    int prev = current;        // salva o indice da tarefa que esta cedendo o processador
    int next = current_algo(); // chama o algoritmo de escalonamento para obter o indice da proxima tarefa

    current = next; // atualiza o indice da tarefa corrente para a proxima antes de trocar o contexto

    // realiza a troca de contexto: salva todos os registradores da tarefa prev no seu TCB
    // e carrega os registradores do TCB da tarefa next, transferindo o controle do processador
    context_switch(tasks[prev].regs,   // ponteiro para o array de registradores da tarefa que esta saindo
                   tasks[next].regs);  // ponteiro para o array de registradores da tarefa que vai entrar
}

// Inicia a execucao das tarefas chamando diretamente a funcao de entrada da primeira tarefa.
void scheduler_start()
{
    if (task_count == 0) // verifica se ha pelo menos uma tarefa criada
        return;          // encerra sem fazer nada se nao houver tarefas

    tasks[0].entry(); // chama a funcao de entrada da tarefa de indice 0 diretamente, iniciando a execucao
}
