// Implementacao do sistema de arquivos TreeFS.
// Este arquivo contem toda a logica do sistema: gerenciamento de blocos e inodes,
// operacoes de diretorio, resolucao de caminhos e as funcoes de criacao, leitura,
// escrita e remocao de arquivos e diretorios.
// O disco fisico e simulado por um array de bytes na memoria RAM do kernel.

#include "fs.h"     // inclui as constantes, estruturas e assinaturas do TreeFS
#include "string.h" // inclui memset, memcpy, strcmp e strcpy
#include "uart.h"   // inclui uart_print para imprimir mensagens pela saida serial

// Disco virtual e estruturas globais.
// Todas as variaveis abaixo sao estaticas: existem apenas dentro deste arquivo.
// Por serem globais nao inicializadas, ficam na secao BSS, que o boot/start.S zera antes de kernel_main.

static superblock_t superblock;               // superbloco com informacoes globais do sistema de arquivos
static uint8_t      inode_bitmap[MAX_INODES]; // bitmap de inodes: posicao i = 0 significa livre, 1 significa ocupado
static uint8_t      block_bitmap[MAX_BLOCKS]; // bitmap de blocos: posicao i = 0 significa livre, 1 significa ocupado
static inode_t      inode_table[MAX_INODES];  // tabela de inodes com os metadados de todos os arquivos e diretorios
static uint8_t      disk[MAX_BLOCKS][BLOCK_SIZE]; // disco virtual: 256 blocos de 512 bytes = 128 KB de armazenamento
static fd_entry_t   fd_table[MAX_FD];         // tabela de file descriptors para controlar os arquivos abertos


// Gerenciamento de Blocos


// Encontra o primeiro bloco livre, marca como ocupado, zera o conteudo e retorna o indice.
// Retorna -1 se nao houver blocos disponiveis.
int block_alloc(void)
{
    // começa em i=1 porque o bloco 0 e reservado como sentinela de "nenhum bloco alocado":
    // o campo inode->blocks[i] usa 0 para indicar slot vazio, entao o bloco real 0 nunca pode ser usado
    for (uint32_t i = 1; i < MAX_BLOCKS; i++) { // percorre todos os indices de bloco possiveis
        if (block_bitmap[i] == 0) {              // verifica se este bloco esta livre (valor 0 no bitmap)
            block_bitmap[i] = 1;                 // marca o bloco como ocupado gravando 1 no bitmap
            memset(disk[i], 0, BLOCK_SIZE);      // zera os 512 bytes do bloco para garantir conteudo limpo
            return (int)i;                       // retorna o indice do bloco que foi alocado
        }
    }
    return -1; // retorna -1 indicando que todos os blocos estao em uso
}

// Libera um bloco tornando-o disponivel para alocacoes futuras.
// Zera os dados do bloco para evitar que conteudo antigo seja lido depois.
void block_free(uint32_t block)
{
    if (block >= MAX_BLOCKS)             // verifica se o indice esta dentro dos limites validos
        return;                          // encerra sem fazer nada se o indice for invalido
    block_bitmap[block] = 0;             // marca o bloco como livre no bitmap
    memset(disk[block], 0, BLOCK_SIZE);  // apaga todos os dados do bloco zerando os 512 bytes
}


// Gerenciamento de Inodes


// Encontra o primeiro inode livre, marca como ocupado, inicializa com zeros e retorna o ponteiro.
// Retorna NULL se todos os inodes estiverem em uso.
inode_t *inode_alloc(void)
{
    for (uint32_t i = 0; i < MAX_INODES; i++) { // percorre todos os indices de inode possiveis
        if (inode_bitmap[i] == 0) {              // verifica se este inode esta livre
            inode_bitmap[i] = 1;                 // marca o inode como ocupado no bitmap
            memset(&inode_table[i], 0, sizeof(inode_t)); // zera toda a estrutura inode para garantir estado inicial limpo
            inode_table[i].valid = 1;            // seta o campo valid para 1, indicando que o inode esta em uso
            return &inode_table[i];              // retorna o ponteiro para o inode alocado
        }
    }
    return 0; // retorna NULL quando nao ha inodes livres
}

// Libera o inode no indice idx, apagando sua estrutura e marcando-o como disponivel.
void inode_free(uint32_t idx)
{
    if (idx >= MAX_INODES)                           // verifica se o indice e valido
        return;                                      // encerra sem fazer nada se o indice estiver fora do limite
    inode_bitmap[idx] = 0;                           // marca o inode como livre no bitmap
    memset(&inode_table[idx], 0, sizeof(inode_t));  // apaga todos os campos da estrutura zerando a memoria
}

