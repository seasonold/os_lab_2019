#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <getopt.h>
#include <signal.h>

#include "find_min_max.h"
#include "utils.h"

// --- ДОБАВЛЕНО ДЛЯ ЗАДАНИЯ 1 ---
static pid_t *child_pids = NULL;
static int num_children = 0;

static void on_alarm(int sig) {
    (void)sig;
    for (int i = 0; i < num_children; i++) {
        if (child_pids[i] > 0) {
            kill(child_pids[i], SIGKILL);
        }
    }
}
// --------------------------------

static bool write_all(int fd, const void *buffer, size_t size) {
  const char *data = buffer;
  size_t written = 0;

  while (written < size) {
    ssize_t result = write(fd, data + written, size - written);
    if (result <= 0) return false;
    written += (size_t)result;
  }
  return true;
}

static bool read_all(int fd, void *buffer, size_t size) {
  char *data = buffer;
  size_t received = 0;

  while (received < size) {
    ssize_t result = read(fd, data + received, size - received);
    if (result <= 0) return false;
    received += (size_t)result;
  }
  return true;
}

int main(int argc, char **argv) {
  int seed = -1;
  int array_size = -1;
  int pnum = -1;
  int timeout = 0; // --- ДОБАВЛЕНО ДЛЯ ЗАДАНИЯ 1 ---
  bool with_files = false;

  while (true) {
    static struct option options[] = {
        {"seed", required_argument, 0, 0},
        {"array_size", required_argument, 0, 0},
        {"pnum", required_argument, 0, 0},
        {"timeout", required_argument, 0, 0}, // --- ДОБАВЛЕНО ---
        {"by_files", no_argument, 0, 'f'},
        {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "f", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 0:
        switch (option_index) {
          case 0:
            seed = atoi(optarg);
            if (seed < 0) {
              fprintf(stderr, "Seed must be non-negative\n");
              return 1;
            }
            break;
          case 1:
            array_size = atoi(optarg);
            if (array_size <= 0) {
              fprintf(stderr, "Array size must be positive\n");
              return 1;
            }
            break;
          case 2:
            pnum = atoi(optarg);
            if (pnum <= 0) {
              fprintf(stderr, "Process number must be positive\n");
              return 1;
            }
            break;
          case 3: // --- ДОБАВЛЕНО ДЛЯ ЗАДАНИЯ 1 ---
            timeout = atoi(optarg);
            if (timeout < 0) {
              fprintf(stderr, "Timeout must be non-negative\n");
              return 1;
            }
            break;
          default:
            fprintf(stderr, "Unknown option\n");
            return 1;
        }
        break;

      case 'f':
        with_files = true;
        break;

      case '?':
        fprintf(stderr, "Unknown argument\n");
        return 1;
      default:
        fprintf(stderr, "getopt error\n");
        return 1;
    }
  }

  if (optind < argc) {
    fprintf(stderr, "Unexpected argument: %s\n", argv[optind]);
    return 1;
  }

  if (seed < 0 || array_size <= 0 || pnum <= 0) {
    fprintf(stderr,
            "Usage: %s --seed NUM --array_size NUM --pnum NUM [--timeout NUM] [--by_files]\n",
            argv[0]);
    return 1;
  }

  int *array = malloc(sizeof(int) * (size_t)array_size);
  if (array == NULL) {
    perror("malloc");
    return 1;
  }

  GenerateArray(array, array_size, seed);

  int (*pipes)[2] = NULL;
  pid_t *children = malloc(sizeof(pid_t) * (size_t)pnum);

  if (children == NULL) {
    perror("malloc");
    free(array);
    return 1;
  }

  if (!with_files) {
    pipes = malloc(sizeof(int[2]) * (size_t)pnum);
    if (pipes == NULL) {
      perror("malloc");
      free(children);
      free(array);
      return 1;
    }
    for (int i = 0; i < pnum; i++) {
      if (pipe(pipes[i]) == -1) {
        perror("pipe");
        for (int j = 0; j < i; j++) {
          close(pipes[j][0]);
          close(pipes[j][1]);
        }
        free(pipes);
        free(children);
        free(array);
        return 1;
      }
    }
  }

  // --- ДОБАВЛЕНО ДЛЯ ЗАДАНИЯ 1 ---
  if (timeout > 0) {
    signal(SIGALRM, on_alarm);
    alarm(timeout);
  }
  child_pids = malloc(sizeof(pid_t) * (size_t)pnum);
  num_children = 0;
  // --------------------------------

  struct timeval start_time;
  gettimeofday(&start_time, NULL);

  int active_child_processes = 0;
  pid_t parent_pid = getpid();

  for (int i = 0; i < pnum; i++) {
    pid_t child_pid = fork();

    if (child_pid == -1) {
      perror("fork");
      for (int j = 0; j < active_child_processes; j++) {
        waitpid(children[j], NULL, 0);
      }
      if (pipes != NULL) {
        for (int j = 0; j < pnum; j++) {
          close(pipes[j][0]);
          close(pipes[j][1]);
        }
      }
      free(pipes);
      free(children);
      free(array);
      free(child_pids);
      return 1;
    }

    if (child_pid == 0) {
      unsigned int begin = (unsigned int)((long long)array_size * i / pnum);
      unsigned int end = (unsigned int)((long long)array_size * (i + 1) / pnum);
      struct MinMax local_min_max = GetMinMax(array, begin, end);

      if (with_files) {
        char filename[128];
        snprintf(filename, sizeof(filename), "/tmp/minmax_%ld_%d.txt", (long)parent_pid, i);
        FILE *file = fopen(filename, "w");
        if (file == NULL) {
          perror("fopen");
          _exit(1);
        }
        fprintf(file, "%d %d\n", local_min_max.min, local_min_max.max);
        fclose(file);
      } else {
        for (int j = 0; j < pnum; j++) {
          close(pipes[j][0]);
          if (j != i) close(pipes[j][1]);
        }
        bool success = write_all(pipes[i][1], &local_min_max, sizeof(local_min_max));
        close(pipes[i][1]);
        if (!success) _exit(1);
      }
      _exit(0);
    }

    children[i] = child_pid;
    child_pids[num_children++] = child_pid; // --- ДОБАВЛЕНО ---
    active_child_processes++;
  }

  if (pipes != NULL) {
    for (int i = 0; i < pnum; i++) {
      close(pipes[i][1]);
    }
  }

  // --- ИЗМЕНЕНО ДЛЯ ЗАДАНИЯ 1 (WNOHANG) ---
  while (active_child_processes > 0) {
    int status;
    pid_t result = waitpid(-1, &status, WNOHANG);
    if (result > 0) {
      active_child_processes--;
    } else if (result == -1) {
      if (active_child_processes > 0) perror("waitpid");
      break;
    } else {
      // result == 0: дети еще работают. Ждем немного, чтобы не грузить CPU
      usleep(10000); 
    }
  }
  alarm(0); // Отменяем будильник, если успели
  // ----------------------------------------

  struct MinMax min_max;
  min_max.min = INT_MAX;
  min_max.max = INT_MIN;
  bool results_ok = true;

  for (int i = 0; i < pnum; i++) {
    struct MinMax local_min_max;

    if (with_files) {
      char filename[128];
      snprintf(filename, sizeof(filename), "/tmp/minmax_%ld_%d.txt", (long)parent_pid, i);
      FILE *file = fopen(filename, "r");
      
      if (file == NULL) {
        // Если файла нет, значит процесс убили до того, как он его создал
        results_ok = false;
        continue;
      }

      if (fscanf(file, "%d %d", &local_min_max.min, &local_min_max.max) != 2) {
        fprintf(stderr, "Cannot read child result\n");
        results_ok = false;
      }
      fclose(file);
      remove(filename);
    } else {
      if (!read_all(pipes[i][0], &local_min_max, sizeof(local_min_max))) {
        // Если не смогли прочитать из пайпа (процесс убит)
        results_ok = false;
        close(pipes[i][0]);
        continue;
      }
      close(pipes[i][0]);
    }

    if (local_min_max.min < min_max.min) min_max.min = local_min_max.min;
    if (local_min_max.max > min_max.max) min_max.max = local_min_max.max;
  }

  struct timeval finish_time;
  gettimeofday(&finish_time, NULL);
  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(pipes);
  free(children);
  free(array);
  free(child_pids); // --- ДОБАВЛЕНО ---

  if (!results_ok) {
    fprintf(stderr, "Some child results could not be collected (maybe killed by timeout)\n");
    return 1;
  }

  printf("Min: %d\n", min_max.min);
  printf("Max: %d\n", min_max.max);
  printf("Elapsed time: %fms\n", elapsed_time);

  return 0;
}