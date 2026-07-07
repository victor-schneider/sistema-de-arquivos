/* Script do linker: define como os segmentos do kernel sao organizados na memoria.
   O linker usa este arquivo para saber onde colocar cada secao (.text, .data, .bss)
   e como calcular simbolos especiais como __bss_start e __global_pointer$. */

OUTPUT_ARCH(riscv) /* indica ao linker que o binario gerado e para a arquitetura RISC-V */
ENTRY(_start)      /* define _start (em boot/start.S) como o simbolo de ponto de entrada do programa */

SECTIONS
{
  . = 0x80200000; /* posiciona o contador de localizacao em 0x80200000:
                     este e o endereco onde o OpenSBI espera encontrar o kernel apos inicializar */

  .text : {                  /* define a secao de codigo executavel */
    KEEP(*(.text.boot))      /* coloca a secao .text.boot primeiro (codigo de boot/start.S);
                                KEEP garante que o linker nao remova esta secao mesmo sem referencias diretas */
    *(.text*)                /* coloca todas as demais secoes de codigo de todos os arquivos objeto em seguida */
  }

  .rodata : { *(.rodata*) }  /* agrupa todas as secoes de dados somente leitura (strings constantes, tabelas fixas) */

  .data : { *(.data*) }      /* agrupa todas as secoes de dados inicializados (variaveis globais com valor inicial) */

  __global_pointer$ = . + 0x800; /* define o simbolo __global_pointer$ usado pelo compilador para acesso rapido
                                    a variaveis globais; o valor e o contador atual + 0x800 (2048 bytes),
                                    que e o centro do intervalo de acesso por offset de 12 bits do compilador */

  .bss : {                   /* define a secao BSS (variaveis globais sem valor inicial) */
    __bss_start = .;         /* define o simbolo __bss_start com o endereco do inicio do BSS;
                                usado pelo boot/start.S para saber onde comecar a zerar */
    *(.bss*)                 /* agrupa todas as secoes .bss de todos os arquivos objeto */
    *(COMMON)                /* agrupa os simbolos COMMON (variaveis globais sem inicializacao explicita em C) */
    __bss_end = .;           /* define o simbolo __bss_end com o endereco do fim do BSS;
                                usado pelo boot/start.S para saber onde parar de zerar */
  }
}
