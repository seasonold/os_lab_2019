#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
long long result = 1; // Глобальная переменная для итогового результата
int mod_val = 1;      // Модуль

// Структура для передачи аргументов в поток
struct FactArgs {
    int begin;
    int end;
};

// Функция, которую выполняет каждый поток
void *ThreadFactorial(void *args) {
    struct FactArgs *fargs = (struct FactArgs *)args;
    long long local_prod = 1;

    // Считаем произведение чисел в своем диапазоне [begin; end]
    for (int i = fargs->begin; i <= fargs->end; i++) {
        // Берем модуль на каждом шаге, чтобы не было переполнения
        local_prod = (local_prod * i) % mod_val;
    }

    // КРИТИЧЕСКАЯ СЕКЦИЯ: обновляем общий результат под защитой мьютекса
    pthread_mutex_lock(&mutex);
    result = (result * local_prod) % mod_val;
    pthread_mutex_unlock(&mutex);

    return NULL;
}

int main(int argc, char **argv) {
    int k = 0, pnum = 1, mod = 1;

    // Настройка парсинга аргументов командной строки
    static struct option options[] = {
        {"k", required_argument, 0, 'k'},
        {"pnum", required_argument, 0, 'p'},
        {"mod", required_argument, 0, 'm'},
        {0, 0, 0, 0}
    };

    int c;
    // Разбор аргументов (поддерживает и -k, и --k)
    while ((c = getopt_long(argc, argv, "k:p:m:", options, NULL)) != -1) {
        switch (c) {
            case 'k': k = atoi(optarg); break;
            case 'p': pnum = atoi(optarg); break;
            case 'm': mod = atoi(optarg); break;
            default:
                fprintf(stderr, "Usage: %s -k <num> --pnum=<num> --mod=<num>\n", argv[0]);
                return 1;
        }
    }

    // Проверка на корректность ввода
    if (k <= 0 || pnum <= 0 || mod <= 0) {
        fprintf(stderr, "Error: arguments must be positive.\n");
        return 1;
    }

    mod_val = mod;
    pthread_t threads[pnum];
    struct FactArgs args[pnum];

    // Разбиваем число k на примерно равные части для каждого потока
    int chunk = k / pnum;
    int remainder = k % pnum;
    int offset = 1;

    for (int i = 0; i < pnum; i++) {
        args[i].begin = offset;
        // Добавляем 1 к размеру куска, если есть остаток
        offset += chunk + (i < remainder ? 1 : 0);
        args[i].end = offset - 1;
        
        // Защита на случай, если потоков больше, чем само число k
        if (args[i].begin > args[i].end) {
            args[i].begin = 1;
            args[i].end = 0; // Цикл не выполнится, произведение останется 1
        }

        // Создаем поток
        pthread_create(&threads[i], NULL, ThreadFactorial, &args[i]);
    }

    // Ждем завершения всех потоков
    for (int i = 0; i < pnum; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Factorial %d! mod %d = %lld\n", k, mod, result);
    return 0;
}