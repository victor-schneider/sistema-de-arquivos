// Cabecalho principal do sistema de arquivos TreeFS.
// Define todas as constantes de configuracao, estruturas de dados e assinaturas
// das funcoes publicas. Todo arquivo que precisar usar o sistema de arquivos
// deve incluir este cabecalho com #include "fs.h".

#pragma once        // instrui o compilador a incluir este arquivo somente uma vez durante a compilacao
#include <stdint.h> // fornece os tipos inteiros de tamanho fixo como uint8_t e uint32_t

// Numero magico que identifica um sistema de arquivos TreeFS gravado no superbloco.
// O valor 0x54524653 corresponde aos bytes ASCII de "TRFS" lidos em ordem inversa.
#define TREEFS_MAGIC         0x54524653U

// Tamanho em bytes de cada bloco de dados no disco virtual.
// Cada bloco guarda 512 bytes de conteudo de arquivo ou de entradas de diretorio.
#define BLOCK_SIZE           512

// Numero maximo de blocos no disco virtual.
// Com 256 blocos de 512 bytes cada, o disco virtual tem 256 * 512 = 128 KB no total.
#define MAX_BLOCKS           256

// Numero maximo de inodes que o sistema suporta.
// Limita a quantidade total de arquivos e diretorios que podem existir ao mesmo tempo.
#define MAX_INODES           64

// Numero maximo de blocos de dados que um unico inode pode referenciar diretamente.
// Um arquivo pode ocupar no maximo 8 * 512 = 4096 bytes.
#define MAX_BLOCKS_PER_INODE 8

// Tamanho maximo em bytes do nome de um arquivo ou diretorio.
// Inclui o caractere nulo de terminacao, entao o nome visivel pode ter ate 31 letras.
#define MAX_FILENAME         32

// Numero maximo de arquivos que podem estar abertos simultaneamente.
#define MAX_FD               16

// Valor que indica que um inode representa um diretorio.
#define INODE_DIR  0

// Valor que indica que um inode representa um arquivo regular.
#define INODE_FILE 1

// Calcula quantas entradas de diretorio cabem dentro de um bloco de 512 bytes.
// sizeof(dir_entry_t) = 4 bytes (inode_idx) + 32 bytes (name) = 36 bytes.
// Portanto 512 / 36 = 14 entradas por bloco (a divisao e inteira, o resto e descartado).
#define DIR_ENTRIES_PER_BLOCK ((uint32_t)(BLOCK_SIZE / sizeof(dir_entry_t)))

// Superbloco: guarda as informacoes globais sobre o sistema de arquivos.
// E a primeira estrutura logica do disco e e usada para identificar e configurar o TreeFS.
typedef struct {
    uint32_t magic;         // numero magico que identifica o tipo do sistema de arquivos
    uint32_t total_blocks;  // quantidade total de blocos disponiveis no disco
    uint32_t total_inodes;  // quantidade total de inodes disponiveis
    uint32_t block_size;    // tamanho em bytes de cada bloco de dados
} superblock_t;

// Inode: armazena os metadados de um arquivo ou diretorio.
// O inode nao guarda o nome do arquivo; o nome fica nas entradas de diretorio (dir_entry_t).
typedef struct {
    uint8_t  valid;                        // 1 se o inode esta alocado e em uso, 0 se esta livre
    uint8_t  type;                         // tipo do conteudo: INODE_DIR para diretorio, INODE_FILE para arquivo
    uint32_t size;                         // numero de bytes de dados efetivamente escritos no arquivo
    uint32_t links;                        // numero de entradas de diretorio que apontam para este inode
    uint32_t blocks[MAX_BLOCKS_PER_INODE]; // indices dos blocos de dados alocados; 0 significa que o slot esta vazio
} inode_t;

// Entrada de diretorio: associa um nome textual a um numero de inode.
// Um diretorio e composto por um conjunto destas entradas gravadas em seus blocos de dados.
typedef struct {
    uint32_t inode_idx;           // indice do inode ao qual este nome pertence; 0 indica que o slot esta vazio
    char     name[MAX_FILENAME];  // nome do arquivo ou diretorio representado por esta entrada
} dir_entry_t;

// Entrada da tabela de file descriptors: representa um arquivo atualmente aberto.
typedef struct {
    int inode_idx;  // indice do inode do arquivo que este fd referencia
    int valid;      // 1 se este fd esta em uso, 0 se o slot esta disponivel
} fd_entry_t;

// Assinaturas das funcoes publicas do TreeFS que o restante do kernel pode chamar.

int      fs_init(void);                              // formata o disco e cria a estrutura inicial de diretorios
inode_t *path_lookup(const char *path);              // encontra o inode correspondente a um caminho absoluto
int      ls(const char *path);                       // imprime os nomes dos itens dentro de um diretorio
int      mkdir(const char *path);                    // cria um novo diretorio no caminho indicado
int      create(const char *path);                   // cria um arquivo vazio e retorna um fd aberto
int      write(int fd, const void *buf, uint32_t size);  // escreve dados em um arquivo pelo fd
int      read(int fd, void *buf, uint32_t size);         // le dados de um arquivo pelo fd para um buffer
int      unlink(const char *path);                   // apaga um arquivo e libera todos os seus recursos

inode_t *inode_alloc(void);          // encontra e reserva o primeiro inode livre; retorna o ponteiro
void     inode_free(uint32_t idx);   // libera o inode no indice idx, tornando-o disponivel novamente
int      block_alloc(void);          // encontra e reserva o primeiro bloco livre; retorna o indice
void     block_free(uint32_t block); // libera o bloco no indice block, tornando-o disponivel novamente
