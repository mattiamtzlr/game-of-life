#include <assert.h>
#include <locale.h>
#include <ncurses/ncurses.h>
#include <stdint.h>
#include <string.h>

#define SIZE 48

#define EMPTY "  "
#define FULL "██"

#define ALIVE 1
#define DEAD 0

void print_state(WINDOW *win, uint64_t *state);

int is_alive(uint64_t *state, int x, int y);
void set_cell(uint64_t *state, int x, int y, int val);

int update_cell(uint64_t *state, int x, int y);
void update_state(uint64_t *state);


int main(void) {
    uint64_t state[SIZE] = {0};
    state[2] = 0b1ULL << 28;
    state[3] = 0b1ULL << 27;
    state[4] = 0b111ULL << 27;

    setlocale(LC_ALL, "en_US.UTF-8");
    initscr();
    start_color();
    use_default_colors();
    init_pair(1, COLOR_GREEN, -1); /* alive cells */
    init_pair(2, COLOR_WHITE, -1); /* border cells */

    noecho();
    curs_set(0);
    nodelay(stdscr, TRUE);

    /* +2 for borders */
    int grid_w = SIZE * 2 + 2; /* *2 because of two-wide pixels */
    int grid_h = SIZE + 2;

    /* main game area should be in the center of the screen */
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    int start_y = (rows - grid_h) / 2;
    int start_x = (cols - grid_w) / 2;

    WINDOW *game_win = newwin(grid_h, grid_w, start_y, start_x);

    clear();
    /* run until key is pressed */
    while (getch() == ERR) {
        print_state(game_win, state);
        napms(100);
        update_state(state);
    }

    endwin();
}


/* ========================================= definitions ======================================== */
void print_state(WINDOW *win, uint64_t *state) {
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++)
            /* x * 2  because of two-wide pixels, +1 because of border */
            mvwprintw(win, y + 1, x * 2 + 1, is_alive(state, x, y) ? FULL : EMPTY);

    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    wattron(win, COLOR_PAIR(2) | A_BOLD);

    box(win, 0, 0);
    wattroff(win, COLOR_PAIR(2) | A_BOLD);
    wrefresh(win);
}

#define TOROIDAL(a) (((a) % SIZE) + SIZE) % SIZE
int is_alive(uint64_t *state, int x, int y) {
    x = TOROIDAL(x);
    y = TOROIDAL(y);
    return (state[y] >> (SIZE - (x + 1))) & 1;
}

void set_cell(uint64_t *state, int x, int y, int val) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);
    assert(val == DEAD || val == ALIVE);

    /* clear target bit */
    uint64_t clear_mask = ~(1ULL << (SIZE - (x + 1)));
    state[y] &= clear_mask;
    /* update bit */
    state[y] |= ((uint64_t)val << (SIZE - (x + 1)));
}

int update_cell(uint64_t *state, int x, int y) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);

    int curr_alive = is_alive(state, x, y);

    int num_live_nb = 0;
    for (int dx = -1; dx <= +1; dx++)
        for (int dy = -1; dy <= +1; dy++)
            if (dx != 0 || dy != 0) /* don't count self */
                num_live_nb += is_alive(state, x + dx, y + dy);

    if (curr_alive) {
        if ((num_live_nb < 2) || (num_live_nb > 3)) /* underpopulation & overpopulation */
            return DEAD;

    } else {
        if (num_live_nb == 3) /* reproduction */
            return ALIVE;
    }

    return curr_alive;
}

void update_state(uint64_t *state) {
    uint64_t new_state[SIZE] = { 0 };
    memcpy(new_state, state, SIZE * sizeof(uint64_t));

    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++)
            set_cell(new_state, x, y, update_cell(state, x, y));

    memcpy(state, new_state, SIZE * sizeof(uint64_t));
}
