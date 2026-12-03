#include "../include/ui.h"
#include "../include/utils.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#define ISATTY(fd) _isatty(fd)
#define FILENO(fp) _fileno(fp)
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#define ISATTY(fd) isatty(fd)
#define FILENO(fp) fileno(fp)
#endif

static int g_ui_initialized = 0;
static int g_ui_tty_out = 0;
static int g_ui_tty_in = 0;
static int g_ui_color = 0;
static int g_ui_utf8 = 0;

typedef struct {
    const char *tl, *tr, *bl, *br, *h, *v;
    const char *stl, *str, *sbl, *sbr, *sh, *sv;
    const char *lt, *rt, *tt, *bt, *x;
    const char *bar_full, *bar_empty, *dot;
} BoxGlyphs;

static BoxGlyphs ui_glyphs(void)
{
    if (g_ui_utf8)
    {
        BoxGlyphs g = {
            "\xE2\x95\x94", "\xE2\x95\x97", "\xE2\x95\x9A", "\xE2\x95\x9D", "\xE2\x95\x90", "\xE2\x95\x91",
            "\xE2\x94\x8C", "\xE2\x94\x90", "\xE2\x94\x94", "\xE2\x94\x98", "\xE2\x94\x80", "\xE2\x94\x82",
            "\xE2\x94\x9C", "\xE2\x94\xA4", "\xE2\x94\xAC", "\xE2\x94\xB4", "\xE2\x94\xBC",
            "\xE2\x96\x88", "\xE2\x96\x91", "\xC2\xB7"
        };
        return g;
    }
    else
    {
        BoxGlyphs g = {
            "+", "+", "+", "+", "=", "|",
            "+", "+", "+", "+", "-", "|",
            "+", "+", "+", "+", "+",
            "#", "-", "|"
        };
        return g;
    }
}

void ui_init(void)
{
    if (g_ui_initialized)
        return;
    g_ui_initialized = 1;
    g_ui_tty_out = ISATTY(FILENO(stdout));
    g_ui_tty_in = ISATTY(FILENO(stdin));

#ifdef _WIN32
    if (g_ui_tty_out)
    {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        SetConsoleOutputCP(65001);
        SetConsoleCP(65001);
        if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &mode))
        {
            if (SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
                g_ui_color = 1;
        }
        g_ui_utf8 = 1;
    }
#else
    if (g_ui_tty_out)
    {
        const char *term = getenv("TERM");
        g_ui_color = (term != NULL && strcmp(term, "dumb") != 0);
        g_ui_utf8 = 1;
    }
#endif
}

static void ensure_init(void)
{
    if (!g_ui_initialized)
        ui_init();
}

int ui_is_tty(void)
{
    ensure_init();
    return g_ui_tty_out && g_ui_tty_in;
}

int ui_is_utf8(void)
{
    ensure_init();
    return g_ui_utf8;
}

const char *ui_c(const char *ansi_code)
{
    ensure_init();
    return g_ui_color ? ansi_code : "";
}

void ui_clear(void)
{
    ensure_init();
    if (!g_ui_tty_out)
        return;
    if (g_ui_color)
        printf("\033[2J\033[H");
    else
    {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }
}