// Converte um ponteiro para um inode em seu indice numerico dentro de inode_table.
// Usa aritmetica de ponteiros: subtrai o endereco do inicio do array do endereco do inode.
static int inode_to_idx(inode_t *inode)
{
    return (int)(inode - inode_table); // a diferenca entre dois ponteiros do mesmo array da o indice diretamente
}


// Operacoes internas de Diretorio


// Procura uma entrada com o nome informado dentro dos blocos de dados de um diretorio.
// Retorna o inode_idx da entrada encontrada, ou -1 se nao existir.
static int dir_find(inode_t *dir, const char *name)
{
    uint32_t per_block = BLOCK_SIZE / sizeof(dir_entry_t); // calcula quantas entradas de diretorio cabem em um bloco

    for (uint32_t b = 0; b < MAX_BLOCKS_PER_INODE; b++) { // percorre cada slot de bloco do inode de diretorio
        if (dir->blocks[b] == 0)                           // verifica se este slot de bloco esta vazio (nao alocado)
            continue;                                      // pula para o proximo slot se nao ha bloco aqui

        dir_entry_t *ents = (dir_entry_t *)disk[dir->blocks[b]]; // interpreta os bytes do bloco como array de entradas

        for (uint32_t i = 0; i < per_block; i++) {             // percorre cada entrada dentro do bloco
            if (ents[i].inode_idx != 0 &&                      // verifica se o slot nao esta vazio (inode_idx 0 = vazio)
                strcmp(ents[i].name, name) == 0)               // compara o nome da entrada com o nome buscado
                return (int)ents[i].inode_idx;                 // retorna o indice do inode da entrada encontrada
        }
    }
    return -1; // retorna -1 se nao encontrou nenhuma entrada com o nome informado
}

// Insere uma nova entrada (nome -> inode_idx) dentro de um diretorio.
// Passo 1: tenta reutilizar um slot vazio em um bloco ja alocado.
// Passo 2: se nao ha slot vazio, aloca um novo bloco para o diretorio.
// Retorna 0 em sucesso ou -1 se o diretorio esta cheio e nao pode crescer.
static int dir_add(inode_t *dir, const char *name, uint32_t inode_idx)
{
    uint32_t per_block = BLOCK_SIZE / sizeof(dir_entry_t); // numero de entradas por bloco

    // Passo 1: procura um slot vazio dentro dos blocos ja alocados para reutilizar
    for (uint32_t b = 0; b < MAX_BLOCKS_PER_INODE; b++) { // itera sobre cada slot de bloco do diretorio
        if (dir->blocks[b] == 0)                           // pula slots de bloco que ainda nao foram alocados
            continue;

        dir_entry_t *ents = (dir_entry_t *)disk[dir->blocks[b]]; // aponta para as entradas do bloco atual

        for (uint32_t i = 0; i < per_block; i++) { // percorre cada entrada dentro do bloco
            if (ents[i].inode_idx == 0) {           // verifica se o slot esta vazio (inode_idx igual a 0)
                ents[i].inode_idx = inode_idx;      // grava o indice do inode neste slot
                strcpy(ents[i].name, name);         // copia o nome para o campo name desta entrada
                return 0;                           // retorna sucesso apos inserir a entrada
            }
        }
    }

    // Passo 2: nenhum slot vazio encontrado; aloca um novo bloco para expandir o diretorio
    for (uint32_t b = 0; b < MAX_BLOCKS_PER_INODE; b++) { // procura um slot de bloco vazio no inode do diretorio
        if (dir->blocks[b] != 0)    // pula os slots de bloco que ja estao ocupados
            continue;

        int blk = block_alloc();    // aloca um novo bloco de dados no disco
        if (blk < 0)                // verifica se a alocacao falhou por falta de espaco
            return -1;              // retorna erro se nao ha blocos livres

        dir->blocks[b] = (uint32_t)blk;             // registra o indice do novo bloco no inode do diretorio
        dir_entry_t *ents = (dir_entry_t *)disk[blk]; // aponta para as entradas do novo bloco (todas zeradas)
        ents[0].inode_idx = inode_idx;               // grava o inode_idx na primeira posicao do novo bloco
        strcpy(ents[0].name, name);                  // copia o nome para a primeira posicao do novo bloco
        return 0;                                    // retorna sucesso
    }

    return -1; // retorna -1 quando o diretorio atingiu o limite de blocos e nao pode crescer mais
}

