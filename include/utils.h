#ifndef MY_DLFUNCTIONS_H
#define MY_DLFUNCTIONS_H

#include <stdint.h> /* pour le type uint64_t */

// defines
#define MAP_ANONYMOUS 0x20

#define ET_DYN 3
#define EI_NIDENT 16
#define ELFCLASS64 2
#define PT_NULL 0
#define PT_LOAD 1
#define PT_DYNAMIC 2
#define PT_INTERP 3
#define PT_NOTE 4
#define PT_SHLIB 5
#define PT_PHDR 6
#define PT_TLS 7

#define DT_NULL 0
#define DT_NEEDED 1
#define DT_PLTRELSZ 2
#define DT_PLTGOT 3
#define DT_HASH 4
#define DT_STRTAB 5
#define DT_SYMTAB 6
#define DT_RELA 7
#define DT_RELASZ 8
#define DT_RELAENT 9

#define R_X86_64_NONE 0
#define R_X86_64_64 1
#define R_X86_64_PC32 2
#define R_X86_64_GOT32 3
#define R_X86_64_PLT32 4
#define R_X86_64_COPY 5
#define R_X86_64_GLOB_DAT 6
#define R_X86_64_JUMP_SLOT 7
#define R_X86_64_RELATIVE 8
#define R_AARCH64_RELATIVE 1027
#define R_X86_64_GOTPCREL 9
#define R_X86_64_32 10
#define R_X86_64_32S 11

// Flags pour les segments
#define PF_X 1 // 001
#define PF_W 2 // 010
#define PF_R 4 // 100

// On définie les macros pour gérer l'alignement en mémoire
#define ALIGN_DOWN(x, a) ((x) & ~((a) - 1))
#define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))

// on récupère la taille de page de notre système
#define PAGE_SIZE sysconf(_SC_PAGE_SIZE)

// structs

// On définie la structure program header de ELF64 comme dans /usr/include/elf.h
typedef struct
{
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
} Elf64_Phdr;

// Définition de la strucutre de l'header d'un ELF qui se trouve dans /usr/include/elf.h
typedef struct
{
    unsigned char e_ident[EI_NIDENT]; // Magic number of elf binaries + format (bits) of elf bineries
    uint16_t e_type;                  // Type of ELF binary, we are intersted if it's a DYN type
    uint16_t e_machine;
    uint32_t e_version;
    uint64_t e_entry;
    uint64_t e_phoff; // e_phnum must be > 0 if ELF file type is DYN
    uint64_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize; // size of header
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} Elf64_Ehdr;

typedef uint64_t Elf64_Addr;
typedef int64_t Elf64_Sxword;
typedef uint64_t Elf64_Xword;

typedef struct
{
    Elf64_Sxword d_tag;
    union
    {
        Elf64_Xword d_val;
        Elf64_Addr d_ptr;
    } d_un;
} Elf64_Dyn;

typedef struct
{
    Elf64_Addr r_offset;
    Elf64_Xword r_info;
    Elf64_Sxword r_addend;
} Elf64_Rela;

// On définit notre structure pour stocker les pointeurs vers nos fonctions
typedef struct symbols_to_export
{
    const char *(*foo)();
    const char *(*bar)();
} sym_to_export;

// functions
void *my_dlopen(const char *filename);
void *my_dlsym(void *handle, const char *symbol);
void *my_dlopen_embedded(const char *self);

#endif // LIBSHARED_H
