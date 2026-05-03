#include <assert.h>
#include <locale.h>
#include <ncurses/ncurses.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/random.h>
#include <string.h>
#include <argp.h>

#define SIZE 48

#define EMPTY "  "
#define FULL "██"

#define ALIVE 1
#define DEAD 0

void print_state(WINDOW *win, uint64_t *state, int toroidal);

int is_alive(uint64_t *state, int x, int y, int toroidal);
void set_cell(uint64_t *state, int x, int y, int val);

int update_cell(uint64_t *state, int x, int y, int toroidal);
void update_state(uint64_t *state, int toroidal);


/* ========================================= arguments ========================================== */
static char doc[] = "Game of Life";
static struct argp_option options[] = {
    { "delay",    'd', "MS", 0, "Frame delay in milliseconds" },
    { "random",   'r', 0,    0, "Enable random start state" },
    { "toroidal", 't', 0,    0, "Enable toroidal geometry" },
    { 0 } /* sentinel */
};

struct arguments {
    int delay;
    int random;
    int toroidal;
};

static error_t parse_opt(int key, char *arg, struct argp_state *state) {
    struct arguments *args = state->input;

    switch (key) {
        case 'd': args->delay    = atoi(arg); break;
        case 'r': args->random   = 1;         break;
        case 't': args->toroidal = 1;         break;

        case ARGP_KEY_ARG: argp_usage(state); break;
        default: return ARGP_ERR_UNKNOWN;
    }

    return 0;
}

static struct argp argp = { options, parse_opt, 0, doc };


/* ============================================ main ============================================ */
int main(int argc, char **argv) {
    struct arguments args = { .delay = 100 }; /* defaults */
    argp_parse(&argp, argc, argv, 0, 0, &args);

    uint64_t state[SIZE] = {0};
    if (args.random) {
        getrandom(state, SIZE * sizeof(uint64_t), 0);

    } else {
        state[2] = 0b1ULL << 28;
        state[3] = 0b1ULL << 27;
        state[4] = 0b111ULL << 27;
    }

    setlocale(LC_ALL, "en_US.UTF-8");
    initscr();
    start_color();
    use_default_colors();
    init_pair(1, COLOR_GREEN, -1); /* alive cells */
    init_pair(2, COLOR_WHITE, -1); /* border cells */

    noecho();
    curs_set(0);
    nodelay(stdscr, TRUE);
    keypad(stdscr, TRUE);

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
    mvprintw(start_y + grid_h, start_x + 1, " to decrease frame delay    to increase frame delay");

    int delay = args.delay;
    int ch;
    while ((ch = getch()) == ERR || ch == KEY_UP || ch == KEY_DOWN) {
        switch (ch) {
            case KEY_UP:   delay = delay + 10 > 1000 ? 1000 : delay + 10; break;
            case KEY_DOWN: delay = delay - 10 < 0    ? 0    : delay - 10; break;
            default:       break;
        }

        print_state(game_win, state, args.toroidal);
        napms(delay);
        update_state(state, args.toroidal);
        mvprintw(start_y - 1, start_x, "Current frame delay: %4d", delay);
    }

    endwin();
}


/* ========================================= definitions ======================================== */
void print_state(WINDOW *win, uint64_t *state, int toroidal) {
    wattron(win, COLOR_PAIR(1) | A_BOLD);
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++)
            /* x * 2  because of two-wide pixels, +1 because of border */
            mvwprintw(win, y + 1, x * 2 + 1, is_alive(state, x, y, toroidal) ? FULL : EMPTY);

    wattroff(win, COLOR_PAIR(1) | A_BOLD);
    wattron(win, COLOR_PAIR(2) | A_BOLD);

    box(win, 0, 0);
    wattroff(win, COLOR_PAIR(2) | A_BOLD);
    wrefresh(win);
}

#define TOROIDAL(a) (((a) % SIZE) + SIZE) % SIZE
int is_alive(uint64_t *state, int x, int y, int toroidal) {
    if (toroidal) {
        x = TOROIDAL(x);
        y = TOROIDAL(y);
    }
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

int update_cell(uint64_t *state, int x, int y, int toroidal) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);

    int curr_alive = is_alive(state, x, y, toroidal);

    int num_live_nb = 0;
    for (int dx = -1; dx <= +1; dx++)
        for (int dy = -1; dy <= +1; dy++)
            if (dx != 0 || dy != 0) /* don't count self */
                num_live_nb += is_alive(state, x + dx, y + dy, toroidal);

    if (curr_alive) {
        if ((num_live_nb < 2) || (num_live_nb > 3)) /* underpopulation & overpopulation */
            return DEAD;

    } else {
        if (num_live_nb == 3) /* reproduction */
            return ALIVE;
    }

    return curr_alive;
}

void update_state(uint64_t *state, int toroidal) {
    uint64_t new_state[SIZE] = { 0 };
    memcpy(new_state, state, SIZE * sizeof(uint64_t));

    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++)
            set_cell(new_state, x, y, update_cell(state, x, y, toroidal));

    memcpy(state, new_state, SIZE * sizeof(uint64_t));
}