// Remove logicamente uma entrada de um diretorio zerando inode_idx e name.
// O slot zerado fica disponivel para reutilizacao futura pelo dir_add.
// Retorna 0 em sucesso ou -1 se a entrada nao foi encontrada.
static int dir_remove(inode_t *dir, const char *name)
{
    uint32_t per_block = BLOCK_SIZE / sizeof(dir_entry_t); // numero de entradas por bloco

    for (uint32_t b = 0; b < MAX_BLOCKS_PER_INODE; b++) { // percorre os blocos alocados do diretorio
        if (dir->blocks[b] == 0)                           // pula blocos nao alocados
            continue;

        dir_entry_t *ents = (dir_entry_t *)disk[dir->blocks[b]]; // aponta para as entradas do bloco

        for (uint32_t i = 0; i < per_block; i++) {             // percorre cada entrada do bloco
            if (ents[i].inode_idx != 0 &&                      // verifica se o slot nao esta vazio
                strcmp(ents[i].name, name) == 0) {             // verifica se o nome coincide com o buscado
                ents[i].inode_idx = 0;                         // zera o inode_idx marcando o slot como disponivel
                memset(ents[i].name, 0, MAX_FILENAME);         // apaga o nome zerando todos os bytes do campo
                return 0;                                      // retorna sucesso
            }
        }
    }
    return -1; // retorna -1 se o nome nao foi encontrado em nenhum bloco do diretorio
}


// Parsing de Caminho


// Divide um caminho absoluto no diretorio pai e no nome do ultimo componente.
// Exemplos:
//   "/home/aluno/notas.txt" -> parent = "/home/aluno", name = "notas.txt"
//   "/home"                 -> parent = "/",            name = "home"
static void path_parent(const char *path, char *parent, char *name)
{
    int last = -1;                          // armazena o indice da ultima barra encontrada; -1 significa nenhuma ainda
    for (int i = 0; path[i] != '\0'; i++) { // percorre o caminho caractere por caractere ate o fim da string
        if (path[i] == '/')                 // verifica se o caractere atual e uma barra
            last = i;                       // atualiza last com o indice desta barra
    }

    if (last <= 0) {              // se a ultima barra esta na posicao 0 (ex: "/home"), o pai e a raiz "/"
        parent[0] = '/';          // coloca o caractere '/' como primeiro byte do buffer pai
        parent[1] = '\0';         // termina a string do pai com o caractere nulo
        strcpy(name, path + 1);   // copia tudo que vem depois da primeira barra como nome (ex: "home")
    } else {
        for (int i = 0; i < last; i++) // copia os caracteres do inicio do caminho ate (exclusive) a ultima barra
            parent[i] = path[i];       // copia um caractere por vez para o buffer do pai
        parent[last] = '\0';           // termina a string do pai com o caractere nulo na posicao da ultima barra
        strcpy(name, path + last + 1); // copia tudo que vem depois da ultima barra como nome (ex: "notas.txt")
    }
}


// Resolucao de Caminhos


// Resolve um caminho absoluto percorrendo a arvore de diretorios e retorna o inode correspondente.
// Retorna NULL se algum componente do caminho nao existir ou se um componente intermediario nao for diretorio.
inode_t *path_lookup(const char *path)
{
    if (path == 0 || path[0] != '/') // verifica se o caminho e nao nulo e comeca com barra (caminho absoluto)
        return 0;                    // retorna NULL se o caminho for invalido

    if (path[1] == '\0')             // verifica se o caminho e exatamente "/" sem mais componentes
        return &inode_table[0];      // retorna o inode raiz que sempre esta no indice 0

    inode_t *current = &inode_table[0]; // comeca a navegacao pelo inode raiz (indice 0)
    uint32_t i = 1;                     // comeca em 1 para pular a barra inicial do caminho

    while (path[i] != '\0') {       // continua enquanto nao chegou ao fim do caminho
        char token[MAX_FILENAME];    // buffer para armazenar o componente atual do caminho
        uint32_t t = 0;             // contador de caracteres do componente atual

        // extrai o proximo componente: copia caracteres ate encontrar uma barra ou o fim da string
        while (path[i] != '\0' && path[i] != '/' && t < MAX_FILENAME - 1)
            token[t++] = path[i++]; // copia o caractere atual no buffer do token e avanca ambos os indices
        token[t] = '\0';            // termina a string do token com o caractere nulo

        if (path[i] == '/')         // se o caractere atual e uma barra separadora de componentes
            i++;                    // avanca o indice para pular a barra e ir para o inicio do proximo componente

        if (t == 0)                 // se o componente extraido esta vazio (duas barras seguidas), ignora
            continue;

        if (current->type != INODE_DIR) // verifica se o no atual e um diretorio antes de tentar navegar dentro
            return 0;                   // retorna NULL se tentar entrar em um arquivo como se fosse diretorio

        int idx = dir_find(current, token); // procura o componente atual dentro do diretorio corrente
        if (idx < 0)                        // verifica se o componente foi encontrado
            return 0;                       // retorna NULL se o componente nao existe no diretorio

        current = &inode_table[idx]; // avanca current para o inode do componente encontrado
    }

    return current; // retorna o ponteiro para o inode do ultimo componente do caminho
}


