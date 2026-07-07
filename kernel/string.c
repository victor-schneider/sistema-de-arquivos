// Implementacao das funcoes basicas de manipulacao de memoria e strings.
// Como o kernel e bare-metal (sem biblioteca C padrao), estas funcoes substituem
// as equivalentes da libc: memset, memcpy, strcmp, strcpy e strlen.
// Sao usadas pelo sistema de arquivos, pelo boot e pelo restante do kernel.

#include <stdint.h> // inclui os tipos inteiros de tamanho fixo como uint8_t e uint64_t

// Preenche os primeiros 'n' bytes do bloco de memoria apontado por 's' com o valor 'c'.
// Retorna o ponteiro 's' original para permitir uso encadeado.
void *memset(void *s, int c, uint64_t n)
{
    uint8_t *p = s;  // ponteiro de 8 bits para percorrer o bloco byte a byte
    while (n--)      // repete enquanto n for maior que 0, decrementando n apos cada verificacao
        *p++ = c;    // grava o byte 'c' no endereco atual e avanca o ponteiro para o proximo byte
    return s;        // retorna o ponteiro original recebido como parametro
}

// Copia 'n' bytes da regiao de memoria 'src' para 'dest'.
// As regioes nao devem se sobrepor. Retorna o ponteiro 'dest' original.
void *memcpy(void *dest, const void *src, uint64_t n)
{
    uint8_t *d       = dest; // ponteiro de escrita que avanca pelo destino
    const uint8_t *s = src;  // ponteiro de leitura que avanca pela origem
    while (n--)              // repete 'n' vezes, decrementando n apos cada verificacao
        *d++ = *s++;         // copia um byte da origem para o destino e avanca ambos os ponteiros
    return dest;             // retorna o ponteiro de destino original
}

// Compara duas strings 'a' e 'b' caractere a caractere.
// Retorna 0 se forem identicas, valor positivo se 'a' > 'b', negativo se 'a' < 'b'.
int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; } // avanca ambos os ponteiros enquanto os caracteres forem iguais e nem 'a' nem 'b' tiver terminado
    return (unsigned char)*a - (unsigned char)*b; // retorna a diferenca numerica entre os primeiros caracteres que divergem
}

// Copia a string 'src' para 'dest', incluindo o caractere nulo de terminacao.
// Retorna o ponteiro 'dest' original.
char *strcpy(char *dest, const char *src)
{
    char *d = dest;          // salva o valor inicial de dest para retornar depois
    while ((*d++ = *src++)); // copia cada caractere de src para dest e avanca os dois ponteiros; para quando copia o '\0'
    return dest;             // retorna o ponteiro original de destino
}

// Retorna o comprimento da string 's' em bytes, sem contar o caractere nulo de terminacao.
uint64_t strlen(const char *s)
{
    uint64_t n = 0;   // inicializa o contador de caracteres em zero
    while (*s++) n++; // avanca o ponteiro e incrementa o contador enquanto o caractere nao for o nulo
    return n;         // retorna o numero total de caracteres encontrados
}
