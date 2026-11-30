#include <stdio.h>
#include <inttypes.h>
#include <stdlib.h>
#include <math.h>

#define N 5
#define PERIOD ((1 << N) - 1)
#define COUNT (PERIOD * 25)

struct checker{
    int first_pr;
    int second_pr;
    int third_pr;
};

int check_mseq(uint8_t *seq, int len, struct checker *ch){
    //1
    printf("Period: %d\n", len);
    int count_zeros = 0;
    int count_ones = 0;
    for(int i = 0; i < len; i++){
        if (seq[i] == 0b0) count_zeros++;
        if (seq[i] == 0b1) count_ones++;
    }
    int res = abs(count_ones - count_zeros);
    if (res == 1 || res == 0)
        ch->first_pr = 1;
    else
        ch->first_pr = 0;   
    printf("Количество единиц: %d\tКоличество нулей: %d\n", count_ones, count_zeros);
    //2
    int cycles[16] = {0};
    int current_len = 1;
    for (int i = 0; i < len; i++){
        int next_id = (i + 1) % len;
        if(seq[i] == seq[next_id])
            current_len++;
        else{
            cycles[current_len-1]++;
            current_len = 1;

        }
    }   
    int count_series = cycles[0] + cycles[1] + cycles[2] + cycles[3] + cycles[4] + cycles[5] + cycles[6] + cycles[7] + cycles[8] + cycles[9]; 
    printf("Количество циклов: %d\n", count_series);
    if(count_series == 0)
        ch->second_pr = 0;
    if ((cycles[0] > ((count_series / 2) - 2)) && (cycles[0] < ((count_series / 2) + 2 ))  && (cycles[1] > ((count_series / 4) - 2)) && (cycles[1] < ((count_series / 4) + 2 )) && (cycles[2] > ((count_series / 8) - 2) && (cycles[2] < ((count_series / 8) + 2)))  && (cycles[3] > ((count_series / 16) - 2) && (cycles[3] < ((count_series / 16) + 2)))  && (cycles[4] > ((count_series / 32) - 2) && (cycles[4] < ((count_series / 32) + 2)))            ){
         ch->second_pr = 1;
    }
    else
        ch->second_pr = 0;
    
    printf("Количество циклов с длинной 1: %d\nКоличество циклов с длинной 2: %d\nКоличество циклов с длинной 3: %d\nКоличество циклов с длинной 4: %d\nКоличество циклов с длинной 5: %d\n",cycles[0], cycles[1], cycles[2], cycles[3], cycles[4] );
    //if (cycles[N - 1] != 1) ch->second_pr = 0;

    //3
    int idx2;
    int is_good_corr = 1; 
    double ideal_val = -1.0 / len; // Идеальное значение для M-последовательности

    for (int shift = 0; shift < len; shift++) { 
        double sum = 0;
        for (int i = 0; i < len; i++) {
            idx2 = (i + shift) % len;
            double a = seq[i] == 0 ? 1.0 : -1.0;
            double b = seq[idx2] == 0 ? 1.0 : -1.0;
            sum += a * b;
        }
        double corr = sum / (double)len; //  Значение для текущего сдвига
        printf("Сдвиг %d: %lf\n", shift, corr); 
        
        if (fabs(corr - ideal_val) >= 0.3 && shift != 0) {
            is_good_corr = 0;
             
        }
    }

    if (is_good_corr) {
        ch->third_pr = 1;
    } else {
        ch->third_pr = 0;
    }
}



int main(){
    
    uint8_t x1, x2, x3, x4, x5;
    uint8_t y1, y2, y3, y4, y5;
    x1 = 0b0; x2 = 0b1; x3 = 0b1; x4 = 0b1; x5 = 0b0;

    y1 = 0b1; y2 = 0b0; y3 = 0b1; y4 = 0b0; y5 = 0b1;
    uint8_t new_x1;
    uint8_t new_y1;
    int true_period = 0;
    int k = 0;

    uint8_t *res = malloc(sizeof(uint8_t) * COUNT);
    if (!res) { perror("malloc"); return 1; }
    printf("x: %d %d %d %d %d\n", x1, x2, x3, x4, x5);
    printf("y: %d %d %d %d %d\n", y1, y2, y3, y4, y5);
    //printf("Период синхропоследовательности: %d\n", PERIOD);
    int count = 0;
    for (int i = 0; i < COUNT; i++){
        res[i] = (x5 + y5) % 2; // Выходной бит Голда (сумма по модулю 2)

        new_x1 = (x5 + x2) % 2; 
        x5 = x4; x4 = x3; x3 = x2; x2 = x1; x1 = new_x1;

        new_y1 = (y5 + y4 + y3 + y2) % 2;
        y5 = y4; y4 = y3; y3 = y2; y2 = y1; y1 = new_y1;

        if (x1==0&&x2==1&&x3==1&&x4==1&&x5==0)
            printf("x period at step %d\n", i+1);
        if (y1==1&&y2==0&&y3==1&&y4==0&&y5==1)
            printf("y period at step %d\n", i+1);
        if (x1==0 && x2==1 && x3==1 && x4==1 && x5==0 &&
            y1==1 && y2==0 && y3==1 && y4==0 && y5==1) {
            count++;
            printf("%d) Registers returned to initial state at step %d\n", count, i + 1);
            if (k == 0) { true_period = i + 1; k = 1; }
    }
    }
    
    int cnt = 1;
    for (size_t i = 0; i < COUNT; i++)
    {
        printf("%b", res[i]);
        if(cnt == PERIOD){
            printf("\n");
            cnt = 0;
        }
            
        cnt++;
    }
    printf("\n");

    ////--------------------
    printf("======================checker===============\n");
    struct checker ch;

    check_mseq(res, true_period, &ch );

    if(ch.first_pr == 1 && ch.second_pr == 1 && ch.third_pr == 1){
        printf("Последовательность соответсвует свойствам: 1: %d\t 2: %d\t 3: %d\n", ch.first_pr, ch.second_pr, ch.third_pr);
    }
    else{
        printf("Последовательность не соответсвует свойствам: 1: %d\t 2: %d\t 3: %d\n", ch.first_pr, ch.second_pr, ch.third_pr);

    }
    free(res);
    return 0;
}


