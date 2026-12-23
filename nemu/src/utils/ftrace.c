
#include <common.h>
#include <ftrace.h>
#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Elf32_Sym *symtab = NULL;
static char *strtab = NULL;
static int nr_symbols = 0;
static size_t strtab_size = 0;
static int call_depth = 0;


// Initialize FTRACE by parsing the ELF file
void init_ftrace(const char *elf_file) {

    if (elf_file == NULL) {
        return;
    }

    // 1. Open ELF file
    FILE *fp = fopen(elf_file, "rb");

    Assert(fp != NULL,
           "Cannot open ELF file: %s", elf_file);

    // 2. Read ELF header
    Elf32_Ehdr ehdr;

    Assert(fread(&ehdr, sizeof(ehdr), 1, fp) == 1,
           "Cannot read ELF header");

    Assert(memcmp(ehdr.e_ident, ELFMAG, SELFMAG) == 0,
           "Invalid ELF file");

    Assert(ehdr.e_ident[EI_CLASS] == ELFCLASS32,
           "Expected ELF32 file");

    Assert(ehdr.e_ident[EI_DATA] == ELFDATA2LSB,
           "Expected little-endian ELF file");

    Assert(ehdr.e_machine == EM_RISCV,
           "Expected RISC-V ELF file");

    Assert(ehdr.e_shnum > 0 &&
           ehdr.e_shentsize == sizeof(Elf32_Shdr),
           "Invalid section header table");

    // 3. Read section header table
    Elf32_Shdr *shdrs =
        malloc(ehdr.e_shnum * sizeof(Elf32_Shdr));

    Assert(shdrs != NULL,
           "Cannot allocate section headers");

    Assert(fseek(fp, ehdr.e_shoff, SEEK_SET) == 0,
           "Cannot seek to section headers");

    Assert(fread(shdrs, sizeof(Elf32_Shdr),
                 ehdr.e_shnum, fp) == ehdr.e_shnum,
           "Cannot read section headers");

    // 4. Locate symbol table section header
    Elf32_Shdr *symtab_hdr = NULL;

    for (int i = 0; i < ehdr.e_shnum; i++) {
        if (shdrs[i].sh_type == SHT_SYMTAB) {
            symtab_hdr = &shdrs[i];
            break;
        }
    }

    Assert(symtab_hdr != NULL,
           "Symbol table not found");

    Assert(symtab_hdr->sh_entsize == sizeof(Elf32_Sym) &&
           symtab_hdr->sh_size % sizeof(Elf32_Sym) == 0,
           "Invalid symbol table entry size");

    // 5. Read symbol table
    nr_symbols =
        symtab_hdr->sh_size / sizeof(Elf32_Sym);

    symtab = malloc(symtab_hdr->sh_size);

    Assert(symtab != NULL,
           "Cannot allocate symbol table");

    Assert(fseek(fp, symtab_hdr->sh_offset, SEEK_SET) == 0,
           "Cannot seek to symbol table");

    Assert(fread(symtab, sizeof(Elf32_Sym),
                 nr_symbols, fp) == nr_symbols,
           "Cannot read symbol table");

    // 6. Locate associated string table
    Assert(symtab_hdr->sh_link < ehdr.e_shnum,
           "Invalid string table index");

    Elf32_Shdr *strtab_hdr =
        &shdrs[symtab_hdr->sh_link];

    Assert(strtab_hdr->sh_type == SHT_STRTAB,
           "Invalid string table");

    // 7. Read string table
    strtab_size = strtab_hdr->sh_size;

    strtab = malloc(strtab_size);

    Assert(strtab != NULL,
           "Cannot allocate string table");

    Assert(fseek(fp, strtab_hdr->sh_offset, SEEK_SET) == 0,
           "Cannot seek to string table");

    Assert(fread(strtab, 1, strtab_size, fp) == strtab_size,
           "Cannot read string table");

    Assert(strtab_size > 0 &&
           strtab[strtab_size - 1] == '\0',
           "Invalid string table contents");

    // 8. Print function symbols for verification
    printf("\n========== Function Symbols ==========\n");

    for (int i = 0; i < nr_symbols; i++) {

        if (ELF32_ST_TYPE(symtab[i].st_info) == STT_FUNC &&
            symtab[i].st_shndx != SHN_UNDEF &&
            symtab[i].st_name < strtab_size) {

            printf("Name: %-20s Address: 0x%08x Size: %u\n",
                   strtab + symtab[i].st_name,
                   symtab[i].st_value,
                   symtab[i].st_size);
        }
    }

    printf("======================================\n\n");

    // 9. Release temporary resources
    free(shdrs);
    fclose(fp);
}


// Resolve an instruction address into a function name
static const char *find_function(vaddr_t addr) {

    for (int i = 0; i < nr_symbols; i++) {

        if (ELF32_ST_TYPE(symtab[i].st_info) != STT_FUNC ||
            symtab[i].st_shndx == SHN_UNDEF ||
            symtab[i].st_name >= strtab_size) {
            continue;
        }

        vaddr_t start = symtab[i].st_value;
        uint32_t size = symtab[i].st_size;

        if (addr == start ||
            (addr > start && addr - start < size)) {

            return strtab + symtab[i].st_name;
        }
    }

    return "unknown";
}


// Record a function call
void ftrace_call(vaddr_t pc, vaddr_t target) {

    if (symtab == NULL || strtab == NULL) {
        return;
    }

    const char *name = find_function(target);

    printf(FMT_WORD ": ", pc);

    for (int i = 0; i < call_depth; i++) {
        printf("  ");
    }

    printf("call [%s@" FMT_WORD "]\n", name, target);

    call_depth++;
}


// Record a function return
void ftrace_ret(vaddr_t pc) {

    if (symtab == NULL || strtab == NULL) {
        return;
    }

    if (call_depth > 0) {
        call_depth--;
    }

    const char *name = find_function(pc);

    printf(FMT_WORD ": ", pc);

    for (int i = 0; i < call_depth; i++) {
        printf("  ");
    }

    printf("ret  [%s]\n", name);
}

