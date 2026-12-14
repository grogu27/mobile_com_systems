// sim_ber.c — 1000 прогонов BER/BLER для N=5 и N=100
// Сборка (из корня проекта):
//   gcc -O2 -I tx -o sim_ber sim_ber.c tx/crc.c tx/seq_gold.c -lm
// Запуск:
//   ./sim_ber > ber_bler.csv

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "seq_gold.h"   // PERIOD_GOLD, seq_gold()
#include "crc.h"        // CRC_LEN, calculate_crc()

#ifndef CRC_LEN
#define CRC_LEN 7
#endif

#define NUM_RUNS     1000
#define SHIFT_BASE   1000   // номинальная задержка канала
#define SEARCH_WIN   4      // ищем в окне ±SEARCH_WIN*N от SHIFT_BASE

// ---------- Box-Muller ГСЧ ----------
static void gen_noise(float *noise, float sigma, int len)
{
    for (int i = 0; i < len; i += 2) {
        float u1 = (float)rand() / ((float)RAND_MAX + 1.0f);
        float u2 = (float)rand() / ((float)RAND_MAX + 1.0f);
        if (u1 < 1e-6f) u1 = 1e-6f;
        float r = sqrtf(-2.0f * logf(u1));
        noise[i] = r * cosf(2.0f * (float)M_PI * u2) * sigma;
        if (i + 1 < len)
            noise[i + 1] = r * sinf(2.0f * (float)M_PI * u2) * sigma;
    }
}

// ---------- Демодуляция интегрированием ----------
static void demodulate(const float *sig, int num_bits, int N,
                       float thr, uint8_t *bits)
{
    for (int i = 0; i < num_bits; i++) {
        float sum = 0.0f;
        for (int j = 0; j < N; j++) sum += sig[i * N + j];
        bits[i] = (sum / (float)N > thr) ? 1 : 0;
    }
}

// ---------- Один прогон ----------
// Возвращает 1, если кадр принят без ошибок (CRC OK + payload совпал),
// иначе 0. В *err_bits пишет число ошибочных бит во всём кадре (Gold+data+CRC).
static int run_once(int N, float sigma,
                    const uint8_t *seq,
                    const uint8_t *payload, int len_data,
                    const char *crc_tx,
                    int total_bits,
                    int *err_bits)
{
    // 1. Формируем передаваемый битовый поток
    uint8_t *frame = malloc(total_bits);
    int k = 0;
    for (int i = 0; i < PERIOD_GOLD; i++) frame[k++] = seq[i];
    for (int i = 0; i < len_data; i++)
        for (int b = 7; b >= 0; b--) frame[k++] = (payload[i] >> b) & 1;
    for (int i = 0; i < CRC_LEN; i++)
        for (int b = 7; b >= 0; b--) frame[k++] = (crc_tx[i] >> b) & 1;

    // 2. Модуляция NRZ + задержка + запас справа
    int sig_len   = total_bits * N;
    int final_len = sig_len + SHIFT_BASE + sig_len; // большой запас

    // Случайная задержка в окне [SHIFT_BASE - 2N, SHIFT_BASE + 2N]
    int jitter = (int)(rand() % (4 * N + 1)) - 2 * N;
    int true_shift = SHIFT_BASE + jitter;

    float *tx = calloc(final_len, sizeof(float));
    for (int i = 0; i < total_bits; i++)
        for (int j = 0; j < N; j++)
            tx[true_shift + i * N + j] = (float)frame[i];

    // 3. АБГШ
    float *noise = malloc(final_len * sizeof(float));
    gen_noise(noise, sigma, final_len);
    for (int i = 0; i < final_len; i++) tx[i] += noise[i];
    free(noise);

    // 4. Корреляция по преамбуле (как в Rx — по Gold, а не по всему кадру)
    int seq_samples = PERIOD_GOLD * N;
    float *tpl = malloc(seq_samples * sizeof(float));
    for (int i = 0; i < PERIOD_GOLD; i++) {
        float v = seq[i] ? 1.0f : -1.0f;
        for (int j = 0; j < N; j++) tpl[i * N + j] = v;
    }

    int search_lo = SHIFT_BASE - SEARCH_WIN * N;
    int search_hi = SHIFT_BASE + SEARCH_WIN * N;
    if (search_lo < 0) search_lo = 0;
    if (search_hi > final_len - seq_samples)
        search_hi = final_len - seq_samples;

    int best_shift = search_lo;
    float max_corr = -1e30f;
    for (int sh = search_lo; sh <= search_hi; sh++) {
        float c = 0.0f;
        for (int i = 0; i < seq_samples; i++)
            c += tpl[i] * (tx[sh + i] - 0.5f);
        if (c > max_corr) { max_corr = c; best_shift = sh; }
    }
    free(tpl);

    // 5. Демодуляция ВСЕГО кадра от best_shift — для честного BER
    uint8_t *rx_frame = malloc(total_bits);
    demodulate(tx + best_shift, total_bits, N, 0.5f, rx_frame);

    int eb = 0;
    for (int i = 0; i < total_bits; i++) if (rx_frame[i] != frame[i]) eb++;
    *err_bits = eb;

    // 6. Сборка payload и CRC из демодулированных битов
    int data_start_bit = PERIOD_GOLD;
    uint8_t *rx_payload = malloc(len_data + 1);
    for (int i = 0; i < len_data; i++) {
        uint8_t byte = 0;
        for (int b = 0; b < 8; b++)
            byte = (byte << 1) | rx_frame[data_start_bit + i * 8 + b];
        rx_payload[i] = byte;
    }
    rx_payload[len_data] = '\0';

    char rx_crc[CRC_LEN + 1];
    int crc_bit0 = data_start_bit + len_data * 8;
    for (int i = 0; i < CRC_LEN; i++) {
        uint8_t byte = 0;
        for (int b = 0; b < 8; b++)
            byte = (byte << 1) | rx_frame[crc_bit0 + i * 8 + b];
        rx_crc[i] = (char)byte;
    }
    rx_crc[CRC_LEN] = '\0';

    // 7. Проверка: CRC + совпадение payload
    char calc_crc[CRC_LEN + 1];
    calculate_crc(rx_payload, len_data, calc_crc);
    calc_crc[CRC_LEN] = '\0';

    int ok = (memcmp(rx_crc, calc_crc, CRC_LEN) == 0) &&
             (memcmp(rx_payload, payload, len_data) == 0);

    free(rx_payload);
    free(rx_frame);
    free(frame);
    free(tx);
    return ok;
}

