#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <stdlib.h>
#include "seq_gold.h"
#define PORT_CL 7777
#define IP "255.255.255.255"
#include "crc.h"
#define CRC_LEN 7
#define MAX_BUF 65536
uint8_t* demodulate_bits(const float *signal, int num_bits, int N, float P);


int main(){

    int fd_sock;
    struct sockaddr_in cl, serv;
    ssize_t bytes_from_serv;
    socklen_t len_serv = sizeof(serv);
    uint8_t recv_buff[255];
    uint8_t recv_buff_with_noise[MAX_BUF];

    if((fd_sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
        perror("socket");
        exit(EXIT_FAILURE);
    }
    
    memset(&serv, 0, sizeof(struct sockaddr_in));
    memset(&cl, 0, sizeof(struct sockaddr_in));
    cl.sin_family = AF_INET;
    cl.sin_port = htons(PORT_CL);

    if(inet_pton(AF_INET, IP, &cl.sin_addr) != 1){
        perror("inet_pton");
        exit(EXIT_FAILURE);
    }

    if(bind(fd_sock, (struct sockaddr*)&cl, sizeof(cl)) < 0){
        perror("bind");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in tmp_cl;
    socklen_t len_tmp_cl = sizeof(tmp_cl);
    getsockname(fd_sock, (struct sockaddr*)&tmp_cl, &len_tmp_cl);

    char buff_cl_in[INET_ADDRSTRLEN];
    if(inet_ntop(AF_INET, &tmp_cl.sin_addr, buff_cl_in, INET_ADDRSTRLEN) == NULL){
        perror("inet_ntop");
        exit(EXIT_FAILURE);
    }
    printf("Client have endpoint: %s:%d\n", buff_cl_in, ntohs(tmp_cl.sin_port));

    memset(recv_buff, 0, sizeof(recv_buff));
    bytes_from_serv = recvfrom(fd_sock, recv_buff, sizeof(recv_buff), 0, (struct sockaddr*)&serv, &len_serv);
        
    if(bytes_from_serv < 0){
        perror("recvfrom");
        exit(EXIT_FAILURE);
     }

    printf("Client recv message from server: %s\nRecv bytes: %ld\n", recv_buff, bytes_from_serv);
    // packet = [seq:31][name:N][crc:7], всего 31+N+7 байт
    int data_len = bytes_from_serv - PERIOD_GOLD - CRC_LEN;
    printf("Data len: %d\n", data_len);
    const uint8_t *name = recv_buff + PERIOD_GOLD;
    const char *crc_recv = (const char*)(recv_buff + PERIOD_GOLD + data_len);
    printf("Client recv broadcast message: ");
    for(int i = 0; i < PERIOD_GOLD; i++){
        printf("%d", recv_buff[i]);
    }
    printf(" ");
    for(int i = 0; i < data_len; i++){
        printf("%c", name[i]);
    }
    printf(" %s\n", crc_recv);

    if(check_crc(name, data_len + CRC_LEN))
        fprintf(stderr, "CRC mismatch\n");
    else
        printf("CRC match\n");


   // Прием пакета с сигналом + шум
    memset(recv_buff_with_noise, 0, sizeof(recv_buff_with_noise));
    bytes_from_serv = recvfrom(fd_sock, recv_buff_with_noise, sizeof(recv_buff_with_noise), 0, (struct sockaddr*)&serv, &len_serv);
        
    if(bytes_from_serv < 0){
        perror("recvfrom");
        exit(EXIT_FAILURE);
    }

    int *header = (int *)recv_buff_with_noise;
    int length = header[0];
    int count_samples_per_bit = header[1];
    int seq_len = header[2];
    printf("Recv bytes: %zd\n", bytes_from_serv);
    printf("Signal length: %d, N = %d, Seq length (bits): %d\n", length, count_samples_per_bit, seq_len);

    float *noisy_signal = (float *)(recv_buff_with_noise + sizeof(int) * 3);
    uint8_t *seq = NULL;
    seq = seq_gold(seq);
    if(!seq){
        fprintf(stderr, "ERROR: seq_gold");
        exit(EXIT_FAILURE);
    }
    int seq_samples = seq_len * count_samples_per_bit;
    float *template = malloc(sizeof(float) * seq_samples);
    for (int i = 0; i < seq_len; i++) {
        float val = seq[i] ? 1.0f : -1.0f; // Для корреляции используем биполярный сигнал, так как скалярное умножение
        for (int j = 0; j < count_samples_per_bit; j++) {
            template[i * count_samples_per_bit + j] = val;
        }
    }


       int best_shift = 0;
    float max_corr = -1e9; 

    for (int shift = 0; shift <= length - seq_samples; shift++) {
        float current_corr = 0.0f;
        
        for (int i = 0; i < seq_samples; i++) {
            // Берем сырое значение сигнала (от 0 до 1 + шум)
            float signal_val = noisy_signal[shift + i];
            
            // Вычитаем 0.5, чтобы сигнал стал центрированным (-0.5 для 0, +0.5 для 1)
            // Это математически эквивалентно корреляции с биполярным сигналом, но без потери точности
            float centered_val = signal_val - 0.5f;
            
            // template[i] у нас равен +1.0 или -1.0
            current_corr += template[i] * centered_val;
        }

        if (current_corr > max_corr) {
            max_corr = current_corr;
            best_shift = shift;
        }
    }
    
    printf("\n--- CORRELATION RECEIVER ---\n");
    printf("Found sync signal starting at sample: %d\n", best_shift);
    printf("Max correlation value: %.2f\n", max_corr);
    
    // Проверка надежности: 
    // Если корреляция слишком низкая, значит сигнал не найден
    // Максимально возможная корреляция = seq_samples * 0.5 = 31 * 10 * 0.5 = 155
    if (max_corr < (seq_samples * 0.5f * 0.5f)) {
        printf("WARNING: Correlation peak is too low! Maybe signal is too noisy or not received.\n");
    }     
    // 8. Демодуляция оставшихся данных
    int data_start_sample = best_shift + seq_samples;
    int remaining_samples = length - data_start_sample;
    
    // Сколько бит осталось (данные + CRC)
    int total_bits_to_read = remaining_samples / count_samples_per_bit;
    
    printf("\n--- DEMODULATION ---\n");
    printf("Extracting %d bits (Data + CRC)...\n", total_bits_to_read);

    // Вызываем функцию демодуляции
    // data_start_sample указывает на начало данных в массиве noisy_signal
    float P = 0.5f; // Порог
    uint8_t *demod_bits = demodulate_bits(noisy_signal + data_start_sample, 
                                          total_bits_to_read, count_samples_per_bit, P);
    
    if (demod_bits) {
        printf("Extracted bits: ");
        for (int i = 0; i < total_bits_to_read; i++) {
            printf("%d", demod_bits[i]);
            if ((i + 1) % 8 == 0) printf(" "); // Пробел каждые 8 бит (байт)
        }
        printf("\n");
        
        // --- Опционально: собираем биты обратно в байты ---
        printf("Decoded text: ");
        for (int i = 0; i < total_bits_to_read; i += 8) {
            if (i + 7 >= total_bits_to_read) break;
            
            uint8_t byte = 0;
            for (int b = 0; b < 8; b++) {
                byte = (byte << 1) | demod_bits[i + b];
            }
            
            // Печатаем только печатные символы, чтобы не ломать консоль
            if (byte >= 32 && byte <= 126) {
                printf("%c", byte);
            } else {
                printf(".");
            }
        }
        printf("\n");

        
                // --- ПУНКТ 10: Удаление G-бит (уже сделано, т.к. мы начали демодуляцию с data_start_sample) ---
        // --- ПУНКТ 11: Проверка корректности CRC ---
        
        int data_bits_len = total_bits_to_read - (CRC_LEN * 8);
        int data_bytes_len = data_bits_len / 8;

        if (data_bytes_len > 0) {
            // 1. Извлекаем полезную нагрузку (без CRC)
            uint8_t *payload = malloc(data_bytes_len + 1);
            for (int i = 0; i < data_bytes_len; i++) {
                payload[i] = 0;
                for (int b = 0; b < 8; b++) {
                    payload[i] = (payload[i] << 1) | demod_bits[i * 8 + b];
                }
            }
            payload[data_bytes_len] = '\0';

            // 2. Извлекаем биты CRC (последние CRC_LEN * 8 бит)
            // И конвертируем их в строку '0'/'1' для calculate_crc
            char crc_received[CRC_LEN + 1];
            for (int i = 0; i < CRC_LEN; i++) {
                uint8_t byte = 0;
                for (int b = 0; b < 8; b++) {
                    byte = (byte << 1) | demod_bits[data_bits_len + i * 8 + b];
                }
                crc_received[i] = (char)byte; // Должно быть '0' (48) или '1' (49)
            }
            crc_received[CRC_LEN] = '\0';

            // 3. Вычисляем CRC для полученной полезной нагрузки
            char crc_calculated[CRC_LEN + 1];
            calculate_crc(payload, data_bytes_len, crc_calculated);

            // 4. Сравниваем CRC
            printf("\n--- CRC CHECK ---\n");
            printf("CRC received:   %s\n", crc_received);
            printf("CRC calculated: %s\n", crc_calculated);

            if (memcmp(crc_calculated, crc_received, CRC_LEN) == 0) {
                printf("CRC MATCH! Data is valid.\n");
                
                // --- ПУНКТ 12: ASCII-декодер ---
                printf("\n--- DECODED TEXT ---\n");
                // payload уже является ASCII-строкой (байты текста)
                // Но в tx.c к имени добавляется '\0' (или '\n'), поэтому выводим как строку
                printf("Decoded message: %s\n", payload);
            } else {
                printf("CRC MISMATCH! Data corrupted.\n");
            }

            free(payload);
        } else {
            printf("Not enough bits for payload and CRC.\n");
        }
        
        free(demod_bits);
    }
    free(template);
    free(seq);
    close(fd_sock);
    return 0;

}


// Функция демодуляции. 
// Принимает: массив сигнала, количество бит для извлечения, N, порог P
// Возвращает: массив битов (0 или 1) длиной num_bits
uint8_t* demodulate_bits(const float *signal, int num_bits, int N, float P) {
    uint8_t *bits = malloc(sizeof(uint8_t) * num_bits);
    if (!bits) { perror("malloc bits"); return NULL; }

    for (int i = 0; i < num_bits; i++) {
        float sum = 0.0f;
        // Накапливаем N отсчетов для текущего бита
        for (int j = 0; j < N; j++) {
            sum += signal[i * N + j];
        }
        
        // Считаем среднее
        float average = sum / (float)N;
        
        // Принимаем решение по порогу P
        bits[i] = (average > P) ? 1 : 0;
    }
    return bits;
}