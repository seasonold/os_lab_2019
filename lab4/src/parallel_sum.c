#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#include "utils.h" // Для функции GenerateArray

struct SumArgs {
  int *array;
  int begin;
  int end;
};

int Sum(const struct SumArgs *args) {
  int sum = 0;
  for (int i = args->begin; i < args->end; i++) {
    sum += args->array[i];
  }
  return sum;
}

void *ThreadSum(void *args) {
  struct SumArgs *sum_args = (struct SumArgs *)args;
  return (void *)(size_t)Sum(sum_args);
}

int main(int argc, char **argv) {
  uint32_t threads_num = 1;
  uint32_t array_size = 1000;
  uint32_t seed = 0;

  // Парсинг аргументов
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--threads_num") == 0 && i + 1 < argc) {
      threads_num = (uint32_t)atoi(argv[++i]);
    } else if (strcmp(argv[i], "--array_size") == 0 && i + 1 < argc) {
      array_size = (uint32_t)atoi(argv[++i]);
    } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
      seed = (uint32_t)atoi(argv[++i]);
    }
  }

  int *array = malloc(sizeof(int) * array_size);
  if (!array) {
    perror("malloc");
    return 1;
  }

  // Генерация ДО замера времени
  GenerateArray(array, array_size, seed);

  pthread_t threads[threads_num];
  struct SumArgs args[threads_num];

  // Разбиение массива на части
  uint32_t chunk = array_size / threads_num;
  uint32_t remainder = array_size % threads_num;
  uint32_t offset = 0;
  
  for (uint32_t i = 0; i < threads_num; i++) {
    args[i].array = array;
    args[i].begin = offset;
    offset += chunk + (i < remainder ? 1 : 0);
    args[i].end = offset;
  }

  // НАЧАЛО ЗАМЕРА ВРЕМЕНИ
  struct timespec start, end;
  clock_gettime(CLOCK_MONOTONIC, &start);

  for (uint32_t i = 0; i < threads_num; i++) {
    if (pthread_create(&threads[i], NULL, ThreadSum, (void *)&args[i])) {
      printf("Error: pthread_create failed!\n");
      free(array);
      return 1;
    }
  }

  int total_sum = 0;
  for (uint32_t i = 0; i < threads_num; i++) {
    int sum = 0;
    pthread_join(threads[i], (void **)&sum);
    total_sum += sum;
  }

  clock_gettime(CLOCK_MONOTONIC, &end);
  // КОНЕЦ ЗАМЕРА ВРЕМЕНИ

  double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

  free(array);
  printf("Total: %d\n", total_sum);
  printf("Time: %.6f sec\n", elapsed);
  return 0;
}