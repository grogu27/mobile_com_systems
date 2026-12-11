// #include <stdio.h>
// #include <string.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <unistd.h>
// #include "seq_gold.h"
// #include "crc.h"
// #include <math.h>

// #define IP_CL "255.255.255.255"
// #define PORT_CL 7777

// void gen_noise(float noise[], float sigma, int len);


// int main(){

//     int fd_sock;
//     struct sockaddr_in cl;
//     ssize_t bytes_from_serv;

//     char stdin_buf[255];

//     char *res = fgets(stdin_buf, sizeof(stdin_buf), stdin);
//     if (res == NULL) {
//         perror("fgets");
//         exit(EXIT_FAILURE);
//     }
//     int len_data = strlen(stdin_buf);
//     stdin_buf[strcspn(stdin_buf, "\n")] = '\0';
//     printf("Name: %s\n", stdin_buf);
//     printf("Name: ");
//     for (size_t i = 0; stdin_buf[i] != '\0'; i++)
//         printf("%u ", (unsigned char)stdin_buf[i]);
//     printf("\n");
//     printf("Len data: %d\n", len_data);
    
//     if((fd_sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
//         perror("socket");
//         exit(EXIT_FAILURE);
//     }

//     int flag = 1;
//     if(setsockopt(fd_sock, SOL_SOCKET, SO_BROADCAST, &flag, sizeof(flag)) < 0){
//         perror("setsockopt");
//         exit(EXIT_FAILURE);
//     }
//     // int check;
//     // socklen_t len = sizeof(check);
//     // if(getsockopt(fd_sock, SOL_SOCKET, SO_BROADCAST, &check, &len) < 0){
//     //     perror("getsockopt");
//     //     exit(EXIT_FAILURE);
//     // }
//     // printf("Broadcast is working?: %d\n", check);

//     memset(&cl, 0, sizeof(cl));
//     cl.sin_family = AF_INET;
//     cl.sin_port = htons(PORT_CL);
//     if(inet_pton(AF_INET, IP_CL, &cl.sin_addr) != 1){
//         perror("inet_pton");
//         exit(EXIT_FAILURE);
//     }
    
//     uint8_t *seq = NULL;
//     seq = seq_gold(seq);
//     if(seq == NULL){
//         fprintf(stderr, "ERROR: seq_gold\n");
//         exit(EXIT_FAILURE);
//     }
//     printf("Seq gold: ");
//     for (int i = 0; i < PERIOD_GOLD; i++){
//         printf("%d", seq[i]);
//     }
//     printf("\n");
//     uint8_t *message = malloc(sizeof(uint8_t) * (PERIOD_GOLD + len_data + CRC_LEN));
//     if(message == NULL){
//         perror("malloc");
//         exit(EXIT_FAILURE);
//     }
//     memcpy(message, seq, PERIOD_GOLD);
//     memcpy(message + PERIOD_GOLD, stdin_buf, len_data);
//     char crc[CRC_LEN + 1];
//     calculate_crc((const uint8_t *)stdin_buf, strlen(stdin_buf) + 1, crc);
//     printf("CRC: %s\n", crc);
//     memcpy(message + PERIOD_GOLD + len_data, crc, CRC_LEN);

//         // Количество отсчетов на 1 бит)
//     int N = 10; 
    
//     // Вычисляем общую длину пакета в битах (байтах)
//     int total_bytes = PERIOD_GOLD + len_data + CRC_LEN;
//     int total_bits = total_bytes * 8; // Общее количество бит в пакете    
//     // Вычисляем длину сигнала (временных отсчетов)
//     int signal_length = total_bits * N;

//     int *signal = malloc(sizeof(int) * signal_length);
//     if (signal == NULL) {
//         perror("malloc signal");
//         exit(EXIT_FAILURE);
//     }
//     int signal_idx = 0;
//     // Проходим по каждому байту пакета
//     for (int i = 0; i < total_bytes; i++) {
//         uint8_t byte = message[i];
//         // Проходим по каждому биту в байте (от старшего к младшему)
//         for (int b = 7; b >= 0; b--) {
//             int bit = (byte >> b) & 1; // Извлекаем бит (0 или 1)
            
