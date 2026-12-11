#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <math.h>

#include "seq_gold.h"
#include "crc.h"

#define IP_CL "255.255.255.255"
//#define IP_CL "192.168.56.255"

#define PORT_CL 7777

#ifndef CRC_LEN
#define CRC_LEN 7
#endif

#define N 10
#define MAX_NAME 150

typedef struct {
    uint32_t signal_length;
    uint32_t samples_per_bit;
    uint32_t seq_len;
    uint32_t data_len;
} PacketHeader;

void gen_noise(float noise[], float sigma, int len);

int main(void)
{
    int fd_sock;
    struct sockaddr_in cl;
    ssize_t bytes_sent;

    char stdin_buf[MAX_NAME + 2];

    // 1. Чтение имени
    printf("Enter name: ");

    if (fgets(stdin_buf, sizeof(stdin_buf), stdin) == NULL) {
        perror("fgets");
        return EXIT_FAILURE;
    }

    stdin_buf[strcspn(stdin_buf, "\r\n")] = '\0';

    int len_data = (int)strlen(stdin_buf);

    if (len_data == 0) {
        fprintf(stderr, "Empty name\n");
        return EXIT_FAILURE;
    }

    printf("Name: %s\n", stdin_buf);
    printf("Data length: %d\n", len_data);

    // 2. Создание UDP-сокета
    fd_sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (fd_sock < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    int flag = 1;

    if (setsockopt(fd_sock, SOL_SOCKET, SO_BROADCAST,
                   &flag, sizeof(flag)) < 0) {
        perror("setsockopt");
        close(fd_sock);
        return EXIT_FAILURE;
    }

    memset(&cl, 0, sizeof(cl));

    cl.sin_family = AF_INET;
    cl.sin_port = htons(PORT_CL);

    if (inet_pton(AF_INET, IP_CL, &cl.sin_addr) != 1) {
        perror("inet_pton");
        close(fd_sock);
        return EXIT_FAILURE;
    }

    // 3. Генерация Gold-последовательности
    uint8_t *seq = seq_gold(NULL);

    if (seq == NULL) {
        fprintf(stderr, "ERROR: seq_gold\n");
        close(fd_sock);
        return EXIT_FAILURE;
    }

    printf("Gold sequence: ");

    for (int i = 0; i < PERIOD_GOLD; i++) {
        printf("%d", seq[i]);
    }

    printf("\n");

    // 4. Вычисление CRC
    char crc[CRC_LEN + 1];

    calculate_crc(
        (const uint8_t *)stdin_buf,
        len_data,
        crc
    );

    crc[CRC_LEN] = '\0';

    printf("CRC: %s\n", crc);

    // 5. Формирование обычного UDP-сообщения
    int total_bytes = PERIOD_GOLD + len_data + CRC_LEN;

    uint8_t *message = malloc(total_bytes);

    if (message == NULL) {
        perror("malloc message");
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    memcpy(message, seq, PERIOD_GOLD);

    memcpy(
        message + PERIOD_GOLD,
        stdin_buf,
        len_data
    );

    memcpy(
        message + PERIOD_GOLD + len_data,
        crc,
        CRC_LEN
    );

    // 6. Формирование сигнала
    // Gold: 31 бит
    // Данные: len_data * 8 бит
    // CRC: CRC_LEN * 8 бит

    int total_bits =
        PERIOD_GOLD + (len_data + CRC_LEN) * 8;

    int signal_length = total_bits * N;

    float *signal = calloc(signal_length, sizeof(float));

    if (signal == NULL) {
        perror("calloc signal");
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    int signal_idx = 0;

    // 6.1. Сначала передаём Gold как 31 отдельных бита
    for (int i = 0; i < PERIOD_GOLD; i++) {

        int bit = seq[i];

        for (int j = 0; j < N; j++) {
            signal[signal_idx++] = (float)bit;
        }
    }

    // 6.2. Затем передаём данные и CRC как обычные байты
    for (int i = PERIOD_GOLD; i < total_bytes; i++) {

        uint8_t byte = message[i];

        for (int b = 7; b >= 0; b--) {

            int bit = (byte >> b) & 1;

            for (int j = 0; j < N; j++) {
                signal[signal_idx++] = (float)bit;
            }
        }
    }

    printf("Signal bits: %d\n", total_bits);
    printf("Signal samples: %d\n", signal_length);

    // 7. Добавление задержки
    int max_shift = signal_length;
    int shift = 0;

    printf("Enter delay (shift) from 0 to %d: ", max_shift);

    if (scanf("%d", &shift) != 1) {
        fprintf(stderr, "Invalid shift\n");
        free(signal);
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    if (shift < 0 || shift > max_shift) {
        fprintf(stderr, "Invalid shift\n");
        free(signal);
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    int final_length = signal_length + max_shift;

    float *Signal = calloc(final_length, sizeof(float));

    if (Signal == NULL) {
        perror("calloc Signal");
        free(signal);
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    memcpy(
        Signal + shift,
        signal,
        signal_length * sizeof(float)
    );

    printf("Signal shifted by %d samples\n", shift);

    // 8. Добавление гауссовского шума
    float sigma = 0.0f;

    printf("Enter noise standard deviation: ");

    if (scanf("%f", &sigma) != 1 || sigma < 0.0f) {
        fprintf(stderr, "Invalid sigma\n");
        free(Signal);
        free(signal);
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));

    float *noise = malloc(final_length * sizeof(float));
    float *noisy_signal = malloc(final_length * sizeof(float));

    if (noise == NULL || noisy_signal == NULL) {
        perror("malloc noise");
        free(noise);
        free(noisy_signal);
        free(Signal);
        free(signal);
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    gen_noise(noise, sigma, final_length);

    for (int i = 0; i < final_length; i++) {
        noisy_signal[i] = Signal[i] + noise[i];
    }

    printf("Noise added: sigma = %.4f\n", sigma);

    // 9. Формирование пакета с сигналом
    PacketHeader header;

    header.signal_length = (uint32_t)final_length;
    header.samples_per_bit = N;
    header.seq_len = PERIOD_GOLD;
    header.data_len = (uint32_t)len_data;

    size_t packet_size =
        sizeof(PacketHeader) +
        final_length * sizeof(float);

    // Максимальный размер UDP payload
    if (packet_size > 65507) {
        fprintf(stderr, "UDP packet is too large\n");

        free(noisy_signal);
        free(noise);
        free(Signal);
        free(signal);
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    uint8_t *packet = malloc(packet_size);

    if (packet == NULL) {
        perror("malloc packet");
        free(noisy_signal);
        free(noise);
        free(Signal);
        free(signal);
        free(message);
        free(seq);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    memcpy(packet, &header, sizeof(header));

    memcpy(
        packet + sizeof(header),
        noisy_signal,
        final_length * sizeof(float)
    );

    // 10. Передача обычного сообщения
    bytes_sent = sendto(
        fd_sock,
        message,
        total_bytes,
        0,
        (struct sockaddr *)&cl,
        sizeof(cl)
    );

    if (bytes_sent < 0) {
        perror("sendto message");
        goto cleanup;
    }

    printf("Sent message: %zd bytes\n", bytes_sent);

    // 11. Передача зашумлённого сигнала
    bytes_sent = sendto(
        fd_sock,
        packet,
        packet_size,
        0,
        (struct sockaddr *)&cl,
        sizeof(cl)
    );

    if (bytes_sent < 0) {
        perror("sendto signal");
        goto cleanup;
    }

    printf("Sent noisy signal: %zd bytes\n", bytes_sent);

    // 12. Сохранение сигналов в CSV
    FILE *f = fopen("signal.csv", "w");

    if (f != NULL) {
        fprintf(f, "time,amplitude\n");

        for (int i = 0; i < signal_length; i++) {
            fprintf(f, "%d,%f\n", i, signal[i]);
        }

        fclose(f);
    }

    FILE *f2 = fopen("signal_shifted.csv", "w");

    if (f2 != NULL) {
        fprintf(f2, "time,amplitude\n");

        for (int i = 0; i < final_length; i++) {
            fprintf(f2, "%d,%f\n", i, Signal[i]);
        }

        fclose(f2);
    }

    FILE *f3 = fopen("noisy_signal.csv", "w");

    if (f3 != NULL) {
        fprintf(f3, "time,amplitude\n");

        for (int i = 0; i < final_length; i++) {
            fprintf(f3, "%d,%f\n", i, noisy_signal[i]);
        }

        fclose(f3);
    }

    printf("CSV files saved\n");

    int N_variants[3] = {N / 2, N, N * 2}; 
    const char *filenames[3] = {"signal_short.csv", "signal_medium.csv", "signal_long.csv"};
    
    for (int v = 0; v < 3; v++) {
        int cur_N = N_variants[v];
        int cur_signal_length = total_bits * cur_N;
        
        float *cur_signal = calloc(cur_signal_length, sizeof(float));
        if (!cur_signal) { perror("calloc cur_signal"); break; }
        
        int cur_idx = 0;
        
        // 1. Кодируем Gold (31 бит)
        for (int i = 0; i < PERIOD_GOLD; i++) {
            int bit = seq[i];
            for (int j = 0; j < cur_N; j++) {
                cur_signal[cur_idx++] = (float)bit;
            }
        }
        
        // 2. Кодируем данные и CRC (как байты)
        for (int i = PERIOD_GOLD; i < total_bytes; i++) {
            uint8_t byte = message[i];
            for (int b = 7; b >= 0; b--) {
                int bit = (byte >> b) & 1;
                for (int j = 0; j < cur_N; j++) {
                    cur_signal[cur_idx++] = (float)bit;
                }
            }
        }
        
        FILE *f_sig = fopen(filenames[v], "w");
        if (f_sig) {
            fprintf(f_sig, "time,amplitude\n");
            for (int i = 0; i < cur_signal_length; i++) {
                fprintf(f_sig, "%d,%f\n", i, cur_signal[i]);
            }
            fclose(f_sig);
            printf("Saved %s (N=%d, length=%d)\n", filenames[v], cur_N, cur_signal_length);
        }
        
        free(cur_signal);
    }

cleanup:

    free(packet);
    free(noisy_signal);
    free(noise);
    free(Signal);
    free(signal);
    free(message);
    free(seq);

    close(fd_sock);

    return EXIT_SUCCESS;
}


// Генерация гауссовского шума
void gen_noise(float noise[], float sigma, int len)
{
    for (int i = 0; i < len; i += 2) {

        float u1 = (float)rand() / ((float)RAND_MAX + 1.0f);
        float u2 = (float)rand() / ((float)RAND_MAX + 1.0f);

        if (u1 < 0.000001f) {
            u1 = 0.000001f;
        }

        float z0 = sqrtf(-2.0f * logf(u1)) *
                   cosf(2.0f * (float)M_PI * u2);

        float z1 = sqrtf(-2.0f * logf(u1)) *
                   sinf(2.0f * (float)M_PI * u2);

        noise[i] = z0 * sigma;

        if (i + 1 < len) {
            noise[i + 1] = z1 * sigma;
        }
    }
}