// Inicializacao do Sistema de Arquivos


// Helper interno usado apenas por fs_init para criar um subdiretorio dentro de um pai.
// Aloca um inode, aloca um bloco de dados e insere a entrada no diretorio pai.
static int make_dir(inode_t *parent, const char *name)
{
    inode_t *nd = inode_alloc();  // aloca o proximo inode livre para o novo diretorio
    if (nd == 0)                  // verifica se a alocacao falhou por falta de inodes
        return -1;                // retorna erro se nao ha inodes disponiveis

    nd->type  = INODE_DIR;        // define o tipo do inode como diretorio
    nd->links = 1;                // inicializa o contador de referencias com 1

    int blk = block_alloc();      // aloca um bloco de dados para guardar as futuras entradas deste diretorio
    if (blk < 0) {                // verifica se a alocacao do bloco falhou
        inode_free((uint32_t)inode_to_idx(nd)); // libera o inode ja alocado para nao desperdicar recursos
        return -1;                // retorna erro se nao ha blocos disponiveis
    }
    nd->blocks[0] = (uint32_t)blk; // associa o bloco alocado ao primeiro slot de bloco do inode

    return dir_add(parent, name, (uint32_t)inode_to_idx(nd)); // insere o novo diretorio como entrada no pai
}

// Formata o disco virtual e cria a estrutura inicial do TreeFS.
// Deve ser chamado uma unica vez antes de qualquer outra operacao do sistema de arquivos.
// Apos a execucao, o sistema tera automaticamente os diretorios /, /home, /tmp e /bin.
int fs_init(void)
{
    memset(inode_bitmap, 0, sizeof(inode_bitmap)); // zera o bitmap de inodes, marcando todos como livres
    memset(block_bitmap, 0, sizeof(block_bitmap)); // zera o bitmap de blocos, marcando todos como livres
    memset(inode_table,  0, sizeof(inode_table));  // apaga todas as estruturas de inode
    memset(fd_table,     0, sizeof(fd_table));     // apaga toda a tabela de file descriptors

    superblock.magic        = TREEFS_MAGIC; // grava o numero magico "TRFS" para identificar o sistema de arquivos
    superblock.total_blocks = MAX_BLOCKS;   // registra a quantidade total de blocos no superbloco
    superblock.total_inodes = MAX_INODES;   // registra a quantidade total de inodes no superbloco
    superblock.block_size   = BLOCK_SIZE;   // registra o tamanho de cada bloco no superbloco

    // cria manualmente o inode raiz no indice 0.
    // nao usa inode_alloc() porque a raiz DEVE ocupar o indice 0, e inode_alloc() retornaria o primeiro livre
    inode_bitmap[0]        = 1;         // marca o inode 0 como ocupado no bitmap
    inode_table[0].valid   = 1;         // marca o inode 0 como valido e em uso
    inode_table[0].type    = INODE_DIR; // define o inode 0 como diretorio (a raiz e sempre um diretorio)
    inode_table[0].links   = 1;         // define 1 como o numero inicial de referencias para a raiz

    // cria os tres diretorios iniciais dentro da raiz.
    // o dir_add chamado dentro de make_dir vai alocar o bloco de dados da raiz na primeira insercao
    inode_t *root = &inode_table[0]; // ponteiro de conveniencia para o inode raiz
    make_dir(root, "home");          // cria o diretorio /home dentro da raiz
    make_dir(root, "tmp");           // cria o diretorio /tmp dentro da raiz
    make_dir(root, "bin");           // cria o diretorio /bin dentro da raiz

    return 0; // retorna 0 indicando que a inicializacao foi concluida com sucesso
}