//             // Растягиваем этот бит на N отсчетов
//             for (int j = 0; j < N; j++) {
//                 signal[signal_idx++] = bit;
//             }
//         }
//     }

//     // printf("Signal samples (first 100): \n");
//     // for (int i = 0; i < signal_length && i < 100; i++) {
//     //     printf("%d", signal[i]);
//     // }
//     // printf("\n");
    
//     int final_length = 2 * signal_length;
//     int *Signal = calloc(final_length, sizeof(int)); 
//     if (Signal == NULL) {
//         perror("calloc");
//         exit(EXIT_FAILURE);
//     }

//     int max_shift = signal_length; // от 0 до длины самого сигнала (по условию)
//     int shift = 0;
//     printf("Enter delay (shift) from 0 to %d: ", max_shift);
//     if (scanf("%d", &shift) != 1) {
//         perror("scanf");
//         exit(EXIT_FAILURE);
//     }
//     if (shift < 0 || shift > max_shift) {
//         fprintf(stderr, "Error: shift must be between 0 and %d\n", max_shift);
//         exit(EXIT_FAILURE);
//     }

//     memcpy(Signal + shift, signal, signal_length * sizeof(int));

//     printf("Signal shifted by %d samples.\n", shift);


//     float sigma = 0.0f;
//     printf("Enter noise standard deviation (sigma, float, e.g., 0.1): ");
//     if (scanf("%f", &sigma) != 1) {
//         perror("scanf sigma");
//         exit(EXIT_FAILURE);
//     }

//     float *noise = malloc(sizeof(float) * final_length);
//     float *noisy_signal = malloc(sizeof(float) * final_length);
//     if (noise == NULL || noisy_signal == NULL) {
//         perror("malloc noise");
//         exit(EXIT_FAILURE);
//     }

//     gen_noise(noise, sigma, final_length);
//     for (int i = 0; i < final_length; i++)
//         noisy_signal[i] = (float)Signal[i] + noise[i];
//     printf("Noise added with sigma = %.4f\n", sigma);

//     uint8_t *packet = malloc(sizeof(int) * 3 + sizeof(float) * final_length);
//     if(!packet){
//         perror("malloc");
//         exit(EXIT_FAILURE);
//     }
//     int *header = (int *)packet;
//     header[0] = final_length;
//     header[1] = N;
//     header[2] = PERIOD_GOLD;
//     memcpy(packet + 3 * sizeof(int), noisy_signal, final_length * sizeof(float));



//     bytes_from_serv = sendto(fd_sock, message, len_data + PERIOD_GOLD + CRC_LEN, 0, (struct sockaddr*)&cl, sizeof(cl));
//     if(bytes_from_serv < 0){
//         perror("sendto");
//         exit(EXIT_FAILURE);
//     }
//     printf("Server send broadcast message: ");
//     for (int i = 0; i < PERIOD_GOLD + len_data + CRC_LEN; i++) {
//         if(i == PERIOD_GOLD) printf(" ");
//         if(i == PERIOD_GOLD + len_data) printf(" ");
//         printf("%u", (unsigned int)message[i]);
//     }
//     printf("\nSend bytes: %zd\n", bytes_from_serv);    
//     ssize_t bytes_from_serv_noise_sig = sendto(fd_sock, packet, final_length * sizeof(float) + 3 * sizeof(int), 0, (struct sockaddr*)&cl, sizeof(cl));
//         if (bytes_from_serv_noise_sig < 0) {
//         perror("sendto noisy");
//         exit(EXIT_FAILURE);
//     }
//     printf("Sent noisy signal array to client (%zd bytes)\n", bytes_from_serv_noise_sig);
    
//     free(packet);