int main(void)
{
    srand(12345); // фиксированный seed — воспроизводимость

    const char *payload = "andrey";
    int len_data = 6;

    char crc_tx[CRC_LEN + 1];
    calculate_crc((const uint8_t *)payload, len_data, crc_tx);
    crc_tx[CRC_LEN] = '\0';

    uint8_t *seq = seq_gold(NULL);
    if (!seq) { perror("seq_gold"); return 1; }

    int total_bits = PERIOD_GOLD + (len_data + CRC_LEN) * 8;

    // Сетка σ: 0.10 … 1.00
    // float sigmas[] = {0.10f, 0.15f, 0.20f, 0.25f, 0.30f, 0.35f,
    //                   0.40f, 0.50f, 0.60f, 0.70f, 0.80f, 0.90f, 1.00f};
float sigmas[] = {0.10f, 0.15f, 0.20f, 0.25f, 0.30f, 0.35f, 0.40f,
                  0.50f, 0.60f, 0.80f, 1.00f, 1.20f, 1.50f, 1.80f,
                  2.00f, 2.50f, 3.00f};
    int n_sigma = (int)(sizeof(sigmas) / sizeof(sigmas[0]));

    int Ns[2] = {5, 100};

    printf("N,sigma,SNR_dB,BER,BLER\n");
    for (int ni = 0; ni < 2; ni++) {
        int N = Ns[ni];
        for (int si = 0; si < n_sigma; si++) {
            float sigma = sigmas[si];
            // P_s ≈ 0.5 для NRZ 0/1 → SNR_dB = 10·log10(0.5/σ²)
            double snr_db = 10.0 * log10(0.5 / ((double)sigma * sigma));

            long long total_err = 0, total_bits_all = 0;
            int bad = 0;

            for (int r = 0; r < NUM_RUNS; r++) {
                int eb = 0;
                int ok = run_once(N, sigma, seq,
                                  (const uint8_t *)payload, len_data,
                                  crc_tx, total_bits, &eb);
                total_err      += eb;
                total_bits_all += total_bits;
                if (!ok) bad++;
            }

            double ber  = (double)total_err / (double)total_bits_all;
            double bler = (double)bad / (double)NUM_RUNS;
            printf("%d,%.3f,%.2f,%.6e,%.4f\n", N, sigma, snr_db, ber, bler);
            fflush(stdout);
        }
    }

    free(seq);
    return 0;
}