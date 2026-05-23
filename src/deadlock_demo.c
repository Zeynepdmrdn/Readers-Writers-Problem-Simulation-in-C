#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_mutex_t lockA = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t lockB = PTHREAD_MUTEX_INITIALIZER;

void* thread1(void* arg) {
    pthread_mutex_lock(&lockA);
    printf("Thread 1: lockA alindi.\n");

    sleep(1);

    printf("Thread 1: lockB bekleniyor...\n");
    pthread_mutex_lock(&lockB);

    pthread_mutex_unlock(&lockB);
    pthread_mutex_unlock(&lockA);

    return NULL;
}

void* thread2(void* arg) {
    pthread_mutex_lock(&lockB);
    printf("Thread 2: lockB alindi.\n");

    sleep(1);

    printf("Thread 2: lockA bekleniyor...\n");
    pthread_mutex_lock(&lockA);

    pthread_mutex_unlock(&lockA);
    pthread_mutex_unlock(&lockB);

    return NULL;
}

void* watchdog(void* arg) {
    sleep(5);
    printf("\n[WATCHDOG] 5 saniyedir ilerleme yok. Deadlock supheli durum tespit edildi.\n");
    return NULL;
}

int main() {
    pthread_t t1, t2, w;

    printf("Deadlock demo basladi.\n\n");

    pthread_create(&t1, NULL, thread1, NULL);
    pthread_create(&t2, NULL, thread2, NULL);
    pthread_create(&w, NULL, watchdog, NULL);

    pthread_join(w, NULL);

    printf("\nProgram bilincli olarak deadlock durumunda kalmistir.\n");
    printf("Cikmak icin CTRL + C kullanabilirsiniz.\n");

    return 0;
}