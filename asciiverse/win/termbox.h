/*
 * Asciiverse, Windows only: the part of termbox2's API that sssnake uses,
 * on the Windows console. termbox2 (../../termbox.h) is POSIX only; the
 * Windows build compiles the game with this folder first on the include
 * path, so the game's sources and upstream's termbox.h stay as they are.
 *
 * Output is a cell buffer drawn with VT sequences on the alternate screen
 * (Windows 10 and later consoles, and ConPTY, understand them). Input
 * comes from ReadConsoleInputW, so arrows and letters arrive as key codes
 * whatever the console's mode. Names and values follow termbox2 2.x.
 */
#ifndef AV_TERMBOX_WIN_H
#define AV_TERMBOX_WIN_H

#include <stddef.h>
#include <stdint.h>

typedef uint32_t uintattr_t;

#define TB_KEY_ESC              0x1b
#define TB_KEY_ARROW_UP         (0xffff - 18)
#define TB_KEY_ARROW_DOWN       (0xffff - 19)
#define TB_KEY_ARROW_LEFT       (0xffff - 20)
#define TB_KEY_ARROW_RIGHT      (0xffff - 21)

#define TB_DEFAULT              0x0000
#define TB_BLACK                0x0001
#define TB_RED                  0x0002
#define TB_GREEN                0x0003
#define TB_YELLOW               0x0004
#define TB_BLUE                 0x0005
#define TB_MAGENTA              0x0006
#define TB_CYAN                 0x0007
#define TB_WHITE                0x0008
#define TB_BOLD                 0x01000000
#define TB_UNDERLINE            0x02000000
#define TB_REVERSE              0x04000000

#define TB_EVENT_KEY            1
#define TB_EVENT_RESIZE         2

#define TB_OK                   0
#define TB_ERR                  -1
#define TB_ERR_NO_EVENT         -6

struct tb_event {
    uint8_t type;
    uint8_t mod;
    uint16_t key;
    uint32_t ch;
    int32_t w;
    int32_t h;
    int32_t x;
    int32_t y;
};

int tb_init(void);
int tb_shutdown(void);
int tb_width(void);
int tb_height(void);
int tb_clear(void);
int tb_present(void);
int tb_hide_cursor(void);
int tb_set_cell(int x, int y, uint32_t ch, uintattr_t fg, uintattr_t bg);
int tb_print(int x, int y, uintattr_t fg, uintattr_t bg, const char *str);
int tb_peek_event(struct tb_event *event, int timeout_ms);
int tb_poll_event(struct tb_event *event);

#ifdef TB_IMPL

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

struct tb_cell_ { uint32_t ch; uintattr_t fg, bg; };

static HANDLE tb_in_, tb_out_;
static DWORD tb_in_mode_, tb_out_mode_;
static UINT tb_out_cp_;
static int tb_w_, tb_h_;
static struct tb_cell_ *tb_back_;
static char *tb_buf_;
static size_t tb_len_, tb_cap_;

static void tb_put_(const char *s, size_t n)
{
    if (tb_len_ + n > tb_cap_) {
        tb_cap_ = (tb_len_ + n) * 2 + 4096;
        tb_buf_ = realloc(tb_buf_, tb_cap_);
    }
    memcpy(tb_buf_ + tb_len_, s, n);
    tb_len_ += n;
}

static void tb_puts_(const char *s) { tb_put_(s, strlen(s)); }

static void tb_flush_(void)
{
    DWORD done;
    if (tb_len_)
        WriteFile(tb_out_, tb_buf_, (DWORD)tb_len_, &done, NULL);
    tb_len_ = 0;
}

static void tb_size_(int *w, int *h)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    *w = 80; *h = 24;
    if (GetConsoleScreenBufferInfo(tb_out_, &info)) {
        *w = info.srWindow.Right - info.srWindow.Left + 1;
        *h = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
}

static void tb_alloc_(void)
{
    free(tb_back_);
    tb_back_ = calloc((size_t)tb_w_ * tb_h_, sizeof *tb_back_);
    tb_clear();
}

int tb_init(void)
{
    tb_in_ = GetStdHandle(STD_INPUT_HANDLE);
    tb_out_ = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!GetConsoleMode(tb_in_, &tb_in_mode_) ||
        !GetConsoleMode(tb_out_, &tb_out_mode_))
        return TB_ERR;
    SetConsoleMode(tb_in_, ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS);
    SetConsoleMode(tb_out_, tb_out_mode_ | ENABLE_PROCESSED_OUTPUT |
                   ENABLE_VIRTUAL_TERMINAL_PROCESSING |
                   DISABLE_NEWLINE_AUTO_RETURN);
    tb_out_cp_ = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    tb_size_(&tb_w_, &tb_h_);
    tb_alloc_();
    tb_puts_("\x1b[?1049h\x1b[H\x1b[2J");
    tb_flush_();
    return TB_OK;
}

int tb_shutdown(void)
{
    tb_puts_("\x1b[0m\x1b[?25h\x1b[?1049l");
    tb_flush_();
    SetConsoleMode(tb_in_, tb_in_mode_);
    SetConsoleMode(tb_out_, tb_out_mode_);
    SetConsoleOutputCP(tb_out_cp_);
    free(tb_back_); tb_back_ = NULL;
    free(tb_buf_); tb_buf_ = NULL; tb_cap_ = tb_len_ = 0;
    return TB_OK;
}

int tb_width(void) { return tb_w_; }
int tb_height(void) { return tb_h_; }

int tb_clear(void)
{
    int i;
    for (i = 0; i < tb_w_ * tb_h_; i++) {
        tb_back_[i].ch = ' ';
        tb_back_[i].fg = TB_DEFAULT;
        tb_back_[i].bg = TB_DEFAULT;
    }
    return TB_OK;
}

