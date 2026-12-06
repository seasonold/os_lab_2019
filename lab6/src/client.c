#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "common.h"

#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <pthread.h>

struct Server {
  char ip[255];
  int port;
};

struct ClientTask {
  struct Server server;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
};

bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  unsigned long long i = strtoull(str, &end, 10);
  if (errno == ERANGE) { fprintf(stderr, "Out of uint64_t range: %s\n", str); return false; }
  if (errno != 0) return false;
  *val = i;
  return true;
}

void *ThreadServerTask(void *args) {
  struct ClientTask *task = (struct ClientTask *)args;
  
  struct hostent *hostname = gethostbyname(task->server.ip);
  if (hostname == NULL) {
    fprintf(stderr, "gethostbyname failed with %s\n", task->server.ip);
    pthread_exit(NULL);
  }

  struct sockaddr_in server_addr;
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(task->server.port);
  server_addr.sin_addr.s_addr = *((unsigned long *)hostname->h_addr);

  int sck = socket(AF_INET, SOCK_STREAM, 0);
  if (sck < 0) { perror("Socket creation failed"); pthread_exit(NULL); }

  if (connect(sck, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
    perror("Connection failed"); close(sck); pthread_exit(NULL);
  }

  char task_data[sizeof(uint64_t) * 3];
  memcpy(task_data, &task->begin, sizeof(uint64_t));
  memcpy(task_data + sizeof(uint64_t), &task->end, sizeof(uint64_t));
  memcpy(task_data + 2 * sizeof(uint64_t), &task->mod, sizeof(uint64_t));

  if (send(sck, task_data, sizeof(task_data), 0) < 0) {
    perror("Send failed"); close(sck); pthread_exit(NULL);
  }

  uint64_t response = 0;
  if (recv(sck, &response, sizeof(response), 0) < 0) {
    perror("Receive failed"); close(sck); pthread_exit(NULL);
  }

  task->result = response;
  close(sck);
  return NULL;
}

int main(int argc, char **argv) {
  uint64_t k = 0;
  uint64_t mod = 0;
  char servers_file[255] = {'\0'};

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};
    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);
    if (c == -1) break;

    switch (c) {
    case 0:
      switch (option_index) {
      case 0: ConvertStringToUI64(optarg, &k); break;
      case 1: ConvertStringToUI64(optarg, &mod); break;
      case 2: strncpy(servers_file, optarg, sizeof(servers_file) - 1); break;
      }
      break;
    case '?': printf("Arguments error\n"); break;
    }
  }

  if (k == 0 || mod == 0 || !strlen(servers_file)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n", argv[0]);
    return 1;
  }

  FILE *f = fopen(servers_file, "r");
  if (!f) { perror("fopen"); return 1; }

  struct Server servers[255];
  int servers_num = 0;
  char line[255];
  while (fgets(line, sizeof(line), f) && servers_num < 255) {
    char *colon = strchr(line, ':');
    if (colon) {
      *colon = '\0';
      strncpy(servers[servers_num].ip, line, sizeof(servers[servers_num].ip) - 1);
      servers[servers_num].port = atoi(colon + 1);
      servers_num++;
    }
  }
  fclose(f);

  if (servers_num == 0) { fprintf(stderr, "No servers found in file\n"); return 1; }

  pthread_t threads[servers_num];
  struct ClientTask tasks[servers_num];

  uint64_t chunk = k / servers_num;
  uint64_t rem = k % servers_num;
  uint64_t current = 1;

  for (int i = 0; i < servers_num; i++) {
    tasks[i].server = servers[i];
    tasks[i].begin = current;
    current += chunk + ((uint64_t)i < rem ? 1 : 0);
    tasks[i].end = current - 1;
    tasks[i].mod = mod;
    tasks[i].result = 1;

    if (pthread_create(&threads[i], NULL, ThreadServerTask, &tasks[i])) {
      fprintf(stderr, "Error: pthread_create failed!\n"); return 1;
    }
  }

  uint64_t final_answer = 1;
  for (int i = 0; i < servers_num; i++) {
    pthread_join(threads[i], NULL);
    final_answer = MultModulo(final_answer, tasks[i].result, mod);
  }

  printf("answer: %lu\n", (unsigned long)final_answer);
  return 0;
}