// Implementacao das funcoes de saida pela porta serial UART.
// A UART usada e a NS16550A, mapeada no endereco 0x10000000 na maquina QEMU virt.
// O chip NS16550A e um controlador serial classico com registradores de configuracao
// acessiveis por offsets a partir do endereco base.
// Escrever um byte no registrador de transmissao envia o caractere pela serial,
// que o QEMU redireciona para o terminal.

#include <stdint.h> // inclui os tipos inteiros de tamanho fixo como uint8_t e uint64_t

#define UART0 0x10000000L // endereco base da UART NS16550A mapeada na maquina virtual QEMU virt

// Macros que mapeiam cada registrador do NS16550A acessando offsets em relacao ao endereco base.
// O qualificador volatile impede que o compilador otimize ou elimine esses acessos a memoria.
#define UART_THR  (*(volatile uint8_t*)(UART0 + 0))   // Transmit Holding Register: onde o byte a enviar e escrito
#define UART_IER  (*(volatile uint8_t*)(UART0 + 1))   // Interrupt Enable Register: controla quais eventos geram interrupcao
#define UART_FCR  (*(volatile uint8_t*)(UART0 + 2))   // FIFO Control Register: configura e controla as filas de TX/RX
#define UART_LCR  (*(volatile uint8_t*)(UART0 + 3))   // Line Control Register: define o formato do quadro serial (bits, paridade, stop)
#define UART_MCR  (*(volatile uint8_t*)(UART0 + 4))   // Modem Control Register: controla sinais de handshake do modem
#define UART_LSR  (*(volatile uint8_t*)(UART0 + 5))   // Line Status Register: indica o estado atual da linha (TX pronto, RX disponivel, erros)
#define UART_DLL  (*(volatile uint8_t*)(UART0 + 0))   // Divisor Latch Low: byte menos significativo do divisor de baud rate (quando DLAB=1)
#define UART_DLM  (*(volatile uint8_t*)(UART0 + 1))   // Divisor Latch High: byte mais significativo do divisor de baud rate (quando DLAB=1)

// Inicializa a UART configurando baud rate, formato do quadro e FIFO.
// Deve ser chamada uma vez antes de qualquer uso de uart_putc ou uart_print.
void uart_init(void)
{
    UART_IER = 0x00; // desativa todas as interrupcoes da UART gravando 0 no registrador de interrupcoes
    UART_LCR = 0x80; // ativa o bit DLAB (bit 7 = 1) para permitir acesso aos registradores de divisor de baud rate
    UART_DLL = 0x03; // configura o divisor de baud rate: byte baixo = 3, resultando em aproximadamente 38400 baud no QEMU
    UART_DLM = 0x00; // configura o byte alto do divisor de baud rate como zero
    UART_LCR = 0x03; // desativa o DLAB (bit 7 = 0) e configura o quadro: 8 bits de dados, sem paridade, 1 bit de stop
    UART_FCR = 0xC7; // habilita o FIFO, limpa as filas de TX e RX e define threshold de 14 bytes para interrupcao
    UART_MCR = 0x0B; // ativa os sinais DTR, RTS e OUT2 no registrador de controle do modem
}

extern void uart_putc(char); // declaracao antecipada necessaria para uso dentro do proprio arquivo antes da definicao

// Imprime um numero inteiro sem sinal em formato decimal enviando um digito por vez pela UART.
void uart_print_uint(uint64_t value)
{
    char buf[32]; // buffer temporario para armazenar os digitos em ordem inversa (do menos para o mais significativo)
    int i = 0;    // indice de escrita dentro do buffer

    if (value == 0)       // caso especial: o valor zero nao gera nenhum digito no loop de divisao
    {
        uart_putc('0');   // envia o caractere '0' diretamente pela UART
        return;           // encerra a funcao imediatamente
    }

    while (value > 0)                    // extrai os digitos do numero da direita para a esquerda
    {
        buf[i++] = '0' + (value % 10);  // converte o digito menos significativo para o caractere ASCII e armazena no buffer
        value /= 10;                     // remove o digito menos significativo dividindo o valor por 10
    }

    while (i--)            // envia os digitos armazenados em ordem inversa para imprimir do mais para o menos significativo
        uart_putc(buf[i]); // envia um digito pela UART; como i ja foi decrementado, acessa de i-1 ate 0
}

// Envia um unico caractere pela UART aguardando o transmissor estar pronto.
void uart_putc(char c)
{
    while ((UART_LSR & 0x20) == 0); // aguarda o bit 5 (THRE) do Line Status Register ser 1, indicando que o buffer de TX esta vazio e pronto
    UART_THR = c;                   // escreve o byte no Transmit Holding Register, iniciando o envio do caractere
}

// Envia uma string terminada em nulo pela UART, enviando um caractere por vez.
void uart_print(const char *s)
{
    while (*s)           // continua enquanto o caractere atual nao for o terminador nulo '\0'
        uart_putc(*s++); // envia o caractere atual pela UART e avanca o ponteiro para o proximo
}
