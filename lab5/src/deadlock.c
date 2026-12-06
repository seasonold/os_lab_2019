#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

// Два мьютекса (два ресурса)
pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

// Первый поток
void *Thread1(void *arg) {
    printf("Thread 1: trying to lock mutex 1...\n");
    pthread_mutex_lock(&mutex1);
    printf("Thread 1: locked mutex 1\n");
    
    sleep(1); // Пауза, чтобы второй поток успел захватить mutex2
    
    printf("Thread 1: trying to lock mutex 2...\n");
    pthread_mutex_lock(&mutex2); // ЗДЕСЬ ПОТОК 1 ЗАВИСНЕТ (ждет mutex2)
    printf("Thread 1: locked mutex 2\n");
    
    // До этого места код никогда не дойдет
    pthread_mutex_unlock(&mutex2);
    pthread_mutex_unlock(&mutex1);
    return NULL;
}

// Второй поток
void *Thread2(void *arg) {
    printf("Thread 2: trying to lock mutex 2...\n");
    pthread_mutex_lock(&mutex2);
    printf("Thread 2: locked mutex 2\n");
    
    sleep(1); // Пауза, чтобы первый поток успел захватить mutex1
    
    printf("Thread 2: trying to lock mutex 1...\n");
    pthread_mutex_lock(&mutex1); // ЗДЕСЬ ПОТОК 2 ЗАВИСНЕТ (ждет mutex1)
    printf("Thread 2: locked mutex 1\n");
    
    // До этого места код никогда не дойдет
    pthread_mutex_unlock(&mutex1);
    pthread_mutex_unlock(&mutex2);
    return NULL;
}

int main() {
    pthread_t t1, t2;
    
    pthread_create(&t1, NULL, Thread1, NULL);
    pthread_create(&t2, NULL, Thread2, NULL);
    
    // Ждем завершения потоков (но они никогда не завершатся)
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    
    printf("Finished\n");
    return 0;
}