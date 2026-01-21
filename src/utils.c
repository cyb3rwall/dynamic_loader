#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#include <sys/stat.h>
#include <stdalign.h>

#include "utils.h"
/* Challenge 2*/
// Function that verify if the ELF is correct or not
int check_elf_header(const char *filename)
{
    int fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        perror("Error : can't open the file");
        return -1;
    }

    // We read the header of the ELF file
    Elf64_Ehdr header;
    ssize_t n = read(fd, &header, sizeof(header));
    if (n != sizeof(header))
    {
        printf("Erreur read of ELF header (read %zd bytes instead of %lu)\n", n, sizeof(header));
        close(fd);
        return -1;
    }

    // Check if the magic number is right
    if (header.e_ident[0] != 0x7f ||
        header.e_ident[1] != 'E' ||
        header.e_ident[2] != 'L' ||
        header.e_ident[3] != 'F')
    {
        printf("First bytes doesn't identify ELF file\n");
        close(fd);
        return -1;
    }

    // Check if the file is 64 bits class
    if (header.e_ident[4] != ELFCLASS64)
    {
        printf("Error the file isn't in 64 bits format\n");
        close(fd);
        return -1;
    }

    // Check if the file is a dynamic library
    if (header.e_type != ET_DYN)
    {
        printf("Error : the file isn't DYN type\n"); // DYN : shared library
        close(fd);
        return -1;
    }

    // Check if the adress is right
    if (header.e_ehsize != sizeof(header))
    {
        printf("ELF header size mismatch: expected %lu, found %d.\n",
               sizeof(header), header.e_ehsize);
        close(fd);
        return -1;
    }

    // Verify that the number of program headers is strictly greater than zero, 1 ph = 1 segment
    if (header.e_phnum == 0)
    {
        printf("Aucun segment trouvé dans le fichier.\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

// Challenge 3
// Function that compute the total_size of PT_LOAD segments, the number of ptload and return
// an address to the program header of the first PT_LOAD segment
Elf64_Phdr *find_pt_load_segments(const char *filename, uint64_t *total_size, uint64_t *nb_ptload)
{
#if DEBUG
    printf("Start of the function find_pt_load_segments ...\n");
#endif
    // We open the file in RDONLY mode
    int fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        printf("Open error : can not open %s", filename);
        return NULL;
    }

    // We read the main header of elf file
    Elf64_Ehdr ehdr;
    ssize_t n = read(fd, &ehdr, sizeof(ehdr));
    if (n != sizeof(ehdr))
    {
        printf("Read error of the ELF header\n");
        close(fd);
        return NULL;
    }

    // We place ourself at the beginning of the main header
    if (lseek(fd, ehdr.e_phoff, 0) < 0)
    {
        printf("Lseek error\n");
        close(fd);
        return NULL;
    }

    // We retrieve all the program headers
    // They are stored contiguously in the ELF
    // First, we allocate the necessary space to store them
    Elf64_Phdr *phdrs = malloc(ehdr.e_phnum * sizeof(Elf64_Phdr));
    if (!phdrs)
    {
        printf("Malloc error : can not allocate memory for program headers\n");
        close(fd);
        return NULL;
    }
    // Read the phdrs
    n = read(fd, phdrs, ehdr.e_phnum * sizeof(Elf64_Phdr));
    if (n != ehdr.e_phnum * sizeof(Elf64_Phdr))
    {
        printf("Read error : can not read the program headers\n");
        free(phdrs);
        close(fd);
        return NULL;
    }

    // Allocate memory to store PT_LOAD segments
    Elf64_Phdr *pt_load_segments = malloc(ehdr.e_phnum * sizeof(Elf64_Phdr));
    if (!pt_load_segments)
    {
        perror("Error malloc : can not allocate memory for PT_LOAD segments\n");
        free(phdrs);
        close(fd);
        return NULL;
    }

    // We store PT_LOAD segments into "pt_load_segments[]"
    // and count the number of PT_LOAD segments
    int count = 0;
    for (int i = 0; i < ehdr.e_phnum; i++)
    {
        if (phdrs[i].p_type == PT_LOAD)
        {
            pt_load_segments[count] = phdrs[i];
            count++;
        }
    }

    // Check if we found atleast 1 PT_LOAD segment
    if (count < 1)
    {
        printf("Loader didn't find any PT_LOAD segment\n");
        free(phdrs);
        free(pt_load_segments);
        close(fd);
        return NULL;
    }

    // Check if the segments are sort in ascending order
    for (int i = 0; i < count - 1; i++)
    {
        if (pt_load_segments[i].p_vaddr >= pt_load_segments[i + 1].p_vaddr)
        {
            printf("Erreur : incorrect order of PT_LOAD segments (segment %d et %d).\n", i, i + 1);
            free(phdrs);
            free(pt_load_segments);
            close(fd);
            return NULL;
        }
    }

    // Check that segments doesn't overlap
    for (int i = 0; i < count - 1; i++)
    {
        uint64_t end_current = pt_load_segments[i].p_vaddr + pt_load_segments[i].p_memsz;
        uint64_t start_next = pt_load_segments[i + 1].p_vaddr;
        if (end_current >= start_next)
        {
            printf("Erreur : overlap between segments PT_LOAD %d and %d.\n", i, i + 1);
            free(phdrs);
            free(pt_load_segments);
            close(fd);
            return NULL;
        }
    }

    // We compute the total length of all the PT_LOAD segments :
    uint64_t first = pt_load_segments[0].p_vaddr;
    uint64_t last = pt_load_segments[count - 1].p_vaddr + pt_load_segments[count - 1].p_memsz;
    *total_size = last - first;

#if DEBUG
    printf("Nombre de segments PT_LOAD : %d\n", count);
    printf("Taille totale en mémoire : 0x%lx (%lu octets)\n", *total_size, *total_size);
#endif
    // Free the memory
    free(phdrs);
    close(fd);
#if DEBUG
    printf("End of the function find_pt_load_segments.\n\n");
#endif
    *nb_ptload = (uint64_t)count;
    return pt_load_segments;
}

/* Challenge 4, fonction which is mapping PT_LOAD segments */
uint8_t *load_segments(int fd, Elf64_Phdr *pt_load_segments, uint64_t nb_ptload, uint64_t total_size)
{
#if DEBUG
    printf("Begin of function load_segments...\n");
#endif
    if (nb_ptload == 0)
    {
        printf("No PT_LOAD segment to map\n");
        return NULL;
    }

    // min_vaddr is our first address
    uint64_t min_vaddr = pt_load_segments[0].p_vaddr;

    // Compute the first part of base addr with mmap(0x0, ...)
    void *reserved = mmap(NULL, total_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (reserved == MAP_FAILED)
    {
        perror("Error mmap\n");
        return NULL;
    }

    // base_addr = adresse de mappage - min_vaddr
    uint64_t base_addr = (uint64_t)reserved - min_vaddr;
#if DEBUG
    printf("Base address obtenue après mmap initiale : 0x%lx\n", base_addr);
#endif

    // Load the segments 1 by 1
    for (uint64_t i = 0; i < nb_ptload; i++)
    {
        Elf64_Phdr *ph = &pt_load_segments[i];

        uint64_t seg_vaddr_aligned = ALIGN_DOWN(ph->p_vaddr, PAGE_SIZE);
        uint64_t offset_aligned = ALIGN_DOWN(ph->p_offset, PAGE_SIZE);
        uint64_t diff = ph->p_vaddr - seg_vaddr_aligned;
        uint64_t map_size = ALIGN_UP(ph->p_memsz + diff, PAGE_SIZE);

        uint64_t map_start = base_addr + seg_vaddr_aligned;

        // Temporary permissions: read-only, (fail-safe default)
        void *res = mmap((void *)map_start, map_size, PROT_READ,
                         MAP_PRIVATE | MAP_FIXED, fd, offset_aligned);

        if (res == MAP_FAILED)
        {
            perror("Error : an mmap on a PT_LOAD segment failed\n");
            return NULL;
        }
#if DEBUG
        printf("Segment %lu mappé à %p (taille = 0x%lx, offset = 0x%lx)\n",
               i, res, map_size, offset_aligned);
#endif
    }

    // Apply the protection 1 by 1
    for (uint64_t i = 0; i < nb_ptload; i++)
    {
        Elf64_Phdr *ph = &pt_load_segments[i];

        uint64_t seg_vaddr_aligned = ALIGN_DOWN(ph->p_vaddr, PAGE_SIZE);
        uint64_t diff = ph->p_vaddr - seg_vaddr_aligned;
        uint64_t map_size = ALIGN_UP(ph->p_memsz + diff, PAGE_SIZE);
        uint64_t map_start = base_addr + seg_vaddr_aligned;

        int prot = 0;
        if (ph->p_flags & PF_R)
            prot |= PROT_READ;
        if (ph->p_flags & PF_W)
            prot |= PROT_WRITE;
        if (ph->p_flags & PF_X)
            prot |= PROT_EXEC;

        if (mprotect((void *)map_start, map_size, prot) < 0)
        {
            perror("Error mprotect\n");
            return NULL;
        }

        char prot_str[4] = "---";
        if (prot & PROT_READ)
            prot_str[0] = 'R';
        if (prot & PROT_WRITE)
            prot_str[1] = 'W';
        if (prot & PROT_EXEC)
            prot_str[2] = 'X';
#if DEBUG
        printf("Protection segment %lu appliquée : adresse = 0x%lx, taille = 0x%lx, prot = %s\n",
               i, map_start, map_size, prot_str);
#endif
    }
#if DEBUG
    printf("End of function load_segments.\n\n");
#endif
    return (uint8_t *)base_addr;
}

// Challenge 5
// set the permissions to prot, of the address addr in the memory
void set_permissions(void *addr, int prot)
{
    uintptr_t page_start = (uintptr_t)addr & ~(PAGE_SIZE - 1);

    if (mprotect((void *)page_start, PAGE_SIZE, prot) < 0)
    {
        printf("mprotect (set_permissions)\n");
    }
}

// Challenge 5
// takes the base address in argument, and return the permissions
// associated to this address, used for challenge 5 (relocation)
int get_prot(uint8_t *base_addr, Elf64_Ehdr *ehdr, void *target)
{

    uintptr_t phdrs_addr = (uintptr_t)(base_addr + ehdr->e_phoff);

    if (phdrs_addr % alignof(Elf64_Phdr) != 0)
    {
        printf("Error : phdrs badly aligned phds (needed : %zu) !\n", alignof(Elf64_Phdr));
        exit(EXIT_FAILURE);
    }

    Elf64_Phdr *phdrs = (Elf64_Phdr *)phdrs_addr;

    uintptr_t addr = (uintptr_t)target;

    // iterates on program headers
    for (int i = 0; i < ehdr->e_phnum; i++)
    {
        // if it's not a PT_LOAD
        Elf64_Phdr *ph = &phdrs[i];
        if (ph->p_type != PT_LOAD)
            continue;

        uintptr_t start = (uintptr_t)(base_addr + ph->p_vaddr);
        uintptr_t end = start + ph->p_memsz;

        // if it's the program header we are intersted in
        if (addr >= start && addr < end)
        {
            // takes and return the protections
            int prot = 0;
            if (ph->p_flags & PF_R)
                prot |= PROT_READ;
            if (ph->p_flags & PF_W)
                prot |= PROT_WRITE;
            if (ph->p_flags & PF_X)
                prot |= PROT_EXEC;
            return prot;
        }
    }

    printf("Adresse %p introuvable dans les segments PT_LOAD\n", target);
    return -1;
}

/* Challenge 5 */
void perform_reloc(uint8_t *base_addr, Elf64_Ehdr *ehdr)
{
#if DEBUG
    printf("Start of dynamic relocation ...\n");
#endif
    // We retrieve the pointer to the program headers using base_addr,
    // which have been mapped.
    uintptr_t phds_addr = (uintptr_t)(base_addr + ehdr->e_phoff);
    if (phds_addr % alignof(Elf64_Phdr) != 0)
    {
        printf("Erreur : phdrs mal alignés !\n");
        exit(EXIT_FAILURE);
    }
    Elf64_Phdr *phds = (Elf64_Phdr *)phds_addr;

    Elf64_Dyn *seg_dyn = NULL;
    size_t seg_dyn_size = 0;

    // We iterate through the segments and look for the one of type PT_DYNAMIC
    for (int i = 0; i < ehdr->e_phnum; i++)
    {
        if (phds[i].p_type == PT_DYNAMIC)
        {
            // We take its address and its size
            uintptr_t seg_dyn_addr = (uintptr_t)(base_addr + phds[i].p_offset);
            if (seg_dyn_addr % alignof(Elf64_Dyn) != 0)
            {
                printf("Erreur : seg_dyn mal aligné !\n");
                exit(EXIT_FAILURE);
            }
            seg_dyn = (Elf64_Dyn *)seg_dyn_addr;
            seg_dyn_size = phds[i].p_filesz;
            break;
        }
    }
    // Here we have the starting address of the PT_DYNAMIC section
    if (!seg_dyn)
    {
        printf("Error : no PT_DYNAMIC segment found\n");
        return;
    }

    /* "Loop over all entries:
            Check that its relocation type is R_X86_64_RELATIVE (or R_AARCH64_RELATIVE).
            Get the address to be relocated."
    */

    // We search for the address of the first segment to relocate and its size
    Elf64_Rela *reloc_dyn = NULL;
    size_t reloc_dyn_size = 0;
    // We iterate through all segments of type PT_DYNAMIC
    size_t dyn_count = seg_dyn_size / sizeof(Elf64_Dyn);
    for (size_t i = 0; i < dyn_count; i++)
    {
        Elf64_Dyn *dyn = &seg_dyn[i];

        if (dyn->d_tag == DT_RELA)
        {
            uintptr_t reloc_dyn_addr = (uintptr_t)(base_addr + dyn->d_un.d_ptr);
            if (reloc_dyn_addr % alignof(Elf64_Rela) != 0)
            {
                printf("Erreur : reloc_dyn mal aligné !\n");
                exit(EXIT_FAILURE);
            }
            reloc_dyn = (Elf64_Rela *)reloc_dyn_addr;
        }
        else if (dyn->d_tag == DT_RELASZ)
        {
            reloc_dyn_size = dyn->d_un.d_val;
        }
    }

    if (!reloc_dyn || reloc_dyn_size == 0)
    {
        printf(".rela.dyn section not found\n");
        return;
    }

    // we check if there is an entry to relocate
    if (reloc_dyn == NULL || reloc_dyn_size == 0)
    {
        printf("No .rela.dyn to manage\n");
        return;
    }

    // We compute the number of entries to relocate
    size_t entry_count = reloc_dyn_size / sizeof(Elf64_Rela);

    // We loop through all the entries in order to relocate them
    for (size_t i = 0; i < entry_count; i++)
    {
        // rela is the current entry that we want to relocate
        Elf64_Rela *rela = &reloc_dyn[i];

        // We retrieve the lower 32 bits which correspond
        // to the bits that define the type in rela->r_info
        uint32_t type = (uint32_t)(rela->r_info & 0xffffffff);

        if ((type != R_X86_64_RELATIVE) && (type != R_AARCH64_RELATIVE))
        {
            printf("Architecture is not compatible\n");
            exit(EXIT_FAILURE);
        }
        // Here rela is of type R_X86_64_RELATIVE or R_AARCH64_RELATIVE
        // we calculate the new address where we will relocate
        uint8_t *reloc_addr = base_addr + rela->r_offset;
        uint64_t new_value = (uint64_t)(base_addr + rela->r_addend);

        // we retrieve the protections from the original ELF file
        int prot = get_prot(base_addr, ehdr, (void *)reloc_addr);

        // We distinguish between 2 cases
        int was_protected = 0;

        // the case where we don't only have write permission, we grant it temporarily
        if (!(prot & PROT_WRITE))
        {
            // then we have write + read permission
            set_permissions((void *)reloc_addr, PROT_READ | PROT_WRITE);
            was_protected = 1;
        }

        // calculating the new address
        uintptr_t reloc_addr_aligned = (uintptr_t)reloc_addr;
        if (reloc_addr_aligned % alignof(uint64_t) != 0)
        {
            printf("Erreur : reloc_addr mal aligné !\n");
            exit(EXIT_FAILURE);
        }
        *(uint64_t *)reloc_addr_aligned = new_value;

        // if we temporarily changed the protection to write
        // we restore the permissions to what they were.
        if (was_protected)
        {
            set_permissions((void *)reloc_addr, prot);
        }
    }
#if DEBUG
    printf("End of dynamic relocation.\n\n");
#endif
}

/* Task 6 */
/* */
void *my_dlsym(void *handle, const char *symbol)
{
    sym_to_export *ste = (sym_to_export *)handle;

    if (strcmp(symbol, "foo_exported") == 0)
        return ste->foo;

    if (strcmp(symbol, "bar_exported") == 0)
        return ste->bar;

    return NULL;
}

void *my_dlopen(const char *filename)
{
    if (check_elf_header(filename) < 0)
    {
        printf("The file %s didn't pass check elf header function\n", filename);
        exit(EXIT_FAILURE);
    }
    uint64_t total_size, nb_ptload;
    Elf64_Phdr *pt_load_segments = find_pt_load_segments(filename, &total_size, &nb_ptload);
    if (!pt_load_segments)
        return NULL;

    int fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        printf("Error open\n");
        free(pt_load_segments);
        return NULL;
    }

    Elf64_Ehdr ehdr;
    if (read(fd, &ehdr, sizeof(ehdr)) != sizeof(ehdr))
    {
        perror("read");
        free(pt_load_segments);
        close(fd);
        return NULL;
    }

    uint8_t *base_addr = load_segments(fd, pt_load_segments, nb_ptload, total_size);
    free(pt_load_segments);
    close(fd);

    if (!base_addr)
        return NULL;

    perform_reloc(base_addr, &ehdr);

    return (void *)(base_addr + ehdr.e_entry);
}

/* Bonus 2 */

#define XOR_KEY 0x26

// Fonction pour lire l'en-tête ELF depuis un descripteur de fichier
int get_elf_header(int fd, Elf64_Ehdr *hdr)
{
    if (lseek(fd, 0, SEEK_SET) < 0)
        return -1;
    if (read(fd, hdr, sizeof(Elf64_Ehdr)) != sizeof(Elf64_Ehdr))
        return -1;
    return 0;
}

// Fonction pour localiser le début de la lib concaténée
off_t get_embedded_offset(int fd) // todo
{
    Elf64_Ehdr hdr;
    if (get_elf_header(fd, &hdr) < 0)
    {
        perror("get_elf_header");
        return -1;
    }
    return hdr.e_shoff + hdr.e_shentsize * hdr.e_shnum;
}

// Extraction + déchiffrement de la lib embarquée
uint8_t *extract_embedded_library(const char *filename, size_t *size_out)
{
    int fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        perror("open");
        return NULL;
    }

    struct stat st;
    if (fstat(fd, &st) < 0)
    {
        perror("fstat");
        close(fd);
        return NULL;
    }

    off_t offset = get_embedded_offset(fd);
    if (offset < 0 || offset >= st.st_size)
    {
        printf("Offset invalide: %ld\n", offset);
        close(fd);
        return NULL;
    }

    size_t enc_size = st.st_size - offset;
    uint8_t *buffer = malloc(enc_size);
    if (!buffer)
    {
        perror("malloc");
        close(fd);
        return NULL;
    }

    if (lseek(fd, offset, SEEK_SET) < 0)
    {
        perror("lseek");
        free(buffer);
        close(fd);
        return NULL;
    }

    if (read(fd, buffer, enc_size) != (ssize_t)enc_size)
    {
        perror("read");
        free(buffer);
        close(fd);
        return NULL;
    }

    // on xor avec la clé
    for (size_t i = 0; i < enc_size; i++)
    {
        buffer[i] ^= XOR_KEY;
    }

    close(fd);
    *size_out = enc_size;
    return buffer;
}