//     FILE *f = fopen("signal.csv", "w");
//     if (f != NULL) {
//         fprintf(f, "time,amplitude\n");
//         for (int i = 0; i < signal_length; i++) {
//             // Добавляем ступенчатый переход для красоты, чтобы график был прямоугольным
//             fprintf(f, "%d,%d\n", i, signal[i]);
//             // // Если нужно, чтобы график в Excel/Python был ступенчатым (а не линейным):
//             if (i < signal_length - 1 && signal[i] != signal[i+1]) {
//                 fprintf(f, "%d,%d\n", i, signal[i+1]); // Добавляем вертикальную линию
//             }
//         }
//         fclose(f);
//         printf("Signal saved to signal.csv\n");
//     }
//     FILE *f2 = fopen("signal_shifted.csv", "w"); // новое имя файла
//     if (f2 != NULL) {
//         fprintf(f2, "time,amplitude\n");
//         for (int i = 0; i < final_length; i++) {
//             fprintf(f2, "%d,%d\n", i, Signal[i]);
//             if (i < final_length - 1 && Signal[i] != Signal[i+1]) {
//                 fprintf(f2, "%d,%d\n", i, Signal[i+1]);
//             }
//         }
//         fclose(f2);
//         printf("Shifted signal saved to signal_shifted.csv\n");
//     }

//     FILE *f3 = fopen("noisy_signal.csv", "w");
//     if (f3 != NULL) {
//         fprintf(f3, "time,amplitude\n");
//         for (int i = 0; i < final_length; i++) {
//             // Записываем время и зашумленную амплитуду
//             fprintf(f3, "%d,%f\n", i, noisy_signal[i]);
//         }
//         fclose(f3);
//         printf("Noisy signal saved to noisy_signal.csv\n");
//     }
//     free(Signal); 
//     free(signal);

//     free(message);
//     free(seq);
//     close(fd_sock);
//     free(noise);
//     free(noisy_signal);
//     return 0;
// }


// void gen_noise(float noise[], float sigma, int len){
//        // Генерация шума по нормальному закону (Box-Muller transform)
//     // Стандартный rand() выдает равномерное [0, RAND_MAX]. 
//     // Для нормального (Гауссова) распределения используем Box-Muller.
//         for (int i = 0; i < len; i += 2) {
//         // Генерируем два случайных числа от 0 до 1
//         float u1 = (float)rand() / RAND_MAX;
//         float u2 = (float)rand() / RAND_MAX;
        
//         // Избегаем log(0)
//         if (u1 == 0.0f) u1 = 0.0001f;
//         if (u2 == 0.0f) u2 = 0.0001f;

//         float z0 = sqrtf(-2.0f * logf(u1)) * cosf(2.0f * M_PI * u2);
//         float z1 = sqrtf(-2.0f * logf(u1)) * sinf(2.0f * M_PI * u2);

//         // Умножаем на сигма и прибавляем мат. ожидание (0)
//         noise[i] = z0 * sigma;
//         if (i + 1 < len) {
//             noise[i + 1] = z1 * sigma;
//         }
//     }
// }




#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include "seq_gold.h"
#include "crc.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define PORT_CL 7777
#define IP_CL "255.255.255.255"

#define CRC_LEN 7
#define PERIOD_GOLD 31

// Среднее количество отсчётов на бит
#define N_MEDIUM 8

// Задержка сигнала в отсчётах
#define SHIFT 200

// Среднеквадратичное значение шума
#define NOISE_SIGMA 0.2f

#define MAX_NAME 200

typedef struct {
    uint32_t signal_length;
    uint32_t samples_per_bit;
    uint32_t seq_len;
    uint32_t data_len;
} PacketHeader;


// --------------------------------------------------
// Генерация гауссовского шума методом Box-Muller
// --------------------------------------------------

float gen_noise(float sigma)
{
    float u1 = ((float)rand() + 1.0f) /
               ((float)RAND_MAX + 2.0f);

    float u2 = ((float)rand() + 1.0f) /
               ((float)RAND_MAX + 2.0f);

    float z = sqrtf(-2.0f * logf(u1)) *
              cosf(2.0f * (float)M_PI * u2);

    return sigma * z;
}


// --------------------------------------------------
// Сохранение сигнала в CSV
// Формат совместим с Python:
// time,amplitude
// --------------------------------------------------