// Navegacao e Listagem


// Lista o conteudo de um diretorio imprimindo o nome de cada entrada pela saida serial.
// Retorna 0 em sucesso ou -1 se o caminho nao existir ou nao for um diretorio.
int ls(const char *path)
{
    inode_t *dir = path_lookup(path);           // resolve o caminho para obter o inode do diretorio
    if (dir == 0 || dir->type != INODE_DIR)    // verifica se o caminho existe e corresponde a um diretorio
        return -1;                              // retorna erro se o caminho e invalido ou nao e diretorio

    uint32_t per_block = BLOCK_SIZE / sizeof(dir_entry_t); // calcula quantas entradas cabem em cada bloco

    for (uint32_t b = 0; b < MAX_BLOCKS_PER_INODE; b++) { // percorre cada slot de bloco do diretorio
        if (dir->blocks[b] == 0)                           // pula slots de bloco nao alocados
            continue;

        dir_entry_t *ents = (dir_entry_t *)disk[dir->blocks[b]]; // aponta para as entradas do bloco atual

        for (uint32_t i = 0; i < per_block; i++) { // percorre cada entrada dentro do bloco
            if (ents[i].inode_idx != 0) {           // imprime apenas entradas validas (inode_idx diferente de 0)
                uart_print(ents[i].name);            // envia o nome do arquivo ou diretorio pela UART
                uart_print("\n");                    // envia uma quebra de linha apos cada nome
            }
        }
    }
    return 0; // retorna 0 indicando que a listagem foi concluida com sucesso
}


// Criacao de Diretorios e Arquivos


// Cria um novo diretorio no caminho absoluto especificado.
// Retorna 0 em sucesso ou -1 em qualquer erro (pai inexistente, nome duplicado, sem recursos).
int mkdir(const char *path)
{
    char parent_path[64];    // buffer para armazenar o caminho do diretorio pai
    char name[MAX_FILENAME]; // buffer para armazenar o nome do novo diretorio

    path_parent(path, parent_path, name); // divide o caminho em pai e nome do ultimo componente

    if (name[0] == '\0')     // verifica se o nome extraido esta vazio (caminho mal formado)
        return -1;           // retorna erro se nao ha nome valido

    inode_t *parent = path_lookup(parent_path);         // resolve o caminho do pai para obter seu inode
    if (parent == 0 || parent->type != INODE_DIR)       // verifica se o pai existe e e um diretorio
        return -1;                                      // retorna erro se o pai nao existe ou nao e diretorio

    if (dir_find(parent, name) >= 0) // verifica se ja existe alguma entrada com este nome no pai
        return -1;                   // retorna erro para evitar criar um diretorio duplicado

    inode_t *nd = inode_alloc();     // aloca um inode livre para o novo diretorio
    if (nd == 0)                     // verifica se a alocacao falhou
        return -1;                   // retorna erro se nao ha inodes disponiveis

    nd->type  = INODE_DIR;           // define o tipo do inode como diretorio
    nd->links = 1;                   // inicializa o contador de referencias com 1

    int blk = block_alloc();         // aloca um bloco de dados para as futuras entradas do novo diretorio
    if (blk < 0) {                   // verifica se a alocacao do bloco falhou
        inode_free((uint32_t)inode_to_idx(nd)); // libera o inode para nao deixar recurso perdido
        return -1;                   // retorna erro se nao ha blocos disponiveis
    }
    nd->blocks[0] = (uint32_t)blk;  // registra o bloco alocado no primeiro slot do inode

    dir_add(parent, name, (uint32_t)inode_to_idx(nd)); // insere a entrada do novo diretorio no pai
    return 0; // retorna 0 indicando sucesso
}