// Bonus 2
// This function is a weak alternativ for mem_copy to avoid warning
void my_memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *destination = dst;
    const unsigned char *s = src;
    for (size_t i = 0; i < n; i++)
    {
        destination[i] = s[i];
    }
}

// Bonus 2
/* same as challenge 3 function, but compatible with Bonus 2*/
Elf64_Phdr *find_pt_load_segments_embedded(uint8_t *base_addr, Elf64_Ehdr *ehdr_out, uint64_t *total_size, uint64_t *nb_ptload)
{
#if DEBUG
    printf("Start of the function find_pt_load_segments_embedded ...\n");
#endif

    Elf64_Ehdr ehdr;
    my_memcpy(&ehdr, base_addr, sizeof(Elf64_Ehdr));
    if (ehdr.e_phoff + ehdr.e_phnum * sizeof(Elf64_Phdr) > 0x1000000)
    {
        return NULL;
    }

    // On récupère les program headers directement depuis la mémoire
    uintptr_t phdrs_addr = (uintptr_t)(base_addr + ehdr.e_phoff);
    if (phdrs_addr % alignof(Elf64_Phdr) != 0)
    {
        return NULL;
    }

    Elf64_Phdr *phdrs = (Elf64_Phdr *)phdrs_addr;

    Elf64_Phdr *pt_load_segments = malloc(ehdr.e_phnum * sizeof(Elf64_Phdr));
    if (!pt_load_segments)
    {
        return NULL;
    }

    int count = 0;
    for (int i = 0; i < ehdr.e_phnum; i++)
    {
        if (phdrs[i].p_type == PT_LOAD)
        {
            pt_load_segments[count++] = phdrs[i];
        }
    }

    if (count < 1)
    {
        free(pt_load_segments);
        return NULL;
    }

    for (int i = 0; i < count - 1; i++)
    {
        if (pt_load_segments[i].p_vaddr >= pt_load_segments[i + 1].p_vaddr)
        {
            free(pt_load_segments);
            return NULL;
        }
    }

    for (int i = 0; i < count - 1; i++)
    {
        uint64_t end = pt_load_segments[i].p_vaddr + pt_load_segments[i].p_memsz;
        uint64_t next = pt_load_segments[i + 1].p_vaddr;
        if (end >= next)
        {
            free(pt_load_segments);
            return NULL;
        }
    }

    uint64_t first = pt_load_segments[0].p_vaddr;
    uint64_t last = pt_load_segments[count - 1].p_vaddr + pt_load_segments[count - 1].p_memsz;
    *total_size = last - first;
    *nb_ptload = (uint64_t)count;

    if (ehdr_out)
    {
        my_memcpy(ehdr_out, &ehdr, sizeof(Elf64_Ehdr));
    }

#if DEBUG
    printf("Nombre de segments PT_LOAD : %d\n", count);
    printf("Taille totale en mémoire : 0x%lx (%lu octets)\n", *total_size, *total_size);
    printf("End of the function find_pt_load_segments_embedded.\n\n");
#endif

    return pt_load_segments;
}

