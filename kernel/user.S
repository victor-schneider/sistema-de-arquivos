// Tarefa de usuario de exemplo que imprime uma mensagem em loop usando ecall.
// Esta tarefa demonstra como uma tarefa poderia chamar o kernel via syscall.
// Nesta implementacao minima, o handler de trap (trap_entry.S) apenas executa sret,
// portanto a ecall retorna imediatamente sem produzir saida real.

.section .text           // coloca o codigo na secao de texto executavel
.global user_task_start  // exporta user_task_start para que possa ser passado como ponteiro de funcao ao scheduler

user_task_start:
    la a0, message // carrega em a0 o endereco da string "Hello from User Mode!\n"
                   // a0 e o primeiro argumento de funcao e aqui serve como parametro da syscall

loop:
    li a7, 1   // carrega o numero 1 em a7, que representa o codigo da syscall de impressao (print)
    ecall      // dispara uma chamada de sistema; o processador salta para trap_entry e depois retorna
    j loop     // volta ao inicio do loop e repete a chamada indefinidamente

.section .rodata        // coloca os dados abaixo na secao de somente leitura (nao pode ser modificada em execucao)
message:
    .string "Hello from User Mode!\n" // string terminada em nulo que seria usada como argumento da syscall de impressao