// Cria um novo arquivo vazio no caminho absoluto especificado e retorna um file descriptor aberto.
// Retorna o numero do fd em sucesso ou -1 em qualquer erro.
int create(const char *path)
{
    char parent_path[64];    // buffer para o caminho do diretorio pai
    char name[MAX_FILENAME]; // buffer para o nome do novo arquivo

    path_parent(path, parent_path, name); // divide o caminho em pai e nome

    if (name[0] == '\0')     // verifica se o nome esta vazio
        return -1;           // retorna erro se o nome for invalido

    inode_t *parent = path_lookup(parent_path);   // obtem o inode do diretorio pai
    if (parent == 0 || parent->type != INODE_DIR) // verifica se o pai e valido e e um diretorio
        return -1;                                // retorna erro se o pai nao existe ou nao e diretorio

    if (dir_find(parent, name) >= 0) // verifica se ja existe um arquivo ou diretorio com este nome
        return -1;                   // retorna erro para evitar duplicata

    inode_t *nd = inode_alloc();     // aloca um inode livre para o novo arquivo
    if (nd == 0)                     // verifica se a alocacao falhou
        return -1;                   // retorna erro se nao ha inodes disponiveis

    nd->type  = INODE_FILE;          // define o tipo do inode como arquivo regular
    nd->links = 1;                   // inicializa o contador de referencias com 1
    nd->size  = 0;                   // inicializa o tamanho como zero pois o arquivo esta vazio

    int new_idx = inode_to_idx(nd);               // obtem o indice numerico do inode recem alocado
    dir_add(parent, name, (uint32_t)new_idx);     // insere a entrada do novo arquivo no diretorio pai

    for (int fd = 0; fd < MAX_FD; fd++) { // percorre todos os slots da tabela de file descriptors
        if (fd_table[fd].valid == 0) {    // verifica se o slot esta disponivel
            fd_table[fd].inode_idx = new_idx; // associa o indice do inode ao file descriptor
            fd_table[fd].valid     = 1;       // marca o fd como em uso
            return fd;                        // retorna o numero do fd para o chamador
        }
    }

    return -1; // retorna -1 se nao ha nenhum fd disponivel na tabela
}


// Escrita e Leitura de Arquivos


// Grava 'size' bytes do buffer 'buf' nos blocos de dados do arquivo apontado pelo fd.
// Aloca blocos de dados conforme necessario. Grava sempre a partir do inicio do arquivo.
// Retorna a quantidade de bytes efetivamente gravados ou -1 em erro de fd.
int write(int fd, const void *buf, uint32_t size)
{
    if (fd < 0 || fd >= MAX_FD || fd_table[fd].valid == 0) // verifica se o fd e valido e esta aberto
        return -1;                                         // retorna erro se o fd for invalido

    inode_t *inode = &inode_table[fd_table[fd].inode_idx]; // obtem o ponteiro para o inode do arquivo pelo fd

    if (inode->type != INODE_FILE) // verifica se o inode e de um arquivo regular (nao se pode escrever em diretorio)
        return -1;                 // retorna erro se o inode nao for do tipo arquivo

    const uint8_t *src = (const uint8_t *)buf; // ponteiro de leitura que avanca pelo buffer de entrada
    uint32_t remaining = size;                 // quantos bytes ainda precisam ser gravados
    uint32_t written   = 0;                    // quantos bytes ja foram gravados com sucesso
    int      slot      = 0;                    // indice do slot de bloco atual dentro do inode (0 a 7)

    while (remaining > 0 && slot < MAX_BLOCKS_PER_INODE) { // continua enquanto ha dados a gravar e slots disponiveis
        if (inode->blocks[slot] == 0) {    // verifica se este slot ainda nao tem um bloco alocado
            int blk = block_alloc();       // aloca um novo bloco de dados para este slot
            if (blk < 0)                   // verifica se a alocacao falhou por falta de espaco no disco
                break;                     // interrompe a gravacao se nao ha mais blocos livres
            inode->blocks[slot] = (uint32_t)blk; // registra o indice do novo bloco no slot do inode
        }

        // calcula quantos bytes copiar nesta iteracao: usa o menor valor entre o que resta e o tamanho do bloco
        uint32_t to_copy = remaining > BLOCK_SIZE ? BLOCK_SIZE : remaining;
        memcpy(disk[inode->blocks[slot]], src, to_copy); // copia os dados do buffer de entrada para o bloco no disco

        src       += to_copy; // avanca o ponteiro de leitura no buffer de entrada pela quantidade copiada
        written   += to_copy; // acumula o total de bytes ja gravados
        remaining -= to_copy; // desconta os bytes gravados da quantidade restante
        slot++;               // avanca para o proximo slot de bloco no inode
    }

    inode->size = written; // atualiza o campo size do inode com o total de bytes efetivamente gravados
    return (int)written;   // retorna a quantidade de bytes gravados para o chamador
}

