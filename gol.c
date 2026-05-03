#include <assert.h>
#include <ncurses/ncurses.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SIZE 32

#define EMPTY "  "
#define FULL "[]"

#define ALIVE 1
#define DEAD 0

void print_line(uint32_t line, int length);
void print_state(uint32_t *state);

uint8_t is_alive(uint32_t *state, uint8_t x, uint8_t y);
void set_cell(uint32_t *state, uint8_t x, uint8_t y, uint8_t val);

uint8_t update_cell(uint32_t *state, uint8_t x, uint8_t y);
void update_state(uint32_t *state);


int main(void) {
    uint32_t init[SIZE] = {0};
    init[2] = 0b1 << 28;
    init[3] = 0b1 << 27;
    init[4] = 0b111 << 27;

    for (int i = 0; i < 5; i++) {
        print_state(init);
        update_state(init);
    }
}


/* ========================================= definitions ======================================== */
void print_line(uint32_t line, int length) {
    if (line == 0) {
        printf("");
        while (length-- > 0)
            printf(EMPTY);
    } else {
        print_line(line / 2, length - 1);
        printf(line % 2 == 1 ? FULL : EMPTY);
    }
}

void print_state(uint32_t *state) {
    for (int i = 0; i < SIZE; i++) {
        print_line(state[i], SIZE);
        printf("\n");
    }
}

uint8_t is_alive(uint32_t *state, uint8_t x, uint8_t y) {
    /* treat out of bounds as dead */
    if (!((0 <= x && x < SIZE) && (0 <= y && y < SIZE)))
        return 0;

    return (state[y] >> (SIZE - (x + 1))) & 1;
}

void set_cell(uint32_t *state, uint8_t x, uint8_t y, uint8_t val) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);
    assert(val == DEAD || val == ALIVE);

    /* clear target bit */
    uint32_t clear_mask = 0xffffffff ^ (1 << (SIZE - (x + 1)));
    state[y] &= clear_mask;
    /* update bit */
    state[y] |= (val << (SIZE - (x + 1)));
}

uint8_t update_cell(uint32_t *state, uint8_t x, uint8_t y) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);

    uint8_t curr_alive = is_alive(state, x, y);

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

void update_state(uint32_t *state) {
    uint32_t new_state[SIZE] = { 0 };
    memcpy(new_state, state, SIZE * sizeof(uint32_t));

    for (int x = 0; x < SIZE; x++)
        for (int y = 0; y < SIZE; y++)
            set_cell(new_state, x, y, update_cell(state, x, y));

    memcpy(state, new_state, SIZE * sizeof(uint32_t));
}
