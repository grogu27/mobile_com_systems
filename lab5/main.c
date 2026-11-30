#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 34          // Длина исходных данных: 20 + 14
#define CRC_LEN 7     // Длина CRC: n - 1
#define TEST_N 250    // Длина тестового пакета

// Порождающий полином для 14 варианта:
// G(x) = x^7 + x^6 + x^3 + x^2 + x
// Двоичное представление: 11001110
const char *POLY = "11001110";

// Функция вычисления CRC
void calculate_crc(const char *data, char *crc_out) {
    size_t data_len = strlen(data);
    size_t len = data_len + CRC_LEN;

    char *temp = malloc(len + 1);

    if (temp == NULL) {
        perror("Ошибка выделения памяти");
        exit(EXIT_FAILURE);
    }

    // Копируем исходные данные
    strcpy(temp, data);

    // Добавляем CRC_LEN нулей
    for (int i = 0; i < CRC_LEN; i++) {
        temp[data_len + i] = '0';
    }

    temp[len] = '\0';

    // Двоичное деление с использованием XOR
    for (size_t i = 0; i < data_len; i++) {
        if (temp[i] == '1') {
            for (int j = 0; j < CRC_LEN + 1; j++) {
                temp[i + j] =
                    (temp[i + j] == POLY[j]) ? '0' : '1';
            }
        }
    }

    // Получаем остаток от деления
    strncpy(crc_out, temp + data_len, CRC_LEN);
    crc_out[CRC_LEN] = '\0';

    free(temp);
}

// Функция проверки пакета на приемной стороне
// Возвращает:
// 0 - ошибок нет
// 1 - обнаружена ошибка
int check_crc(const char *packet) {
    size_t len = strlen(packet);

    if (len < CRC_LEN + 1) {
        return 1;
    }

    char *temp = malloc(len + 1);

    if (temp == NULL) {
        perror("Ошибка выделения памяти");
        exit(EXIT_FAILURE);
    }

    strcpy(temp, packet);

    // Деление принятого пакета на порождающий полином
    for (size_t i = 0; i <= len - (CRC_LEN + 1); i++) {
        if (temp[i] == '1') {
            for (int j = 0; j < CRC_LEN + 1; j++) {
                temp[i + j] =
                    (temp[i + j] == POLY[j]) ? '0' : '1';
            }
        }
    }

    // Проверяем остаток от деления
    int error = 0;

    for (size_t i = len - CRC_LEN; i < len; i++) {
        if (temp[i] == '1') {
            error = 1;
            break;
        }
    }

    free(temp);

    return error;
}

// Функция вывода битовой строки
void print_bits(const char *str) {
    size_t len = strlen(str);

    for (size_t i = 0; i < len; i++) {
        printf("%c", str[i]);

        if ((i + 1) % 8 == 0) {
            printf(" ");
        }
    }

    printf("\n");
}

// Функция генерации случайной битовой последовательности
void generate_data(char *data, int len) {
    for (int i = 0; i < len; i++) {
        data[i] = (rand() % 2) ? '1' : '0';
    }

    data[len] = '\0';
}

int main() {
    srand((unsigned int)time(NULL));

    // ==========================================
    // ПУНКТЫ 1, 2, 3
    // Генерация данных N = 34 и вычисление CRC
    // ==========================================

    char data[N + 1];

    generate_data(data, N);

    printf("========================================\n");
    printf("       ПУНКТЫ 1, 2, 3\n");
    printf("========================================\n");

    printf("Исходные данные (%d бит):\n", N);
    print_bits(data);

    // Вычисление CRC
    char crc[CRC_LEN + 1];

    calculate_crc(data, crc);

    printf("\nВычисленный CRC (%d бит): %s\n", CRC_LEN, crc);

    // Формирование пакета данных + CRC
    char packet[N + CRC_LEN + 1];

    strcpy(packet, data);
    strcat(packet, crc);

    printf("\nПереданный пакет (%d бит):\n", N + CRC_LEN);
    print_bits(packet);

    // Проверка пакета на приемной стороне
    if (check_crc(packet)) {
        printf("\nОшибка при передаче!\n");
    } else {
        printf("\nПакет передан без ошибок.\n");
        printf("Остаток CRC: 0000000\n");
    }

    // ==========================================
    // ПУНКТ 4
    // Генерация данных N = 250 и вычисление CRC
    // ==========================================

    printf("\n========================================\n");
    printf("       ПУНКТ 4: ТЕСТ С N = 250\n");
    printf("========================================\n");

    char test_data[TEST_N + 1];

    generate_data(test_data, TEST_N);

    printf("Исходные данные (%d бит):\n", TEST_N);
    print_bits(test_data);

    // Вычисление CRC
    char test_crc[CRC_LEN + 1];

    calculate_crc(test_data, test_crc);

    printf("\nВычисленный CRC (%d бит): %s\n",
           CRC_LEN, test_crc);

    // Формирование тестового пакета
    char test_packet[TEST_N + CRC_LEN + 1];

    strcpy(test_packet, test_data);
    strcat(test_packet, test_crc);

    int total_packet_len = TEST_N + CRC_LEN;

    printf("\nПереданный пакет (%d бит):\n", total_packet_len);
    print_bits(test_packet);

    // Проверка пакета на приемной стороне
    if (check_crc(test_packet)) {
        printf("\nОшибка при передаче!\n");
    } else {
        printf("\nПакет передан без ошибок.\n");
        printf("Остаток CRC: 0000000\n");
    }

    // ==========================================
    // ПУНКТ 5
    // Проверка обнаружения одиночных ошибок
    // ==========================================

    printf("\n========================================\n");
    printf("       ПУНКТ 5: ПРОВЕРКА ОШИБОК\n");
    printf("========================================\n");

    int detected = 0;
    int not_detected = 0;

    // Искажаем по одному биту в каждой итерации
    for (int i = 0; i < total_packet_len; i++) {

        // Создаем копию исходного пакета
        char corrupted[TEST_N + CRC_LEN + 1];

        strcpy(corrupted, test_packet);

        // Инвертируем i-й бит
        corrupted[i] =
            (corrupted[i] == '0') ? '1' : '0';

        // Проверяем искаженный пакет
        if (check_crc(corrupted)) {
            detected++;
        } else {
            not_detected++;
        }
    }

    // Вывод результатов проверки
    printf("Всего итераций: %d\n", total_packet_len);

    printf("Обнаружено ошибок: %d\n", detected);

    printf("НЕ обнаружено ошибок: %d\n", not_detected);

    printf("\n========================================\n");
    printf("              РЕЗУЛЬТАТ\n");
    printf("========================================\n");

    if (detected == total_packet_len) {
        printf("Все одиночные ошибки успешно обнаружены!\n");
    } else {
        printf("Не все ошибки были обнаружены!\n");
    }

    printf("========================================\n");

    return 0;
}
