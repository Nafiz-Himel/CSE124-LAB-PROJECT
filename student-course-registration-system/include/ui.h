#ifndef UI_H
#define UI_H

#include <stddef.h>
#include <stdio.h>

#define UI_WIDTH 80
#define UI_INNER_WIDTH 76

/* ---------- ANSI Color Codes ---------- */
#define C_RESET   "\033[0m"
#define C_BOLD    "\033[1m"
#define C_DIM     "\033[2m"
#define C_RED     "\033[91m"
#define C_GREEN   "\033[92m"
#define C_YELLOW  "\033[93m"
#define C_BLUE    "\033[94m"
#define C_MAGENTA "\033[95m"
#define C_CYAN    "\033[96m"
#define C_WHITE   "\033[97m"
#define C_GRAY    "\033[90m"
#define C_BG_RED    "\033[41m"
#define C_BG_GREEN  "\033[42m"
#define C_BG_YELLOW "\033[43m"
#define C_BG_BLUE   "\033[44m"
#define C_BG_CYAN   "\033[46m"

/* ---------- Lifecycle & Capabilities ---------- */
void ui_init(void);
int  ui_is_tty(void);
int  ui_is_utf8(void);
void ui_clear(void);
void ui_pause(void);

/* ---------- Color & Width Helpers ---------- */
const char *ui_c(const char *ansi_code);
int         ui_visible_len(const char *s);
const char *ui_status_badge(const char *status);
void        ui_format_bar(char *out, size_t out_size, float current, float max, int width);

/* ---------- Headers, Banners & Cards ---------- */
void ui_banner(const char *title, const char *subtitle,
               const char *right_top, const char *right_bottom);
void ui_card_begin(const char *title);
void ui_card_line(const char *text);
void ui_card_linef(const char *fmt, ...);
void ui_card_kv(const char *key, const char *val);
void ui_card_kv_badge(const char *key, const char *val);
void ui_card_divider(void);
void ui_card_end(void);

/* ---------- Visual Progress Meters ---------- */
void ui_print_meter_line(const char *label, float current, float max,
                         int bar_width, const char *suffix, const char *warn_text);

/* ---------- Status Toasts / Callouts ---------- */
void ui_success(const char *fmt, ...);
void ui_error(const char *fmt, ...);
void ui_info(const char *fmt, ...);
void ui_warning(const char *fmt, ...);

/* ---------- Menus ---------- */
typedef struct {
    int         key;
    const char *label;
    void (*action)(void);
} MenuItem;

int ui_menu_single(const char *title, const MenuItem *items, int count);
int ui_menu_compact_pair(const char *title, const MenuItem *items, int count);
int ui_menu_grid(const char *left_title, const MenuItem *left_items, int left_count, int left_split_after,
                 const char *right_title, const MenuItem *right_items, int right_count, int right_split_after);

/* ---------- Prompts & Confirmation ---------- */
void ui_prompt(const char *prompt);
int  ui_confirm(const char *prompt);

#endif
