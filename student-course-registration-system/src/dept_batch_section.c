#include "../include/dept_batch_section.h"
#include "../include/types.h"
#include "../include/utils.h"
#include "../include/ui.h"
#include "../include/list.h"

Batch *batchHead = NULL;
Section *sectionHead = NULL;

static int match_batch_by_year(const void *node, const void *key)
{
    return ((const Batch *)node)->batchYear == *(const int *)key;
}

static int match_section_by_batch_name(const void *node, const void *key)
{
    const Section *s = (const Section *)node;
    const char **k = (const char **)key;
    return s->batchYear == atoi(k[0]) && strcmp(s->sectionName, k[1]) == 0;
}

Batch *findBatch(int year)
{
    return list_find(batchHead, match_batch_by_year, &year, offsetof(Batch, nxt));
}

Section *findSection(int year, const char *sectionName)
{
    char year_buf[16];
    snprintf(year_buf, sizeof(year_buf), "%d", year);
    const char *key[2] = { year_buf, sectionName };
    return list_find(sectionHead, match_section_by_batch_name, key, offsetof(Section, nxt));
}

int countStudentsInSection(int year, const char *sectionName)
{
    Student *s = studentHead;
    int count = 0;
    while (s)
    {
        if (s->batch == year && strcmp(s->section, sectionName) == 0)
            count++;
        s = s->nxt;
    }
    return count;
}

void loadBatches()
{
    FILE *fp = fopen("data/batches.txt", "r");
    Batch *b;
    if (!fp) return;
    while (1)
    {
        b = malloc(sizeof(Batch));
        if (!b) { fclose(fp); return; }
        if (fscanf(fp, "%d\n", &b->batchYear) != 1) { free(b); break; }
        list_append((void **)&batchHead, b, offsetof(Batch, nxt));
    }
    fclose(fp);
}

void saveBatches()
{
    FILE *fp = fopen("data/batches.txt", "w");
    Batch *t = batchHead;
    if (!fp) { printError("Unable to save batches."); return; }
    while (t) { fprintf(fp, "%d\n", t->batchYear); t = t->nxt; }
    fclose(fp);
}

void loadSections()
{
    FILE *fp = fopen("data/sections.txt", "r");
    Section *s;
    if (!fp) return;
    while (1)
    {
        s = malloc(sizeof(Section));
        if (!s) { fclose(fp); return; }
        if (fscanf(fp, "%d|%20[^|]|%d\n", &s->batchYear, s->sectionName, &s->capacity) != 3) { free(s); break; }
        list_append((void **)&sectionHead, s, offsetof(Section, nxt));
    }
    fclose(fp);
}

void saveSections()
{
    FILE *fp = fopen("data/sections.txt", "w");
    Section *t = sectionHead;
    if (!fp) { printError("Unable to save sections."); return; }
    while (t) { fprintf(fp, "%d|%s|%d\n", t->batchYear, t->sectionName, t->capacity); t = t->nxt; }
    fclose(fp);
}

void freeBatches()
{
    list_free_all((void **)&batchHead, free, offsetof(Batch, nxt));
}

void freeSections()
{
    list_free_all((void **)&sectionHead, free, offsetof(Section, nxt));
}

int hasDependentSection(int year)
{
    Section *s = sectionHead;
    while (s != NULL) { if (s->batchYear == year) return 1; s = s->nxt; }
    return 0;
}

void addBatch()
{
    int year;
    Batch *b;
    year = readIntRange("Enter Batch Year: ", 1, 3000);
    if (findBatch(year) != NULL) { printError("Batch already exists."); return; }
    b = malloc(sizeof(Batch));
    if (b == NULL) { printError("Memory allocation failed."); return; }
    b->batchYear = year;
    list_append((void **)&batchHead, b, offsetof(Batch, nxt));
    saveBatches();
    printSuccess("Batch added.");
}

void listBatches()
{
    Batch *t = batchHead;
    int count = 0;
    if (!t) { printInfo("No batches found."); return; }
    ui_card_begin("Registered Batches");
    ui_card_linef("%s%-12s %-14s%s", ui_c(C_BOLD), "Batch Year", "Sections", ui_c(C_RESET));
    ui_card_divider();
    while (t)
    {
        int secCount = 0;
        for (Section *s = sectionHead; s != NULL; s = s->nxt)
        {
            if (s->batchYear == t->batchYear)
                secCount++;
        }
        ui_card_linef("%-12d %d", t->batchYear, secCount);
        count++;
        t = t->nxt;
    }
    ui_card_divider();
    ui_card_linef("Total batches: %d", count);
    ui_card_end();
}

