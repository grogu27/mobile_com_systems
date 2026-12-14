gcc -Wall tx/main.c tx/seq_gold.c tx/crc.c -o server -lm
gcc -Wall rx/main.c rx/seq_gold.c rx/crc.c -o client -lm
gcc -O2 -I tx -o sim_ber sim_ber.c tx/crc.c tx/seq_gold.c -lm
