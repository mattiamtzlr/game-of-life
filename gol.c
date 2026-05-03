#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SIZE 32
#define EMPTY "  "
#define FULL "[]"

void print_line(uint32_t line, int length);
void print_state(uint32_t *state);
uint8_t get_cell(uint32_t *state, uint8_t x, uint8_t y);
void set_cell(uint32_t *state, uint8_t x, uint8_t y, uint8_t val);
void update_cell(uint32_t *state, uint8_t x, uint8_t y);


int main(void) {
    uint32_t init[SIZE];
    for (int i = 0; i < SIZE; i++)
        init[i] = rand();

    print_state(init);

    set_cell(init, 0, 0, 1);
    set_cell(init, 4, 6, 1);
    set_cell(init, SIZE-1, 0, 0);
    set_cell(init, SIZE-1, SIZE-1, 0);

    puts("");
    print_state(init);
}


/* ========================================= definitions ======================================== */
void print_line(uint32_t line, int length) {
    if (line == 0) {
        printf("");
        while (length-- > 0)
            printf(EMPTY);
    }
    else {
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

uint8_t get_cell(uint32_t *state, uint8_t x, uint8_t y) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);
    return (state[y] >> (SIZE - (x + 1))) & 1;
}

void set_cell(uint32_t *state, uint8_t x, uint8_t y, uint8_t val) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);
    assert(val == 0 || val == 1);

    /* clear target bit */
    uint32_t clear_mask = 0xffffffff ^ (1 << (SIZE - (x + 1)));
    state[y] &= clear_mask;
    /* update bit */
    state[y] |= (val << (SIZE - (x + 1)));
}

void update_cell(uint32_t *state, uint8_t x, uint8_t y) {
    assert(0 <= x && x < SIZE);
    assert(0 <= y && y < SIZE);

    /*  TODO: */
}
