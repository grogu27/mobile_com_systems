#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>

#include "seq_gold.h"
#include "crc.h"

#define PORT_CL 7777
#define MAX_UDP_PACKET 65507
#define IP "255.255.255.255"
//#define IP_CL "192.168.56.255"


#ifndef CRC_LEN
#define CRC_LEN 7
#endif

typedef struct {
    uint32_t signal_length;
    uint32_t samples_per_bit;
    uint32_t seq_len;
    uint32_t data_len;
} PacketHeader;

uint8_t *demodulate_bits(
    const float *signal,
    int num_bits,
    int N,
    float threshold
);

int main(void)
{
    int fd_sock;
    struct sockaddr_in cl, serv;
    socklen_t len_serv = sizeof(serv);

    // 1. Создание UDP-сокета
    fd_sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (fd_sock < 0) {
        perror("socket");
        return EXIT_FAILURE;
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

    // 2. Приём обычного сообщения
    uint8_t recv_buff[255];

    memset(recv_buff, 0, sizeof(recv_buff));

    ssize_t bytes_received = recvfrom(
        fd_sock,
        recv_buff,
        sizeof(recv_buff),
        0,
        (struct sockaddr *)&serv,
        &len_serv
    );

    if (bytes_received < 0) {
        perror("recvfrom message");
        close(fd_sock);
        return EXIT_FAILURE;
    }

    // Проверяем минимальную длину
    if (bytes_received < PERIOD_GOLD + CRC_LEN) {
        fprintf(stderr, "Invalid message packet\n");
        close(fd_sock);
        return EXIT_FAILURE;
    }

    int data_len = (int)bytes_received - PERIOD_GOLD - CRC_LEN;

    const uint8_t *seq_received = recv_buff;
    const uint8_t *payload = recv_buff + PERIOD_GOLD;

    char crc_received[CRC_LEN + 1];
    memcpy(
        crc_received,
        recv_buff + PERIOD_GOLD + data_len,
        CRC_LEN
    );

    crc_received[CRC_LEN] = '\0';

    printf("\n--- RECEIVED MESSAGE ---\n");

    printf("Gold sequence: ");

    for (int i = 0; i < PERIOD_GOLD; i++) {
        printf("%d", seq_received[i]);
    }

    printf("\n");

    printf("Payload: ");

    for (int i = 0; i < data_len; i++) {
        printf("%c", payload[i]);
    }

    printf("\n");

    printf("Received CRC: %s\n", crc_received);

    // 3. Проверка CRC обычного сообщения
    char crc_calculated[CRC_LEN + 1];

    calculate_crc(
        payload,
        data_len,
        crc_calculated
    );

    crc_calculated[CRC_LEN] = '\0';

    printf("Calculated CRC: %s\n", crc_calculated);

    if (memcmp(crc_received, crc_calculated, CRC_LEN) == 0) {
        printf("CRC MATCH\n");
    } else {
        printf("CRC MISMATCH\n");
    }

    // 4. Приём пакета с зашумлённым сигналом
    uint8_t *recv_signal_packet = malloc(MAX_UDP_PACKET);

    if (recv_signal_packet == NULL) {
        perror("malloc recv_signal_packet");
        close(fd_sock);
        return EXIT_FAILURE;
    }

    len_serv = sizeof(serv);

    bytes_received = recvfrom(
        fd_sock,
        recv_signal_packet,
        MAX_UDP_PACKET,
        0,
        (struct sockaddr *)&serv,
        &len_serv
    );

    if (bytes_received < 0) {
        perror("recvfrom signal");
        free(recv_signal_packet);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    printf("\n--- RECEIVED SIGNAL ---\n");
    printf("Received bytes: %zd\n", bytes_received);

    // 5. Чтение заголовка
    if ((size_t)bytes_received < sizeof(PacketHeader)) {
        fprintf(stderr, "Invalid signal header\n");
        free(recv_signal_packet);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    PacketHeader header;

    memcpy(
        &header,
        recv_signal_packet,
        sizeof(PacketHeader)
    );

    int length = (int)header.signal_length;
    int N = (int)header.samples_per_bit;
    int seq_len = (int)header.seq_len;
    int received_data_len = (int)header.data_len;

    if (N <= 0 || seq_len != PERIOD_GOLD ||
        received_data_len != data_len ||
        length <= 0) {
        fprintf(stderr, "Invalid signal parameters\n");
        free(recv_signal_packet);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    size_t expected_size =
        sizeof(PacketHeader) + (size_t)length * sizeof(float);

    if ((size_t)bytes_received != expected_size) {
        fprintf(stderr, "Signal packet size mismatch\n");
        free(recv_signal_packet);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    printf("Signal length: %d\n", length);
    printf("Samples per bit: %d\n", N);
    printf("Gold length: %d bits\n", seq_len);
    printf("Data length: %d bytes\n", received_data_len);

    // 6. Копирование сигнала в выровненный массив float
    float *noisy_signal = malloc(length * sizeof(float));

    if (noisy_signal == NULL) {
        perror("malloc noisy_signal");
        free(recv_signal_packet);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    memcpy(
        noisy_signal,
        recv_signal_packet + sizeof(PacketHeader),
        length * sizeof(float)
    );

    free(recv_signal_packet);

    // 7. Генерация Gold-последовательности
    uint8_t *seq = seq_gold(NULL);

    if (seq == NULL) {
        fprintf(stderr, "ERROR: seq_gold\n");
        free(noisy_signal);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    // 8. Формирование шаблона для корреляции
    int seq_samples = seq_len * N;

    if (seq_samples > length) {
        fprintf(stderr, "Signal is shorter than Gold sequence\n");
        free(seq);
        free(noisy_signal);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    float *template = malloc(seq_samples * sizeof(float));

    if (template == NULL) {
        perror("malloc template");
        free(seq);
        free(noisy_signal);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < seq_len; i++) {

        // Биполярное представление:
        // 0 -> -1
        // 1 -> +1

        float value = seq[i] ? 1.0f : -1.0f;

        for (int j = 0; j < N; j++) {
            template[i * N + j] = value;
        }
    }

    // 9. Поиск начала сигнала корреляцией
    int best_shift = 0;

    float max_corr = -1e9f;

    for (int shift = 0; shift <= length - seq_samples; shift++) {

        float current_corr = 0.0f;

        for (int i = 0; i < seq_samples; i++) {

            // Центрирование сигнала:
            // 0 -> -0.5
            // 1 -> +0.5

            float centered_value = noisy_signal[shift + i] - 0.5f;

            current_corr += template[i] * centered_value;
        }

        if (current_corr > max_corr) {
            max_corr = current_corr;
            best_shift = shift;
        }
    }

    printf("\n--- CORRELATION RECEIVER ---\n");

    printf("Found sync signal starting at sample: %d\n",
           best_shift);

    printf("Max correlation value: %.2f\n", max_corr);

    float expected_corr = seq_samples * 0.5f;

    if (max_corr < expected_corr * 0.5f) {

        printf("WARNING: Correlation peak is too low!\n");

        free(template);
        free(seq);
        free(noisy_signal);
        close(fd_sock);

        return EXIT_FAILURE;
    }

    // 10. Определение начала полезных данных
    int data_start_sample = best_shift + seq_samples;

    // Количество бит:
    // Payload + CRC

    int total_bits_to_read = (data_len + CRC_LEN) * 8;

    int required_samples = total_bits_to_read * N;

    if (data_start_sample + required_samples > length) {

        fprintf(stderr, "Not enough samples for demodulation\n");

        free(template);
        free(seq);
        free(noisy_signal);
        close(fd_sock);

        return EXIT_FAILURE;
    }

    printf("\n--- DEMODULATION ---\n");

    printf("Extracting %d bits (Data + CRC)...\n",
           total_bits_to_read);

    // 11. Демодуляция
    uint8_t *demod_bits = demodulate_bits(
        noisy_signal + data_start_sample,
        total_bits_to_read,
        N,
        0.5f
    );

    if (demod_bits == NULL) {

        free(template);
        free(seq);
        free(noisy_signal);
        close(fd_sock);

        return EXIT_FAILURE;
    }

    printf("Extracted bits:\n");

    for (int i = 0; i < total_bits_to_read; i++) {

        printf("%d", demod_bits[i]);

        if ((i + 1) % 8 == 0) {
            printf(" ");
        }
    }

    printf("\n");

    // 12. Сборка полезных данных из битов
    uint8_t *decoded_payload = malloc(data_len + 1);

    if (decoded_payload == NULL) {
        perror("malloc decoded_payload");
        free(demod_bits);
        free(template);
        free(seq);
        free(noisy_signal);
        close(fd_sock);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < data_len; i++) {

        uint8_t byte = 0;

        for (int b = 0; b < 8; b++) {

            byte = (byte << 1) |
                   demod_bits[i * 8 + b];
        }

        decoded_payload[i] = byte;
    }

    decoded_payload[data_len] = '\0';

    printf("\nDecoded text: %s\n", decoded_payload);

    // 13. Извлечение CRC из демодулированных битов
    char demod_crc[CRC_LEN + 1];

    for (int i = 0; i < CRC_LEN; i++) {

        uint8_t byte = 0;

        int bit_start = data_len * 8 + i * 8;

        for (int b = 0; b < 8; b++) {

            byte = (byte << 1) |
                   demod_bits[bit_start + b];
        }

        demod_crc[i] = (char)byte;
    }

    demod_crc[CRC_LEN] = '\0';

    // 14. Вычисление CRC для демодулированных данных
    char calculated_crc[CRC_LEN + 1];

    calculate_crc(
        decoded_payload,
        data_len,
        calculated_crc
    );

    calculated_crc[CRC_LEN] = '\0';

    printf("\n--- CRC CHECK ---\n");

    printf("CRC received:   %s\n", demod_crc);
    printf("CRC calculated: %s\n", calculated_crc);

    if (memcmp(demod_crc, calculated_crc, CRC_LEN) == 0) {

        printf("\nCRC MATCH! Data is valid.\n");

        printf("\n--- DECODED TEXT ---\n");
        printf("Decoded message: %s\n", decoded_payload);

    } else {

        printf("\nCRC MISMATCH! Data corrupted.\n");
    }

    // 15. Освобождение памяти
    free(decoded_payload);
    free(demod_bits);
    free(template);
    free(seq);
    free(noisy_signal);

    close(fd_sock);

    return EXIT_SUCCESS;
}


// Демодуляция методом интегрирования
uint8_t *demodulate_bits(
    const float *signal,
    int num_bits,
    int N,
    float threshold
)
{
    uint8_t *bits = malloc(num_bits * sizeof(uint8_t));

    if (bits == NULL) {
        perror("malloc bits");
        return NULL;
    }

    for (int i = 0; i < num_bits; i++) {

        float sum = 0.0f;

        // Суммируем N отсчётов
        for (int j = 0; j < N; j++) {

            sum += signal[i * N + j];
        }

        // Вычисляем среднее значение
        float average = sum / (float)N;

        // Решение по порогу
        bits[i] = (average > threshold) ? 1 : 0;
    }

    return bits;
}