// Le ate 'size' bytes do arquivo apontado pelo fd para o buffer 'buf'.
// Le sempre a partir do inicio do arquivo.
// Retorna a quantidade de bytes efetivamente lidos ou -1 em erro de fd.
int read(int fd, void *buf, uint32_t size)
{
    if (fd < 0 || fd >= MAX_FD || fd_table[fd].valid == 0) // verifica se o fd e valido e esta aberto
        return -1;                                         // retorna erro se o fd for invalido

    inode_t *inode = &inode_table[fd_table[fd].inode_idx]; // obtem o ponteiro para o inode do arquivo pelo fd

    if (inode->type != INODE_FILE) // verifica se o inode e de um arquivo regular
        return -1;                 // retorna erro se o inode nao for do tipo arquivo

    // determina o limite real de leitura: o menor valor entre o que foi pedido e o que o arquivo tem gravado
    uint32_t to_read = size < inode->size ? size : inode->size;
    uint8_t *dst     = (uint8_t *)buf; // ponteiro de escrita que avanca pelo buffer de destino
    uint32_t done    = 0;             // quantos bytes ja foram lidos com sucesso
    int      slot    = 0;            // indice do slot de bloco atual dentro do inode

    while (done < to_read && slot < MAX_BLOCKS_PER_INODE) { // continua enquanto ha bytes a ler e blocos disponiveis
        if (inode->blocks[slot] == 0) // verifica se o slot de bloco esta vazio (arquivo menor que o esperado)
            break;                    // interrompe a leitura se encontrou um slot sem bloco alocado

        // calcula quantos bytes copiar deste bloco: o menor valor entre o que falta e o tamanho do bloco
        uint32_t chunk = (to_read - done) > BLOCK_SIZE
                         ? BLOCK_SIZE
                         : (to_read - done);

        memcpy(dst, disk[inode->blocks[slot]], chunk); // copia os dados do bloco do disco para o buffer de destino

        dst  += chunk; // avanca o ponteiro de destino no buffer pela quantidade copiada
        done += chunk; // acumula o total de bytes ja lidos
        slot++;        // avanca para o proximo slot de bloco no inode
    }

    return (int)done; // retorna a quantidade total de bytes efetivamente lidos
}


// Remocao de Arquivos


// Remove um arquivo liberando todos os seus recursos: blocos de dados, inode,
// entrada no diretorio pai e file descriptors abertos que apontem para ele.
// Retorna 0 em sucesso ou -1 se o caminho nao existir.
int unlink(const char *path)
{
    char parent_path[64];    // buffer para o caminho do diretorio pai
    char name[MAX_FILENAME]; // buffer para o nome do arquivo a ser removido

    path_parent(path, parent_path, name); // divide o caminho em pai e nome do arquivo

    inode_t *parent = path_lookup(parent_path); // obtem o inode do diretorio pai
    if (parent == 0)  // verifica se o diretorio pai existe
        return -1;    // retorna erro se o pai nao foi encontrado

    int file_idx = dir_find(parent, name); // busca o arquivo pelo nome dentro do diretorio pai
    if (file_idx < 0) // verifica se o arquivo foi encontrado
        return -1;    // retorna erro se o arquivo nao existe

    inode_t *file = &inode_table[file_idx]; // obtem o ponteiro para o inode do arquivo a ser removido

    // libera todos os blocos de dados do arquivo em ordem
    for (uint32_t b = 0; b < MAX_BLOCKS_PER_INODE; b++) { // percorre todos os slots de bloco do inode
        if (file->blocks[b] != 0)                          // verifica se o slot tem um bloco alocado
            block_free(file->blocks[b]);                   // libera o bloco, zerando-o e marcando-o como livre
    }

    inode_free((uint32_t)file_idx); // libera o inode, zerando sua estrutura e marcando-o como disponivel

    dir_remove(parent, name); // remove a entrada do arquivo dentro do diretorio pai

    // invalida todos os file descriptors abertos que ainda apontem para este inode
    for (int fd = 0; fd < MAX_FD; fd++) {                               // percorre toda a tabela de fds
        if (fd_table[fd].valid && fd_table[fd].inode_idx == file_idx)  // verifica se o fd aponta para o inode removido
            fd_table[fd].valid = 0;                                     // marca o fd como invalido
    }

    return 0; // retorna 0 indicando que a remocao foi concluida com sucesso
}