int save_signal_csv(
    const char *filename,
    const float *signal,
    int length
)
{
    FILE *file = fopen(filename, "w");

    if (file == NULL) {
        perror("fopen CSV");
        return -1;
    }

    fprintf(file, "time,amplitude\n");

    for (int i = 0; i < length; i++) {
        fprintf(file, "%d,%.8f\n", i, signal[i]);
    }

    fclose(file);

    printf("Saved: %s (%d samples)\n", filename, length);

    return 0;
}


// --------------------------------------------------
// Преобразование байтов в биты
// Биты записываются от старшего к младшему
// --------------------------------------------------

void bytes_to_bits(
    const uint8_t *bytes,
    int byte_count,
    uint8_t *bits
)
{
    for (int i = 0; i < byte_count; i++) {

        for (int b = 0; b < 8; b++) {

            bits[i * 8 + b] =
                (bytes[i] >> (7 - b)) & 1;
        }
    }
}


// --------------------------------------------------
// Формирование сигнала:
// Gold sequence + данные + CRC
//
// Каждый бит повторяется N раз.
// --------------------------------------------------

float *generate_signal(
    const uint8_t *gold,
    const uint8_t *payload,
    int data_len,
    const char *crc,
    int N,
    int *signal_length
)
{
    int total_bytes = data_len + CRC_LEN;

    int payload_bits_count = total_bytes * 8;

    uint8_t *payload_bits =
        malloc(payload_bits_count * sizeof(uint8_t));

    if (payload_bits == NULL) {
        perror("malloc payload_bits");
        return NULL;
    }

    // Объединяем данные и CRC
    uint8_t *data_crc =
        malloc(total_bytes * sizeof(uint8_t));

    if (data_crc == NULL) {
        perror("malloc data_crc");
        free(payload_bits);
        return NULL;
    }

    memcpy(data_crc, payload, data_len);
    memcpy(data_crc + data_len, crc, CRC_LEN);

    bytes_to_bits(
        data_crc,
        total_bytes,
        payload_bits
    );

    // Общее число бит:
    // 31 бит Gold + данные + CRC

    int total_bits = PERIOD_GOLD + payload_bits_count;

    *signal_length = total_bits * N;

    float *signal =
        malloc((*signal_length) * sizeof(float));

    if (signal == NULL) {
        perror("malloc signal");
        free(data_crc);
        free(payload_bits);
        return NULL;
    }

    int pos = 0;

    // Передаём Gold sequence как 31 бит,
    // а не как 31 байт

    for (int i = 0; i < PERIOD_GOLD; i++) {

        float value = gold[i] ? 1.0f : 0.0f;

        for (int j = 0; j < N; j++) {
            signal[pos++] = value;
        }
    }

    // Передаём полезные данные и CRC

    for (int i = 0; i < payload_bits_count; i++) {

        float value = payload_bits[i] ? 1.0f : 0.0f;

        for (int j = 0; j < N; j++) {
            signal[pos++] = value;
        }
    }

    free(data_crc);
    free(payload_bits);

    return signal;
}


// --------------------------------------------------
// Добавление задержки
// --------------------------------------------------

float *add_shift(
    const float *signal,
    int signal_length,
    int shift,
    int *result_length
)
{
    *result_length = signal_length + shift;

    float *shifted =
        calloc(*result_length, sizeof(float));

    if (shifted == NULL) {
        perror("calloc shifted");
        return NULL;
    }

    memcpy(
        shifted + shift,
        signal,
        signal_length * sizeof(float)
    );

    return shifted;
}


// --------------------------------------------------
// Добавление шума
// --------------------------------------------------

float *add_noise(
    const float *signal,
    int length,
    float sigma
)
{
    float *noisy =
        malloc(length * sizeof(float));

    if (noisy == NULL) {
        perror("malloc noisy");
        return NULL;
    }

    for (int i = 0; i < length; i++) {

        noisy[i] = signal[i] + gen_noise(sigma);
    }

    return noisy;
}


// --------------------------------------------------
// Формирование трёх вариантов сигнала
// --------------------------------------------------

