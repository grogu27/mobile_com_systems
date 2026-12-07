#include "seq_gold.h"

#define N 5
#define PERIOD ((1 << N) - 1)
//#define COUNT (PERIOD * 25)

int8_t *seq_gold(uint8_t *res){
    
    uint8_t x1, x2, x3, x4, x5;
    uint8_t y1, y2, y3, y4, y5;
    x1 = 0b0; x2 = 0b1; x3 = 0b1; x4 = 0b1; x5 = 0b0;

    y1 = 0b1; y2 = 0b0; y3 = 0b1; y4 = 0b0; y5 = 0b1;
    uint8_t new_x1;
    uint8_t new_y1;
    int k = 0;

    res = malloc(sizeof(uint8_t) * PERIOD);
    if (!res) { return NULL; }

    //printf("Период синхропоследовательности: %d\n", PERIOD);
    int count = 0;
    for (int i = 0; i < PERIOD; i++){
        res[i] = (x5 + y5) % 2; // Выходной бит Голда (сумма по модулю 2)

        new_x1 = (x5 + x2) % 2; 
        x5 = x4; x4 = x3; x3 = x2; x2 = x1; x1 = new_x1;

        new_y1 = (y5 + y4 + y3 + y2) % 2;
        y5 = y4; y4 = y3; y3 = y2; y2 = y1; y1 = new_y1;
    }
    
    return res;
}


