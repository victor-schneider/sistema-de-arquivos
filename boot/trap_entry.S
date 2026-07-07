// Handler de entrada para traps (interrupcoes e excecoes do processador).
// Quando o hardware detecta uma interrupcao ou excecao em modo supervisor,
// o processador salta automaticamente para o endereco configurado no registrador stvec,
// que deve apontar para esta funcao.
// Nesta implementacao minima, o handler simplesmente retorna sem tratar o evento,
// fazendo o processador voltar ao ponto onde foi interrompido.

.section .text    // coloca o codigo na secao de texto executavel
.global trap_entry // exporta o simbolo trap_entry para que o kernel possa configurar stvec com este endereco

trap_entry:
    sret // retorna do modo supervisor para o modo anterior (sret = Supervisor Return)
         // restaura automaticamente o PC, o nivel de privilegio e os flags salvos em sepc e sstatus
