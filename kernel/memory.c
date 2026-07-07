// Implementacao do gerenciador de memoria do kernel.
// Usa um alocador do tipo "bump pointer" (alocador linear): cada alocacao apenas
// avanca um ponteiro para frente; memoria liberada com kfree nao e reutilizada.
// O heap fica fixo no endereco 0x80400000 com 8 MB de tamanho.

#include "memory.h" // inclui os prototipos das funcoes de memoria (memory_init, kmalloc, kfree, etc.)

#define HEAP_START 0x80400000UL      // endereco fisico onde o heap do kernel comeca na memoria
#define HEAP_SIZE  (8 * 1024 * 1024) // tamanho total do heap em bytes: 8 MB

static uint8_t *heap_base = (uint8_t*)HEAP_START;               // ponteiro fixo para o primeiro byte do heap
static uint8_t *heap_end  = (uint8_t*)(HEAP_START + HEAP_SIZE); // ponteiro fixo para o byte logo apos o fim do heap
static uint8_t *heap_ptr;                                        // ponteiro movel que aponta para o proximo byte livre

// Inicializa o alocador posicionando o ponteiro movel no inicio do heap.
// Deve ser chamado uma vez antes de qualquer chamada a kmalloc.
void memory_init(void)
{
    heap_ptr = heap_base; // reseta o ponteiro movel para o inicio, descartando quaisquer alocacoes anteriores
}

// Aloca 'size' bytes de memoria contiguous no heap e retorna um ponteiro para o inicio.
// O alinhamento e garantido em 8 bytes para acesso correto a tipos de 64 bits.
// Retorna NULL (0) se nao houver memoria suficiente.
void *kmalloc(uint64_t size)
{
    if (size == 0)    // verifica se o tamanho pedido e zero
        return 0;     // retorna NULL porque nao ha nada a alocar

    // arredonda 'size' para cima ate o proximo multiplo de 8 para garantir alinhamento
    // a expressao (size + 7) & ~7 funciona zerando os 3 bits menos significativos apos somar 7
    size = (size + 7) & ~7ULL;

    if (heap_ptr + size > heap_end) // verifica se ha espaco suficiente no heap para esta alocacao
        return 0;                   // retorna NULL indicando que a memoria acabou

    void *ptr = heap_ptr;  // salva o endereco atual do ponteiro como inicio da regiao a ser retornada
    heap_ptr += size;      // avanca o ponteiro pelo numero de bytes alocados

    return ptr; // retorna o ponteiro para o inicio da memoria alocada
}

// Funcao de liberacao de memoria. Nao faz nada nesta implementacao minima.
// O alocador bump nao suporta reutilizacao de memoria liberada.
void kfree(void *ptr)
{
    (void)ptr; // descarta o parametro para suprimir o aviso de variavel nao utilizada do compilador
}

// Retorna o numero de bytes ja consumidos no heap.
uint64_t memory_used(void)
{
    return (uint64_t)(heap_ptr - heap_base); // diferenca em bytes entre o ponteiro atual e o inicio do heap
}

// Retorna o numero de bytes ainda disponiveis no heap.
uint64_t memory_free(void)
{
    return (uint64_t)(heap_end - heap_ptr); // diferenca em bytes entre o fim do heap e o ponteiro atual
}
