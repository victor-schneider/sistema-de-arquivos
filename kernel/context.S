// Implementacao da troca de contexto entre tarefas.
// Salva todos os registradores da tarefa que esta saindo e carrega os registradores
// da tarefa que vai entrar, transferindo o controle do processador.
//
// Convencao de chamada (definida pelo scheduler.c):
//   a0 = ponteiro para o array de registradores da tarefa que esta saindo (old->regs)
//   a1 = ponteiro para o array de registradores da tarefa que vai entrar  (new->regs)
//
// O array regs[] no TCB tem 31 posicoes de 8 bytes cada, uma para cada registrador x1 a x31.
// O mapeamento e: regs[0]=x1(ra), regs[1]=x2(sp), regs[2]=x3(gp), ..., regs[30]=x31(t6).

.section .text          // coloca o codigo na secao de texto executavel
.global context_switch   // exporta context_switch para que o scheduler.c possa chama-la

context_switch:

    # Salva os registradores da tarefa atual no array apontado por a0

    sd ra,   0(a0)  // salva ra  (x1  - return address)      no offset   0 do array
    sd sp,   8(a0)  // salva sp  (x2  - stack pointer)       no offset   8 do array

    sd gp,  16(a0)  // salva gp  (x3  - global pointer)      no offset  16 do array
    sd tp,  24(a0)  // salva tp  (x4  - thread pointer)      no offset  24 do array

    sd t0,  32(a0)  // salva t0  (x5  - temporario)          no offset  32 do array
    sd t1,  40(a0)  // salva t1  (x6  - temporario)          no offset  40 do array
    sd t2,  48(a0)  // salva t2  (x7  - temporario)          no offset  48 do array

    sd s0,  56(a0)  // salva s0  (x8  - salvo / frame ptr)   no offset  56 do array
    sd s1,  64(a0)  // salva s1  (x9  - salvo)               no offset  64 do array

    sd a0,  72(a0)  // salva a0  (x10 - argumento/retorno)   no offset  72 do array
    sd a1,  80(a0)  // salva a1  (x11 - argumento)           no offset  80 do array
    sd a2,  88(a0)  // salva a2  (x12 - argumento)           no offset  88 do array
    sd a3,  96(a0)  // salva a3  (x13 - argumento)           no offset  96 do array
    sd a4, 104(a0)  // salva a4  (x14 - argumento)           no offset 104 do array
    sd a5, 112(a0)  // salva a5  (x15 - argumento)           no offset 112 do array
    sd a6, 120(a0)  // salva a6  (x16 - argumento)           no offset 120 do array
    sd a7, 128(a0)  // salva a7  (x17 - argumento/syscall)   no offset 128 do array

    sd s2, 136(a0)  // salva s2  (x18 - salvo)               no offset 136 do array
    sd s3, 144(a0)  // salva s3  (x19 - salvo)               no offset 144 do array
    sd s4, 152(a0)  // salva s4  (x20 - salvo)               no offset 152 do array
    sd s5, 160(a0)  // salva s5  (x21 - salvo)               no offset 160 do array
    sd s6, 168(a0)  // salva s6  (x22 - salvo)               no offset 168 do array
    sd s7, 176(a0)  // salva s7  (x23 - salvo)               no offset 176 do array
    sd s8, 184(a0)  // salva s8  (x24 - salvo)               no offset 184 do array
    sd s9, 192(a0)  // salva s9  (x25 - salvo)               no offset 192 do array
    sd s10,200(a0)  // salva s10 (x26 - salvo)               no offset 200 do array
    sd s11,208(a0)  // salva s11 (x27 - salvo)               no offset 208 do array

    sd t3, 216(a0)  // salva t3  (x28 - temporario)          no offset 216 do array
    sd t4, 224(a0)  // salva t4  (x29 - temporario)          no offset 224 do array
    sd t5, 232(a0)  // salva t5  (x30 - temporario)          no offset 232 do array
    sd t6, 240(a0)  // salva t6  (x31 - temporario)          no offset 240 do array


    # Carrega os registradores da proxima tarefa do array apontado por a1

    ld ra,   0(a1)  // restaura ra  do offset   0 do array da nova tarefa
    ld sp,   8(a1)  // restaura sp  do offset   8; muda a pilha para a da nova tarefa

    ld gp,  16(a1)  // restaura gp  do offset  16
    ld tp,  24(a1)  // restaura tp  do offset  24

    ld t0,  32(a1)  // restaura t0  do offset  32
    ld t1,  40(a1)  // restaura t1  do offset  40
    ld t2,  48(a1)  // restaura t2  do offset  48

    ld s0,  56(a1)  // restaura s0  do offset  56
    ld s1,  64(a1)  // restaura s1  do offset  64

    ld a0,  72(a1)  // restaura a0  do offset  72

    ld a2,  88(a1)  // restaura a2  do offset  88
    ld a3,  96(a1)  // restaura a3  do offset  96
    ld a4, 104(a1)  // restaura a4  do offset 104
    ld a5, 112(a1)  // restaura a5  do offset 112
    ld a6, 120(a1)  // restaura a6  do offset 120
    ld a7, 128(a1)  // restaura a7  do offset 128

    ld s2, 136(a1)  // restaura s2  do offset 136
    ld s3, 144(a1)  // restaura s3  do offset 144
    ld s4, 152(a1)  // restaura s4  do offset 152
    ld s5, 160(a1)  // restaura s5  do offset 160
    ld s6, 168(a1)  // restaura s6  do offset 168
    ld s7, 176(a1)  // restaura s7  do offset 176
    ld s8, 184(a1)  // restaura s8  do offset 184
    ld s9, 192(a1)  // restaura s9  do offset 192
    ld s10,200(a1)  // restaura s10 do offset 200
    ld s11,208(a1)  // restaura s11 do offset 208

    ld t3, 216(a1)  // restaura t3  do offset 216
    ld t4, 224(a1)  // restaura t4  do offset 224
    ld t5, 232(a1)  // restaura t5  do offset 232
    ld t6, 240(a1)  // restaura t6  do offset 240

    ld a1,  80(a1)  // restaura a1 por ultimo porque a1 ainda era necessario como ponteiro de leitura do array

    ret // retorna: salta para o endereco contido em ra, que e o ponto onde a nova tarefa estava pausada
