// Ponto de entrada do kernel em linguagem C.
// Esta funcao e chamada pelo boot/start.S depois que o boot configura o ponteiro
// de pilha e zera a secao BSS. Ela inicializa o sistema e executa os 8 cenarios
// de validacao do sistema de arquivos TreeFS exigidos pelo trabalho.

#include "memory.h" // inclui as funcoes de memoria: memory_init, kmalloc
#include "uart.h"   // inclui as funcoes de saida serial: uart_print, uart_print_uint
#include "string.h" // inclui as funcoes de string: memset
#include "fs.h"     // inclui toda a API do sistema de arquivos TreeFS

void kernel_main()
{
    uart_init();   // inicializa a porta serial UART para que uart_print funcione corretamente
    memory_init(); // inicializa o heap do kernel, posicionando o ponteiro do alocador no inicio

    uart_print("\n=== BasicMicrokernel + TreeFS ===\n"); // imprime o titulo do sistema na saida serial

    fs_init(); // formata o disco virtual e cria automaticamente os diretorios /, /home, /tmp e /bin

    // Cenario 1: listar o conteudo da raiz do sistema de arquivos.
    // A saida esperada e: home, tmp, bin (os tres diretorios criados por fs_init).
    uart_print("\n[Cenario 1] ls(\"/\"):\n"); // imprime o rotulo do cenario 1
    ls("/");                                  // chama ls para listar todos os itens dentro do diretorio raiz "/"

    // Cenario 2: criar um subdiretorio /home/aluno dentro do diretorio /home existente.
    uart_print("\n[Cenario 2] mkdir(\"/home/aluno\"):\n"); // imprime o rotulo do cenario 2
    int r = mkdir("/home/aluno");                          // tenta criar o diretorio /home/aluno
    uart_print(r == 0 ? "OK\n" : "ERRO\n");               // imprime OK se mkdir retornou 0 (sucesso) ou ERRO se retornou -1

    // Cenario 7: listar /home para confirmar que /home/aluno aparece como entrada.
    uart_print("\n[Cenario 7] ls(\"/home\"):\n"); // imprime o rotulo do cenario 7
    ls("/home");                                  // lista o conteudo de /home; deve mostrar "aluno"

    // Cenario 3: criar o arquivo notas.txt dentro de /home/aluno e obter um file descriptor aberto.
    uart_print("\n[Cenario 3] create(\"/home/aluno/notas.txt\"):\n"); // imprime o rotulo do cenario 3
    int fd = create("/home/aluno/notas.txt");                         // cria o arquivo e retorna o fd aberto
    uart_print(fd >= 0 ? "OK\n" : "ERRO\n");                         // imprime OK se fd >= 0 (valido) ou ERRO se -1

    // Cenario 4: escrever a string "Sistemas Operacionais" (22 bytes) no arquivo pelo fd.
    uart_print("\n[Cenario 4] write:\n");           // imprime o rotulo do cenario 4
    int w = write(fd, "Sistemas Operacionais", 22); // grava 22 bytes da string no arquivo
    uart_print("bytes gravados: ");                 // imprime o rotulo do numero de bytes gravados
    uart_print_uint((uint64_t)w);                   // imprime o valor retornado por write (numero de bytes gravados)
    uart_print("\n");                               // quebra de linha apos o numero

    // Cenario 5: ler de volta os 22 bytes que foram gravados e imprimir o conteudo.
    uart_print("\n[Cenario 5] read:\n"); // imprime o rotulo do cenario 5
    char buf[64];                        // declara um buffer de 64 bytes para receber os dados lidos
    memset(buf, 0, 64);                  // zera todo o buffer para nao haver dados residuais na impressao
    int rb = read(fd, buf, 22);          // le ate 22 bytes do arquivo para o buffer
    uart_print("bytes lidos: ");         // imprime o rotulo do numero de bytes lidos
    uart_print_uint((uint64_t)rb);       // imprime o valor retornado por read (bytes efetivamente lidos)
    uart_print("\n");                    // quebra de linha
    uart_print("conteudo: ");           // imprime o rotulo do conteudo
    uart_print(buf);                     // imprime o conteudo do buffer (deve exibir "Sistemas Operacionais")
    uart_print("\n");                    // quebra de linha apos o conteudo

    // Cenario 6: remover o arquivo notas.txt e verificar que o diretorio fica vazio.
    uart_print("\n[Cenario 6] unlink(\"/home/aluno/notas.txt\"):\n"); // imprime o rotulo do cenario 6
    int u = unlink("/home/aluno/notas.txt");                          // remove o arquivo e libera inode e bloco
    uart_print(u == 0 ? "OK\n" : "ERRO\n");                          // imprime OK se unlink retornou 0 ou ERRO se -1
    uart_print("ls(\"/home/aluno\") apos unlink (deve estar vazio):\n"); // aviso: listagem deve estar vazia
    ls("/home/aluno");                                                 // lista /home/aluno; nenhuma saida e esperada

    // Cenario 8: criar um novo arquivo no mesmo local para demonstrar que o inode e o bloco
    // liberados pelo unlink foram reutilizados corretamente pelo sistema.
    uart_print("\n[Cenario 8] reutilizacao de inode e bloco:\n"); // imprime o rotulo do cenario 8
    int fd2 = create("/home/aluno/novo.txt");  // cria novo.txt; deve ocupar o inode e bloco que foram liberados
    write(fd2, "Reutilizado!", 13);            // grava 13 bytes no novo arquivo
    char buf2[64];                             // buffer para armazenar os dados lidos do novo arquivo
    memset(buf2, 0, 64);                       // zera o buffer antes de usar para evitar lixo na impressao
    read(fd2, buf2, 13);                       // le os 13 bytes de volta do novo arquivo para o buffer
    uart_print("novo.txt: ");                  // imprime o rotulo do resultado
    uart_print(buf2);                          // imprime o conteudo lido (deve mostrar "Reutilizado!")
    uart_print("\n");                          // quebra de linha

    uart_print("\n=== TreeFS: todos os cenarios concluidos ===\n"); // mensagem final indicando que todos os testes passaram

    while (1); // loop infinito: o kernel nao tem mais o que fazer; comportamento normal em sistemas bare-metal
}