uint8_t *load_segments_embedded(uint8_t *lib_data, Elf64_Phdr *pt_load_segments, uint64_t nb_ptload, uint64_t total_size)
{
#if DEBUG
    printf("Begin of function load_segments_embedded...\n");
#endif
    if (nb_ptload == 0)
    {
        printf("No PT_LOAD segment to map\n");
        return NULL;
    }

    uint64_t min_vaddr = pt_load_segments[0].p_vaddr;

    void *reserved = mmap(NULL, total_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (reserved == MAP_FAILED)
    {
        return NULL;
    }

    uint64_t base_addr = (uint64_t)reserved - min_vaddr;
#if DEBUG
    printf("base address : 0x%lx\n", base_addr);
#endif

    for (uint64_t i = 0; i < nb_ptload; i++)
    {
        Elf64_Phdr *ph = &pt_load_segments[i];

        uint64_t seg_vaddr_aligned = ALIGN_DOWN(ph->p_vaddr, PAGE_SIZE);
        uint64_t diff = ph->p_vaddr - seg_vaddr_aligned;
        uint64_t map_size = ALIGN_UP(ph->p_memsz + diff, PAGE_SIZE);

        uint64_t map_start = base_addr + seg_vaddr_aligned;

        void *target = (void *)map_start;
        if (mmap(target, map_size, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_FIXED | MAP_ANONYMOUS, -1, 0) == MAP_FAILED)
        {
            return NULL;
        }

        my_memcpy((void *)(base_addr + ph->p_vaddr), lib_data + ph->p_offset, ph->p_filesz);
#if DEBUG
        printf("Segment %lu copié en mémoire à %p (taille = 0x%lx, offset = 0x%lx)\n",
               i, (void *)(base_addr + ph->p_vaddr), ph->p_filesz, ph->p_offset);
#endif
    }

    for (uint64_t i = 0; i < nb_ptload; i++)
    {
        Elf64_Phdr *ph = &pt_load_segments[i];

        uint64_t seg_vaddr_aligned = ALIGN_DOWN(ph->p_vaddr, PAGE_SIZE);
        uint64_t diff = ph->p_vaddr - seg_vaddr_aligned;
        uint64_t map_size = ALIGN_UP(ph->p_memsz + diff, PAGE_SIZE);
        uint64_t map_start = base_addr + seg_vaddr_aligned;

        int prot = 0;
        if (ph->p_flags & PF_R)
            prot |= PROT_READ;
        if (ph->p_flags & PF_W)
            prot |= PROT_WRITE;
        if (ph->p_flags & PF_X)
            prot |= PROT_EXEC;

        if (mprotect((void *)map_start, map_size, prot) < 0)
        {
            return NULL;
        }

        char prot_str[4] = "---";
        if (prot & PROT_READ)
            prot_str[0] = 'R';
        if (prot & PROT_WRITE)
            prot_str[1] = 'W';
        if (prot & PROT_EXEC)
            prot_str[2] = 'X';
#if DEBUG
        printf("Protection segment %lu appliquée : adresse = 0x%lx, taille = 0x%lx, prot = %s\n",
               i, map_start, map_size, prot_str);
#endif
    }
#if DEBUG
    printf("End of function load_segments_embedded.\n\n");
#endif
    return (uint8_t *)base_addr;
}

void perform_reloc_embedded(uint8_t *base_addr, Elf64_Ehdr *ehdr, Elf64_Addr base_vaddr)
{
#if DEBUG
    printf("Start of embedded dynamic relocation ...\n");
#endif
    uintptr_t phds_addr = (uintptr_t)(base_addr + ehdr->e_phoff);
    if (phds_addr % alignof(Elf64_Phdr) != 0)
    {
        printf("Error : wrongly aligned phds\n");
        exit(EXIT_FAILURE);
    }
    Elf64_Phdr *phds = (Elf64_Phdr *)phds_addr;

    Elf64_Dyn *seg_dyn = NULL;
    size_t seg_dyn_size = 0;

    for (int i = 0; i < ehdr->e_phnum; i++)
    {
        if (phds[i].p_type == PT_DYNAMIC)
        {
            uintptr_t seg_dyn_addr = (uintptr_t)(base_addr + (phds[i].p_vaddr - base_vaddr));
            if (seg_dyn_addr % alignof(Elf64_Dyn) != 0)
            {
                printf("Error : wrongly aligned seg_dyn\n");
                exit(EXIT_FAILURE);
            }
            seg_dyn = (Elf64_Dyn *)seg_dyn_addr;
            seg_dyn_size = phds[i].p_filesz;
            break;
        }
    }

    if (!seg_dyn)
    {
        printf("Error : no PT_DYNAMIC segment found\n");
        return;
    }

    Elf64_Rela *reloc_dyn = NULL;
    size_t reloc_dyn_size = 0;
    size_t dyn_count = seg_dyn_size / sizeof(Elf64_Dyn);
    for (size_t i = 0; i < dyn_count; i++)
    {
        Elf64_Dyn *dyn = &seg_dyn[i];
#if DEBUG
        printf("Dynamic entry %lu: tag = 0x%lx, val = 0x%lx\n", i, dyn->d_tag, dyn->d_un.d_val);
#endif

        if (dyn->d_tag == DT_RELA)
        {
            uintptr_t reloc_dyn_addr = (uintptr_t)(base_addr + dyn->d_un.d_ptr);
            if (reloc_dyn_addr % alignof(Elf64_Rela) != 0)
            {
                printf("Error : wrongly aligned reloc_dyn\n");
                exit(EXIT_FAILURE);
            }
            reloc_dyn = (Elf64_Rela *)reloc_dyn_addr;
        }
        else if (dyn->d_tag == DT_RELASZ)
        {
            reloc_dyn_size = dyn->d_un.d_val;
        }
    }

    if (!reloc_dyn || reloc_dyn_size == 0)
    {
        printf(".rela.dyn section not found\n");
        return;
    }

    size_t entry_count = reloc_dyn_size / sizeof(Elf64_Rela);
    for (size_t i = 0; i < entry_count; i++)
    {
        Elf64_Rela *rela = &reloc_dyn[i];
        uint32_t type = (uint32_t)(rela->r_info & 0xffffffff);

        if ((type != R_X86_64_RELATIVE) && (type != R_AARCH64_RELATIVE))
        {
            printf("Unsupported relocation type: %u\n", type);
            exit(EXIT_FAILURE);
        }

        uint8_t *reloc_addr = base_addr + rela->r_offset;
        uint64_t new_value = (uint64_t)(base_addr + rela->r_addend);

        uintptr_t reloc_addr_aligned = (uintptr_t)reloc_addr;
        if (reloc_addr_aligned % alignof(uint64_t) != 0)
        {
            printf("Error : wrongly aligned reloc_addr\n");
            exit(EXIT_FAILURE);
        }

        // Give temporarily the rights to write
        void *page_start = (void *)ALIGN_DOWN(reloc_addr_aligned, PAGE_SIZE);
        if (mprotect(page_start, PAGE_SIZE, PROT_READ | PROT_WRITE) < 0)
        {
            perror("mprotect before relocation");
            exit(EXIT_FAILURE);
        }

        *(uint64_t *)reloc_addr_aligned = new_value;

        // Restore the protections
        if (mprotect(page_start, PAGE_SIZE, PROT_READ | PROT_EXEC) < 0)
        {
            perror("mprotect after relocation");
            exit(EXIT_FAILURE);
        }
    }

#if DEBUG
    printf("End of embedded dynamic relocation.\n\n");
#endif
}

// Bonus 2, version of my dl_open which is using the library appended
void *my_dlopen_embedded(const char *self)
{
#if DEBUG
    printf("start of function my_dlopen_embedded ...");
#endif
    size_t lib_size;
    uint8_t *decrypted_lib = extract_embedded_library(self, &lib_size);
    if (!decrypted_lib)
    {
        printf("Can not extract embedded library\n");
        return NULL;
    }

    Elf64_Ehdr ehdr;
    uint64_t total_size, nb_ptload;
    Elf64_Phdr *pt_load_segments = find_pt_load_segments_embedded(decrypted_lib, &ehdr, &total_size, &nb_ptload);
    if (!pt_load_segments)
    {
        printf("Error : find_pt_load_segments_embedded return\n");
        free(decrypted_lib);
        return NULL;
    }

    uint8_t *base_addr = load_segments_embedded(decrypted_lib, pt_load_segments, nb_ptload, total_size);
    if (!base_addr)
    {
        free(decrypted_lib);
        free(pt_load_segments);
        return NULL;
    }
    Elf64_Addr base_vaddr = (Elf64_Addr)-1;
    for (size_t i = 0; i < nb_ptload; ++i)
    {
        if (pt_load_segments[i].p_vaddr < base_vaddr)
        {
            base_vaddr = pt_load_segments[i].p_vaddr;
        }
    }

    perform_reloc_embedded(base_addr, &ehdr, base_vaddr);

    free(decrypted_lib);
    free(pt_load_segments);

#if DEBUG
    printf("End of function my_dlopen_embedded.\n");
#endif
    return (void *)(base_addr + ehdr.e_entry);
}