int generate_experiment(
    const uint8_t *gold,
    const uint8_t *payload,
    int data_len,
    const char *crc,
    int N,
    const char *prefix
)
{
    int signal_length = 0;
    int shifted_length = 0;

    float *signal = generate_signal(
        gold,
        payload,
        data_len,
        crc,
        N,
        &signal_length
    );

    if (signal == NULL) {
        return -1;
    }

    float *shifted = add_shift(
        signal,
        signal_length,
        SHIFT,
        &shifted_length
    );

    if (shifted == NULL) {
        free(signal);
        return -1;
    }

    float *noisy = add_noise(
        shifted,
        shifted_length,
        NOISE_SIGMA
    );

    if (noisy == NULL) {
        free(signal);
        free(shifted);
        return -1;
    }

    char filename[128];

    snprintf(
        filename,
        sizeof(filename),
        "%s_transmitted.csv",
        prefix
    );

    save_signal_csv(
        filename,
        signal,
        signal_length
    );

    snprintf(
        filename,
        sizeof(filename),
        "%s_shifted.csv",
        prefix
    );

    save_signal_csv(
        filename,
        shifted,
        shifted_length
    );

    snprintf(
        filename,
        sizeof(filename),
        "%s_received.csv",
        prefix
    );

    save_signal_csv(
        filename,
        noisy,
        shifted_length
    );

    free(signal);
    free(shifted);
    free(noisy);

    return 0;
}


// --------------------------------------------------
// UDP broadcast
// --------------------------------------------------

int send_broadcast(
    int sock,
    const uint8_t *gold,
    const uint8_t *payload,
    int data_len,
    const char *crc,
    const float *signal,
    int signal_length,
    int N
)
{
    struct sockaddr_in destination;

    memset(&destination, 0, sizeof(destination));

    destination.sin_family = AF_INET;
    destination.sin_port = htons(PORT_CL);

    if (inet_pton(
        AF_INET,
        IP_CL,
        &destination.sin_addr
    ) != 1) {
        fprintf(stderr, "Invalid broadcast address\n");
        return -1;
    }

    // ----------------------------------------------
    // Первый пакет:
    // [Gold sequence: 31 байт]
    // [payload]
    // [CRC: 7 байт]
    // ----------------------------------------------

    int message_length =
        PERIOD_GOLD + data_len + CRC_LEN;

    uint8_t *message =
        malloc(message_length);

    if (message == NULL) {
        perror("malloc message");
        return -1;
    }

    memcpy(message, gold, PERIOD_GOLD);

    memcpy(
        message + PERIOD_GOLD,
        payload,
        data_len
    );

    memcpy(
        message + PERIOD_GOLD + data_len,
        crc,
        CRC_LEN
    );

    ssize_t sent = sendto(
        sock,
        message,
        message_length,
        0,
        (struct sockaddr *)&destination,
        sizeof(destination)
    );

    free(message);

    if (sent != message_length) {
        perror("sendto message");
        return -1;
    }

    printf("Broadcast message sent: %zd bytes\n", sent);

    // ----------------------------------------------
    // Второй пакет:
    // [PacketHeader]
    // [float signal array]
    // ----------------------------------------------

    PacketHeader header;

    header.signal_length = (uint32_t)signal_length;
    header.samples_per_bit = (uint32_t)N;
    header.seq_len = PERIOD_GOLD;
    header.data_len = (uint32_t)data_len;

    size_t packet_size =
        sizeof(PacketHeader) +
        (size_t)signal_length * sizeof(float);

    uint8_t *packet = malloc(packet_size);

    if (packet == NULL) {
        perror("malloc packet");
        return -1;
    }

    memcpy(
        packet,
        &header,
        sizeof(PacketHeader)
    );

    memcpy(
        packet + sizeof(PacketHeader),
        signal,
        signal_length * sizeof(float)
    );

    sent = sendto(
        sock,
        packet,
        packet_size,
        0,
        (struct sockaddr *)&destination,
        sizeof(destination)
    );

    free(packet);

    if (sent != (ssize_t)packet_size) {
        perror("sendto signal");
        return -1;
    }

    printf("Broadcast signal sent: %zd bytes\n", sent);

    return 0;
}


// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main(void)
{
    int sock;

    struct sockaddr_in local;

    srand((unsigned int)time(NULL));

    // ----------------------------------------------
    // Ввод имени
    // ----------------------------------------------

    char name[MAX_NAME];

    printf("Enter your name: ");

    if (fgets(name, sizeof(name), stdin) == NULL) {
        fprintf(stderr, "Input error\n");
        return EXIT_FAILURE;
    }

    // Удаляем перевод строки

    name[strcspn(name, "\r\n")] = '\0';

    int data_len = (int)strlen(name);

    if (data_len == 0) {
        fprintf(stderr, "Name cannot be empty\n");
        return EXIT_FAILURE;
    }

    // ----------------------------------------------
    // Генерация Gold sequence
    // ----------------------------------------------

    uint8_t *gold = seq_gold(NULL);

    if (gold == NULL) {
        fprintf(stderr, "seq_gold failed\n");
        return EXIT_FAILURE;
    }

    // ----------------------------------------------
    // Вычисление CRC
    // ----------------------------------------------

    char crc[CRC_LEN + 1];

    calculate_crc(
        (const uint8_t *)name,
        data_len,
        crc
    );

    crc[CRC_LEN] = '\0';

    printf("\nName: %s\n", name);
    printf("CRC: %s\n", crc);

    // ----------------------------------------------
    // Эксперименты:
    // короткий N/2
    // средний N
    // длинный 2*N
    // ----------------------------------------------

    int N_short = N_MEDIUM / 2;
    int N_medium = N_MEDIUM;
    int N_long = N_MEDIUM * 2;

    printf("\n--- GENERATING SIGNALS ---\n");

    printf("Short N = %d\n", N_short);
    printf("Medium N = %d\n", N_medium);
    printf("Long N = %d\n", N_long);

    if (generate_experiment(
        gold,
        (const uint8_t *)name,
        data_len,
        crc,
        N_short,
        "short"
    ) < 0) {
        free(gold);
        return EXIT_FAILURE;
    }

    if (generate_experiment(
        gold,
        (const uint8_t *)name,
        data_len,
        crc,
        N_medium,
        "medium"
    ) < 0) {
        free(gold);
        return EXIT_FAILURE;
    }

    if (generate_experiment(
        gold,
        (const uint8_t *)name,
        data_len,
        crc,
        N_long,
        "long"
    ) < 0) {
        free(gold);
        return EXIT_FAILURE;
    }

    // ----------------------------------------------
    // UDP socket
    // ----------------------------------------------

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        perror("socket");
        free(gold);
        return EXIT_FAILURE;
    }

    // ВАЖНО: broadcast остаётся включённым

    int broadcast_enable = 1;

    if (setsockopt(
        sock,
        SOL_SOCKET,
        SO_BROADCAST,
        &broadcast_enable,
        sizeof(broadcast_enable)
    ) < 0) {
        perror("setsockopt SO_BROADCAST");
        close(sock);
        free(gold);
        return EXIT_FAILURE;
    }

    memset(&local, 0, sizeof(local));

    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(0);

    if (bind(
        sock,
        (struct sockaddr *)&local,
        sizeof(local)
    ) < 0) {
        perror("bind");
        close(sock);
        free(gold);
        return EXIT_FAILURE;
    }

    // ----------------------------------------------
    // Для текущего клиента отправляем средний сигнал
    // ----------------------------------------------

    int signal_length = 0;

    float *medium_signal = generate_signal(
        gold,
        (const uint8_t *)name,
        data_len,
        crc,
        N_medium,
        &signal_length
    );

    if (medium_signal == NULL) {
        close(sock);
        free(gold);
        return EXIT_FAILURE;
    }

    printf("\n--- UDP BROADCAST ---\n");
    printf("Destination: %s:%d\n", IP_CL, PORT_CL);
    printf("Samples per bit: %d\n", N_medium);

    int result = send_broadcast(
        sock,
        gold,
        (const uint8_t *)name,
        data_len,
        crc,
        medium_signal,
        signal_length,
        N_medium
    );

    free(medium_signal);
    free(gold);
    close(sock);

    if (result < 0) {
        return EXIT_FAILURE;
    }

    printf("\nAll experiments completed.\n");
    printf("CSV files are ready for Python plotting.\n");

    return EXIT_SUCCESS;
}