int tb_hide_cursor(void)
{
    tb_puts_("\x1b[?25l");
    tb_flush_();
    return TB_OK;
}

int tb_set_cell(int x, int y, uint32_t ch, uintattr_t fg, uintattr_t bg)
{
    if (x < 0 || y < 0 || x >= tb_w_ || y >= tb_h_)
        return TB_ERR;
    tb_back_[y * tb_w_ + x].ch = ch ? ch : ' ';
    tb_back_[y * tb_w_ + x].fg = fg;
    tb_back_[y * tb_w_ + x].bg = bg;
    return TB_OK;
}

static uint32_t tb_utf8_next_(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    uint32_t c = *p++;
    int n = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;
    if (n)
        c &= 0x3f >> n;
    while (n-- && (*p & 0xc0) == 0x80)
        c = (c << 6) | (*p++ & 0x3f);
    *s = (const char *)p;
    return c;
}

int tb_print(int x, int y, uintattr_t fg, uintattr_t bg, const char *str)
{
    while (*str) {
        uint32_t c = tb_utf8_next_(&str);
        tb_set_cell(x++, y, c, fg, bg);
    }
    return TB_OK;
}

static void tb_sgr_(uintattr_t fg, uintattr_t bg)
{
    char s[48];
    int f = fg & 0xff, b = bg & 0xff;
    snprintf(s, sizeof s, "\x1b[0%s%s;%d;%dm",
             (fg & TB_BOLD) ? ";1" : "",
             (fg & TB_REVERSE) ? ";7" : "",
             f ? 29 + f : 39, b ? 39 + b : 49);
    tb_puts_(s);
}

static void tb_utf8_put_(uint32_t c)
{
    char s[4];
    int n;
    if (c < 0x80) { s[0] = (char)c; n = 1; }
    else if (c < 0x800) {
        s[0] = (char)(0xc0 | c >> 6); s[1] = (char)(0x80 | (c & 0x3f)); n = 2;
    } else if (c < 0x10000) {
        s[0] = (char)(0xe0 | c >> 12); s[1] = (char)(0x80 | (c >> 6 & 0x3f));
        s[2] = (char)(0x80 | (c & 0x3f)); n = 3;
    } else {
        s[0] = (char)(0xf0 | c >> 18); s[1] = (char)(0x80 | (c >> 12 & 0x3f));
        s[2] = (char)(0x80 | (c >> 6 & 0x3f)); s[3] = (char)(0x80 | (c & 0x3f));
        n = 4;
    }
    tb_put_(s, n);
}

int tb_present(void)
{
    int x, y;
    uintattr_t fg = (uintattr_t)-1, bg = (uintattr_t)-1;
    char pos[24];
    for (y = 0; y < tb_h_; y++) {
        snprintf(pos, sizeof pos, "\x1b[%d;1H", y + 1);
        tb_puts_(pos);
        for (x = 0; x < tb_w_; x++) {
            struct tb_cell_ *c = &tb_back_[y * tb_w_ + x];
            /* the last cell of the last row: writing it would scroll */
            if (y == tb_h_ - 1 && x == tb_w_ - 1)
                break;
            if (c->fg != fg || c->bg != bg) {
                fg = c->fg; bg = c->bg;
                tb_sgr_(fg, bg);
            }
            tb_utf8_put_(c->ch);
        }
    }
    tb_flush_();
    return TB_OK;
}

/* One console input record as a termbox event; 0 when it is not one. */
static int tb_translate_(const INPUT_RECORD *r, struct tb_event *ev)
{
    memset(ev, 0, sizeof *ev);
    if (r->EventType == WINDOW_BUFFER_SIZE_EVENT) {
        int w, h;
        tb_size_(&w, &h);
        if (w != tb_w_ || h != tb_h_) {
            tb_w_ = w; tb_h_ = h;
            tb_alloc_();
        }
        ev->type = TB_EVENT_RESIZE;
        ev->w = w; ev->h = h;
        return 1;
    }
    if (r->EventType != KEY_EVENT || !r->Event.KeyEvent.bKeyDown)
        return 0;
    ev->type = TB_EVENT_KEY;
    switch (r->Event.KeyEvent.wVirtualKeyCode) {
    case VK_UP:    ev->key = TB_KEY_ARROW_UP; return 1;
    case VK_DOWN:  ev->key = TB_KEY_ARROW_DOWN; return 1;
    case VK_LEFT:  ev->key = TB_KEY_ARROW_LEFT; return 1;
    case VK_RIGHT: ev->key = TB_KEY_ARROW_RIGHT; return 1;
    }
    {
        WCHAR wc = r->Event.KeyEvent.uChar.UnicodeChar;
        if (!wc)
            return 0;
        if (wc < 0x20 || wc == 0x7f)
            ev->key = wc;
        else
            ev->ch = wc;
    }
    return 1;
}

int tb_peek_event(struct tb_event *event, int timeout_ms)
{
    DWORD start = GetTickCount();
    for (;;) {
        INPUT_RECORD r;
        DWORD n, waited = GetTickCount() - start;
        DWORD left = timeout_ms < 0 ? INFINITE :
            (waited >= (DWORD)timeout_ms ? 0 : (DWORD)timeout_ms - waited);
        if (WaitForSingleObject(tb_in_, left) != WAIT_OBJECT_0)
            return TB_ERR_NO_EVENT;
        if (!ReadConsoleInputW(tb_in_, &r, 1, &n) || n == 0)
            return TB_ERR_NO_EVENT;
        if (tb_translate_(&r, event))
            return TB_OK;
    }
}

int tb_poll_event(struct tb_event *event)
{
    return tb_peek_event(event, -1);
}

#endif /* TB_IMPL */
#endif /* AV_TERMBOX_WIN_H */