void deleteBatch()
{
    int year;
    Batch *t = batchHead, *p = NULL;
    year = readInt("Enter Batch Year: ");
    while (t != NULL && t->batchYear != year) { p = t; t = t->nxt; }
    if (t == NULL) { printError("Batch not found."); return; }
    if (hasDependentSection(year)) { printError("Cannot delete batch with dependent sections."); return; }
    if (!confirmYesNo("Are you sure you want to delete this batch? (Y/N): ")) return;
    if (p != NULL) p->nxt = t->nxt; else batchHead = t->nxt;
    free(t);
    saveBatches();
    printSuccess("Batch deleted.");
}

void manageBatches()
{
    int c;
    static const MenuItem batch_items[] = {
        {1, "Add Batch", NULL},
        {2, "View All Batches", NULL},
        {3, "Delete Batch", NULL},
        {0, "Back", NULL},
    };
    while (1)
    {
        ui_clear();
        ui_banner("MANAGE BATCHES", "Admin > Batches", "CSE Department", "");
        c = ui_menu_single("Batch Operations", batch_items, 4);
        if (c == 1) { addBatch(); ui_pause(); }
        else if (c == 2) { listBatches(); ui_pause(); }
        else if (c == 3) { deleteBatch(); ui_pause(); }
        else if (c == 0) return;
        else { printError("Invalid choice."); ui_pause(); }
    }
}

void addSection()
{
    char name[21];
    int year;
    Section *s;
    year = readInt("Enter Batch Year: ");
    if (findBatch(year) == NULL) { printError("Batch not found. Add batch first."); return; }
    readToken("Enter Section Name: ", name, 20);
    if (findSection(year, name) != NULL) { printError("Section already exists."); return; }
    s = malloc(sizeof(Section));
    if (s == NULL) { printError("Memory allocation failed."); return; }
    s->batchYear = year;
    strcpy(s->sectionName, name);
    s->capacity = SECTION_CAPACITY;
    list_append((void **)&sectionHead, s, offsetof(Section, nxt));
    saveSections();
    printSuccess("Section added.");
}

void listSections()
{
    Section *t = sectionHead;
    int count = 0;
    if (!t) { printInfo("No sections found."); return; }
    ui_card_begin("All Sections");
    ui_card_linef("%s%-8s %-10s %-6s %-7s %-20s %-6s%s",
                  ui_c(C_BOLD), "Batch", "Section", "Cap", "Filled", "Occupancy", "Status", ui_c(C_RESET));
    ui_card_divider();
    while (t)
    {
        int filled = countStudentsInSection(t->batchYear, t->sectionName);
        char bar[160];
        const char *st = (filled >= t->capacity) ? "FULL" : ((t->capacity - filled <= 5) ? "LOW" : "OPEN");
        ui_format_bar(bar, sizeof(bar), (float)filled, (float)t->capacity, 14);
        ui_card_linef("%-8d %-10s %-6d %-7d %s %3d%% %s",
                      t->batchYear, t->sectionName, t->capacity, filled, bar,
                      t->capacity > 0 ? (filled * 100) / t->capacity : 0,
                      ui_status_badge(st));
        count++;
        t = t->nxt;
    }
    ui_card_divider();
    ui_card_linef("Total sections: %d", count);
    ui_card_end();
}

void deleteSection()
{
    char name[21];
    int year;
    Section *t = sectionHead, *p = NULL;
    year = readInt("Enter Batch Year: ");
    readToken("Enter Section Name: ", name, 20);
    while (t != NULL && !(t->batchYear == year && strcmp(t->sectionName, name) == 0)) { p = t; t = t->nxt; }
    if (t == NULL) { printError("Section not found."); return; }
    if (countStudentsInSection(year, name) > 0) { printError("Cannot delete section with assigned students."); return; }
    if (!confirmYesNo("Are you sure you want to delete this section? (Y/N): ")) return;
    if (p != NULL) p->nxt = t->nxt; else sectionHead = t->nxt;
    free(t);
    saveSections();
    printSuccess("Section deleted.");
}

void manageSections()
{
    int c;
    static const MenuItem sec_items[] = {
        {1, "Add Section", NULL},
        {2, "View All Sections", NULL},
        {3, "Delete Section", NULL},
        {0, "Back", NULL},
    };
    while (1)
    {
        ui_clear();
        ui_banner("MANAGE SECTIONS", "Admin > Sections", "Capacity: 40/section", "");
        c = ui_menu_single("Section Operations", sec_items, 4);
        if (c == 1) { addSection(); ui_pause(); }
        else if (c == 2) { listSections(); ui_pause(); }
        else if (c == 3) { deleteSection(); ui_pause(); }
        else if (c == 0) return;
        else { printError("Invalid choice."); ui_pause(); }
    }
}