void ui_pause(void)
{
    ensure_init();
    if (!g_ui_tty_in)
        return;
    printf("\n  %sPress Enter to continue...%s", ui_c(C_DIM), ui_c(C_RESET));
    fflush(stdout);
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

int ui_visible_len(const char *s)
{
    int count = 0;
    size_t i = 0;
    if (!s)
        return 0;
    while (s[i] != '\0')
    {
        unsigned char ch = (unsigned char)s[i];
        if (ch == '\033' && s[i + 1] == '[')
        {
            i += 2;
            while (s[i] != '\0' && !((s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= 'a' && s[i] <= 'z')))
                i++;
            if (s[i] != '\0')
                i++;
            continue;
        }
        if ((ch & 0xC0) != 0x80)
            count++;
        i++;
    }
    return count;
}

static void print_repeat(const char *s, int n)
{
    for (int i = 0; i < n; i++)
        fputs(s, stdout);
}

static void print_spaces(int n)
{
    for (int i = 0; i < n; i++)
        putchar(' ');
}

/* Print up to `max_vis` visible characters from `s` (preserving ANSI sequences),
   then reset color if any ANSI sequence was present, and return visible chars printed. */
static int print_clipped_ansi(const char *s, int max_vis)
{
    int vis = 0;
    int saw_ansi = 0;
    size_t i = 0;
    if (!s)
        return 0;
    while (s[i] != '\0')
    {
        unsigned char ch = (unsigned char)s[i];
        if (ch == '\033' && s[i + 1] == '[')
        {
            saw_ansi = 1;
            putchar(s[i++]);
            putchar(s[i++]);
            while (s[i] != '\0' && !((s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= 'a' && s[i] <= 'z')))
                putchar(s[i++]);
            if (s[i] != '\0')
                putchar(s[i++]);
            continue;
        }
        /* Compute full UTF-8 char byte length */
        int char_bytes = 1;
        if ((ch & 0xE0) == 0xC0) char_bytes = 2;
        else if ((ch & 0xF0) == 0xE0) char_bytes = 3;
        else if ((ch & 0xF8) == 0xF0) char_bytes = 4;

        if (vis + 1 > max_vis)
            break;
        for (int b = 0; b < char_bytes && s[i] != '\0'; b++)
            putchar(s[i++]);
        vis++;
    }
    if (saw_ansi)
        fputs(ui_c(C_RESET), stdout);
    return vis;
}

void ui_banner(const char *title, const char *subtitle,
               const char *right_top, const char *right_bottom)
{
    ensure_init();
    BoxGlyphs g = ui_glyphs();
    const char *rt = right_top ? right_top : "";
    const char *rb = right_bottom ? right_bottom : "";
    const char *t = title ? title : "";
    const char *sub = subtitle ? subtitle : "";

    printf("%s%s", ui_c(C_BOLD C_CYAN), g.tl);
    print_repeat(g.h, UI_WIDTH - 2);
    printf("%s%s\n", g.tr, ui_c(C_RESET));

    /* Top content row: 76 visible chars */
    {
        int rt_len = ui_visible_len(rt);
        int left_budget = UI_INNER_WIDTH - (rt_len > 0 ? rt_len + 1 : 0);
        printf("%s%s%s ", ui_c(C_BOLD C_CYAN), g.v, ui_c(C_RESET));
        printf("%s", ui_c(C_BOLD C_WHITE));
        int printed = print_clipped_ansi(t, left_budget > 0 ? left_budget : 0);
        printf("%s", ui_c(C_RESET));
        int gap = UI_INNER_WIDTH - printed - rt_len;
        if (gap > 0)
            print_spaces(gap);
        if (rt_len > 0)
            printf("%s%s%s", ui_c(C_BOLD C_YELLOW), rt, ui_c(C_RESET));
        printf(" %s%s%s\n", ui_c(C_BOLD C_CYAN), g.v, ui_c(C_RESET));
    }

    /* Subtitle row if either subtitle or right_bottom is non-empty */
    if (sub[0] != '\0' || rb[0] != '\0')
    {
        int rb_len = ui_visible_len(rb);
        int left_budget = UI_INNER_WIDTH - (rb_len > 0 ? rb_len + 1 : 0);
        printf("%s%s%s ", ui_c(C_BOLD C_CYAN), g.v, ui_c(C_RESET));
        printf("%s", ui_c(C_GRAY));
        int printed = print_clipped_ansi(sub, left_budget > 0 ? left_budget : 0);
        printf("%s", ui_c(C_RESET));
        int gap = UI_INNER_WIDTH - printed - rb_len;
        if (gap > 0)
            print_spaces(gap);
        if (rb_len > 0)
            printf("%s%s%s", ui_c(C_GRAY), rb, ui_c(C_RESET));
        printf(" %s%s%s\n", ui_c(C_BOLD C_CYAN), g.v, ui_c(C_RESET));
    }

    printf("%s%s", ui_c(C_BOLD C_CYAN), g.bl);
    print_repeat(g.h, UI_WIDTH - 2);
    printf("%s%s\n", g.br, ui_c(C_RESET));
}

void ui_card_begin(const char *title)
{
    ensure_init();
    BoxGlyphs g = ui_glyphs();
    if (title == NULL || title[0] == '\0')
    {
        printf("%s%s", ui_c(C_CYAN), g.stl);
        print_repeat(g.sh, UI_WIDTH - 2);
        printf("%s%s\n", g.str, ui_c(C_RESET));
        return;
    }

    int max_t = UI_WIDTH - 6;

    printf("%s%s%s%s ", ui_c(C_CYAN), g.stl, g.sh, ui_c(C_RESET));
    printf("%s", ui_c(C_BOLD C_YELLOW));
    int printed = print_clipped_ansi(title, max_t);
    printf("%s ", ui_c(C_RESET));
    int tail = (UI_WIDTH - 2) - 1 - (printed + 2);
    if (tail < 1)
        tail = 1;
    printf("%s", ui_c(C_CYAN));
    print_repeat(g.sh, tail);
    printf("%s%s\n", g.str, ui_c(C_RESET));
}

void ui_card_line(const char *text)
{
    ensure_init();
    BoxGlyphs g = ui_glyphs();
    printf("%s%s%s ", ui_c(C_CYAN), g.sv, ui_c(C_RESET));
    int vis = print_clipped_ansi(text ? text : "", UI_INNER_WIDTH);
    if (vis < UI_INNER_WIDTH)
        print_spaces(UI_INNER_WIDTH - vis);
    printf(" %s%s%s\n", ui_c(C_CYAN), g.sv, ui_c(C_RESET));
}

void ui_card_linef(const char *fmt, ...)
{
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    ui_card_line(buf);
}

void ui_card_kv(const char *key, const char *val)
{
    ui_card_linef("%s%-20s%s : %s",
                  ui_c(C_GRAY), key ? key : "", ui_c(C_RESET),
                  (val && val[0] != '\0') ? val : "-");
}

void ui_card_kv_badge(const char *key, const char *val)
{
    ui_card_linef("%s%-20s%s : %s",
                  ui_c(C_GRAY), key ? key : "", ui_c(C_RESET),
                  ui_status_badge(val));
}

void ui_card_divider(void)
{
    ensure_init();
    BoxGlyphs g = ui_glyphs();
    printf("%s%s", ui_c(C_CYAN), g.lt);
    print_repeat(g.sh, UI_WIDTH - 2);
    printf("%s%s\n", g.rt, ui_c(C_RESET));
}

void ui_card_end(void)
{
    ensure_init();
    BoxGlyphs g = ui_glyphs();
    printf("%s%s", ui_c(C_CYAN), g.sbl);
    print_repeat(g.sh, UI_WIDTH - 2);
    printf("%s%s\n", g.sbr, ui_c(C_RESET));
}

const char *ui_status_badge(const char *status)
{
    ensure_init();
    static char bufs[4][64];
    static int idx = 0;
    char *out = bufs[idx];
    idx = (idx + 1) % 4;

    const char *s = (status && status[0] != '\0') ? status : "-";
    const char *color = C_GRAY;
    if (equalsIgnoreCase(s, "REGISTERED") || equalsIgnoreCase(s, "APPROVED") ||
        equalsIgnoreCase(s, "PAID") || equalsIgnoreCase(s, "PASS") ||
        equalsIgnoreCase(s, "OPEN") || equalsIgnoreCase(s, "YES") ||
        equalsIgnoreCase(s, "ACCEPTED") || equalsIgnoreCase(s, "CLEARED"))
    {
        color = C_BOLD C_GREEN;
    }
    else if (equalsIgnoreCase(s, "WAITING") || equalsIgnoreCase(s, "PENDING") ||
             equalsIgnoreCase(s, "SUGGESTED") || equalsIgnoreCase(s, "ALT_OFFERED") ||
             equalsIgnoreCase(s, "PARTIAL") || equalsIgnoreCase(s, "LOW"))
    {
        color = C_BOLD C_YELLOW;
    }
    else if (equalsIgnoreCase(s, "REJECTED") || equalsIgnoreCase(s, "FAILED") ||
             equalsIgnoreCase(s, "DROPPED") || equalsIgnoreCase(s, "FULL") ||
             equalsIgnoreCase(s, "NO") || equalsIgnoreCase(s, "NOT CLEARED") ||
             equalsIgnoreCase(s, "UNPAID"))
    {
        color = C_BOLD C_RED;
    }
    else if (equalsIgnoreCase(s, "COMPLETED") || equalsIgnoreCase(s, "PROMOTED"))
    {
        color = C_BOLD C_CYAN;
    }

    snprintf(out, 64, "%s%s%s", ui_c(color), s, ui_c(C_RESET));
    return out;
}

void ui_format_bar(char *out, size_t out_size, float current, float max, int width)
{
    ensure_init();
    BoxGlyphs g = ui_glyphs();
    float ratio = (max > 0.0f) ? (current / max) : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    int filled = (int)(ratio * width + 0.5f);
    if (filled > width) filled = width;

    const char *fill_color = C_CYAN;
    if (ratio >= 0.95f) fill_color = C_RED;
    else if (ratio >= 0.75f) fill_color = C_YELLOW;

    size_t pos = 0;
    pos += (size_t)snprintf(out + pos, out_size - pos, "[%s", ui_c(fill_color));
    for (int i = 0; i < filled && pos + 8 < out_size; i++)
        pos += (size_t)snprintf(out + pos, out_size - pos, "%s", g.bar_full);
    pos += (size_t)snprintf(out + pos, out_size - pos, "%s%s", ui_c(C_RESET), ui_c(C_GRAY));
    for (int i = filled; i < width && pos + 8 < out_size; i++)
        pos += (size_t)snprintf(out + pos, out_size - pos, "%s", g.bar_empty);
    snprintf(out + pos, out_size - pos, "%s]", ui_c(C_RESET));
}

void ui_print_meter_line(const char *label, float current, float max,
                         int bar_width, const char *suffix, const char *warn_text)
{
    char bar[256];
    ui_format_bar(bar, sizeof(bar), current, max, bar_width);
    printf("  %s%s%s %s %s%.1f / %.1f %s%s",
           ui_c(C_GRAY), label ? label : "", ui_c(C_RESET),
           bar,
           ui_c(C_BOLD C_WHITE), current, max,
           suffix ? suffix : "", ui_c(C_RESET));
    if (warn_text && warn_text[0] != '\0')
    {
        printf("   %s WARN %s %s%s%s",
               ui_c(C_BG_YELLOW C_BOLD C_WHITE), ui_c(C_RESET),
               ui_c(C_YELLOW), warn_text, ui_c(C_RESET));
    }
    putchar('\n');
}

/* ---------- Status Toasts ---------- */
void ui_success(const char *fmt, ...)
{
    ensure_init();
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    printf("  %s  OK  %s %s%s%s\n",
           ui_c(C_BG_GREEN C_BOLD C_WHITE), ui_c(C_RESET),
           ui_c(C_GREEN), buf, ui_c(C_RESET));
}

void ui_error(const char *fmt, ...)
{
    ensure_init();
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    printf("  %s ERR  %s %s%s%s\n",
           ui_c(C_BG_RED C_BOLD C_WHITE), ui_c(C_RESET),
           ui_c(C_RED), buf, ui_c(C_RESET));
}

void ui_info(const char *fmt, ...)
{
    ensure_init();
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    printf("  %s INFO %s %s\n",
           ui_c(C_BG_BLUE C_BOLD C_WHITE), ui_c(C_RESET),
           buf);
}

void ui_warning(const char *fmt, ...)
{
    ensure_init();
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    printf("  %s WARN %s %s%s%s\n",
           ui_c(C_BG_YELLOW C_BOLD C_WHITE), ui_c(C_RESET),
           ui_c(C_YELLOW), buf, ui_c(C_RESET));
}

/* ---------- Menu Choice Input ---------- */
static int read_menu_choice(void)
{
    int choice;
    int res;
    ui_prompt("Select option: ");
    res = scanf("%d", &choice);
    if (res == EOF)
        return 0;
    clearInputBuffer();
    if (res != 1)
        return -1;
    return choice;
}

static void format_menu_cell(char *out, size_t out_size, const MenuItem *item, int label_width)
{
    const char *kcolor = (item->key == 0) ? C_BOLD C_RED : C_BOLD C_GREEN;
    char lbl[64];
    snprintf(lbl, sizeof(lbl), "%s", item->label ? item->label : "");
    if ((int)strlen(lbl) > label_width)
    {
        if (label_width >= 3)
        {
            lbl[label_width - 2] = '.';
            lbl[label_width - 1] = '.';
        }
        lbl[label_width] = '\0';
    }
    snprintf(out, out_size, "%s[%2d]%s > %-*s",
             ui_c(kcolor), item->key, ui_c(C_RESET),
             label_width, lbl);
}

int ui_menu_single(const char *title, const MenuItem *items, int count)
{
    ui_card_begin(title);
    for (int i = 0; i < count; i++)
    {
        if (items[i].key == 0 && i > 0)
            ui_card_divider();
        char cell[128];
        format_menu_cell(cell, sizeof(cell), &items[i], 66);
        ui_card_linef("  %s", cell);
    }
    ui_card_end();
    return read_menu_choice();
}

int ui_menu_compact_pair(const char *title, const MenuItem *items, int count)
{
    ui_card_begin(title);
    for (int i = 0; i < count; i += 2)
    {
        char left[128], right[128];
        format_menu_cell(left, sizeof(left), &items[i], 28);
        if (i + 1 < count)
        {
            format_menu_cell(right, sizeof(right), &items[i + 1], 28);
            ui_card_linef("  %s  %s", left, right);
        }
        else
        {
            ui_card_linef("  %s", left);
        }
    }
    ui_card_end();
    return read_menu_choice();
}

static void print_grid_cell(const MenuItem *item, int cell_width)
{
    if (item == NULL)
    {
        print_spaces(cell_width);
        return;
    }
    const char *kcolor = (item->key == 0) ? C_BOLD C_RED : C_BOLD C_GREEN;
    int label_w = cell_width - 7; /* ' ' + "[xx]" (4) + ' ' + ' ' */
    if (label_w < 1) label_w = 1;
    char lbl[64];
    snprintf(lbl, sizeof(lbl), "%s", item->label ? item->label : "");
    if ((int)strlen(lbl) > label_w)
    {
        if (label_w >= 3)
        {
            lbl[label_w - 2] = '.';
            lbl[label_w - 1] = '.';
        }
        lbl[label_w] = '\0';
    }
    printf(" %s[%2d]%s %-*s ", ui_c(kcolor), item->key, ui_c(C_RESET), label_w, lbl);
}

int ui_menu_grid(const char *left_title, const MenuItem *left_items, int left_count, int left_split_after,
                 const char *right_title, const MenuItem *right_items, int right_count, int right_split_after)
{
    ensure_init();
    BoxGlyphs g = ui_glyphs();
    /* 1 (sv) + 38 + 1 (sv) + 39 + 1 (sv) = 80 */
    const int LW = 38;
    const int RW = 39;

    /* Grid top border */
    {
        const char *lt = left_title ? left_title : "";
        const char *rt = right_title ? right_title : "";
        int l_tlen = ui_visible_len(lt);
        int r_tlen = ui_visible_len(rt);
        int l_dash = LW - 1 - (l_tlen + 2);
        int r_dash = RW - 1 - (r_tlen + 2);
        if (l_dash < 1) l_dash = 1;
        if (r_dash < 1) r_dash = 1;

        printf("%s%s%s%s ", ui_c(C_CYAN), g.stl, g.sh, ui_c(C_RESET));
        printf("%s%s%s ", ui_c(C_BOLD C_YELLOW), lt, ui_c(C_RESET));
        printf("%s", ui_c(C_CYAN));
        print_repeat(g.sh, l_dash);
        printf("%s%s%s ", g.tt, g.sh, ui_c(C_RESET));
        printf("%s%s%s ", ui_c(C_BOLD C_YELLOW), rt, ui_c(C_RESET));
        printf("%s", ui_c(C_CYAN));
        print_repeat(g.sh, r_dash);
        printf("%s%s\n", g.str, ui_c(C_RESET));
    }

    int rows = (left_count > right_count) ? left_count : right_count;
    for (int r = 0; r < rows; r++)
    {
        if ((left_split_after > 0 && r == left_split_after) ||
            (right_split_after > 0 && r == right_split_after))
        {
            printf("%s%s", ui_c(C_CYAN), g.lt);
            print_repeat(g.sh, LW);
            printf("%s", g.x);
            print_repeat(g.sh, RW);
            printf("%s%s\n", g.rt, ui_c(C_RESET));
        }

        printf("%s%s%s", ui_c(C_CYAN), g.sv, ui_c(C_RESET));
        print_grid_cell((r < left_count) ? &left_items[r] : NULL, LW);
        printf("%s%s%s", ui_c(C_CYAN), g.sv, ui_c(C_RESET));
        print_grid_cell((r < right_count) ? &right_items[r] : NULL, RW);
        printf("%s%s%s\n", ui_c(C_CYAN), g.sv, ui_c(C_RESET));
    }

    /* Grid bottom border */
    printf("%s%s", ui_c(C_CYAN), g.sbl);
    print_repeat(g.sh, LW);
    printf("%s", g.bt);
    print_repeat(g.sh, RW);
    printf("%s%s\n", g.sbr, ui_c(C_RESET));

    return read_menu_choice();
}

void ui_prompt(const char *prompt)
{
    ensure_init();
    const char *p = prompt ? prompt : "";
    while (*p == '\n' || *p == '\r' || *p == ' ')
        p++;
    printf("  %s>%s %s%s%s",
           ui_c(C_BOLD C_YELLOW), ui_c(C_RESET),
           ui_c(C_BOLD), p, ui_c(C_RESET));
    fflush(stdout);
}

int ui_confirm(const char *prompt)
{
    ensure_init();
    char c;
    while (1)
    {
        printf("  %s[Y/N]%s %s ", ui_c(C_BOLD C_YELLOW), ui_c(C_RESET), prompt ? prompt : "");
        fflush(stdout);
        int res = scanf(" %c", &c);
        if (res == EOF)
            return 0;
        clearInputBuffer();
        if (res == 1)
        {
            if (c == 'Y' || c == 'y') return 1;
            if (c == 'N' || c == 'n') return 0;
        }
        ui_error("Please enter Y or N.");
    }
}
