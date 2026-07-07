// Codigo de boot do kernel: primeiro codigo executado quando o QEMU inicia a maquina.
// Responsabilidades em ordem:
//   1. Inicializar o registrador GP (global pointer) para acesso eficiente a variaveis globais.
//   2. Zerar a secao BSS (variaveis globais sem valor inicial), exigido pela convencao da linguagem C.
//   3. Configurar o ponteiro de pilha SP com o topo da pilha do kernel.
//   4. Chamar kernel_main, o ponto de entrada em C.

.section .text.boot   // define que este codigo pertence a secao .text.boot
                      // o linker.ld garante que esta secao vai para o inicio do espaco de codigo em 0x80200000
.global _start        // exporta o simbolo _start para que o linker o reconheca como ponto de entrada
.type _start, @function // informa ao linker que _start e uma funcao (necessario para depuracao e ELF)

_start:

    la gp, __global_pointer$ // carrega em gp o endereco do global pointer calculado pelo linker
                              // gp e usado pelo compilador para acessar variaveis globais com instrucoes de offset curto

    la t0, __bss_start // carrega em t0 o endereco do inicio da secao BSS (definido em linker.ld)
    la t1, __bss_end   // carrega em t1 o endereco do fim da secao BSS (definido em linker.ld)
1:
    bge t0, t1, 2f  // se t0 >= t1, chegou ao fim do BSS; salta para o rotulo 2 encerrando o loop
    sd zero, 0(t0)  // armazena 8 bytes zerados (zero = registrador x0) no endereco apontado por t0
    addi t0, t0, 8  // avanca t0 em 8 bytes para o proximo endereco a ser zerado
    j 1b            // volta incondicionalmente para o rotulo 1 para continuar zerando
2:

    la sp, stack_top // carrega em sp o endereco do topo da pilha do kernel
                     // a pilha cresce para enderecos menores em RISC-V, entao sp comeca no endereco mais alto

    call kernel_main // chama a funcao kernel_main definida em kernel/main.c
                     // kernel_main nao deve retornar; se retornar, cai no loop abaixo

3:  j 3b // loop infinito de seguranca: se kernel_main retornar, o processador fica preso aqui

.section .bss  // coloca o que segue abaixo na secao BSS (sera zerada pelo loop acima)
.align 12      // alinha no proximo multiplo de 2^12 = 4096 bytes (alinhamento de pagina de memoria)
stack:
    .space 8192 // reserva 8192 bytes (8 KB) de espaco para a pilha do kernel
stack_top:      // rotulo que marca o endereco imediatamente acima dos 8192 bytes reservados
                // e para este endereco que sp aponta, representando o topo disponivel da pilha
