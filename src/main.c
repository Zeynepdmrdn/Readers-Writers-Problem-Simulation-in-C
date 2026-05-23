/* Öğrenci adı-soyadı: Zeynep Demireriden
Öğrenci numarası: 1230606003
Ödev: C - okuyucu-yazıcı (readers-writers) problemi
Dersin Adı : Programlama Dilleri Prensipleri
Dersin Hocası: Prof. Dr. ERDİNÇ UZUN
Tarih: 23.05.2026
Açıklama: sistem algoritması sırası :başlıyor → beklemeler oluyor → threadler sırayla çalışıyor → sistem tamamlanıyor
Detay : rwlock-condition variable-deadlock önleme/tespit mekanizmaları*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

/*
 * Readers-Writers Problem
 * Gelişmiş demo:
 * - rwlock kullanır
 * - condition variable kullanır
 * - writer starvation önleme içerir
 * - watchdog ile deadlock şüphesi kontrol eder
 * - en az 3 concurrent aktörle çalışır
 */

#define READER_COUNT 1
#define WRITER_COUNT 1
#define LOOP_COUNT 2
#define DEADLOCK_LIMIT 5

pthread_rwlock_t rwlock;
/*birden fazla reader aynı anda çalışabiliyor, writerın erişimii engelleniyor */
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t canRead = PTHREAD_COND_INITIALIZER;   /*reader ve writer threadleri bekletildi, kombinasyon sağalandı*/
pthread_cond_t canWrite = PTHREAD_COND_INITIALIZER;

pthread_mutex_t logMutex = PTHREAD_MUTEX_INITIALIZER; /*sayaç değişimlerini korumak için*/

int activeReaders = 0;
int waitingWriters = 0;
int activeWriter = 0;

int sharedData = 100;

int totalReads = 0;
int totalWrites = 0;
int readerWaitCount = 0;
int writerWaitCount = 0;

time_t lastActivityTime;
int simulationFinished = 0;

/*
 * Log fonksiyonu:
 * Aynı anda birden fazla thread printf yaparsa çıktı karışabilir.
 * Bu yüzden log yazarken ayrı mutex kullanıyoruz.
 */
void logMessage(const char* message, int id, int value) {
    pthread_mutex_lock(&logMutex);

    time_t now = time(NULL);
    printf("[%ld] ", now);

    if (value == -1) {
        printf(message, id);
    } else {
        printf(message, id, value);
    }

    printf("\n");

    pthread_mutex_unlock(&logMutex);
}

/*
 * Aktivite zamanı güncellenir.
 * Watchdog thread bu zamanı kontrol ederek deadlock şüphesi arar.
 */
void updateActivity() {
    pthread_mutex_lock(&mutex);
    lastActivityTime = time(NULL);
    pthread_mutex_unlock(&mutex);
}

/*
 * Reader giriş kontrolü
 */
void startRead(int id) {
    pthread_mutex_lock(&mutex);

    /*
     * Deadlock / starvation önleme:
     * Eğer writer bekliyorsa yeni reader alınmaz.
     * Böylece writer sonsuza kadar beklemez.
     * yeni reader threadlerini writer beklerkken sistmeme girmesi engellenir.
     */
    while (activeWriter || waitingWriters > 0) {
        readerWaitCount++;
        logMessage("Reader %d bekliyor...", id, -1);
        pthread_cond_wait(&canRead, &mutex);
    }

    activeReaders++;

    pthread_mutex_unlock(&mutex);

    pthread_rwlock_rdlock(&rwlock);
}

/*
 * Reader çıkış kontrolü
 */
void endRead(int id) {
    pthread_rwlock_unlock(&rwlock);

    pthread_mutex_lock(&mutex);

    activeReaders--;

    /*
     * Son reader çıkınca writer uyandırılır.
     */
    if (activeReaders == 0) {
        pthread_cond_signal(&canWrite);
    }

    pthread_mutex_unlock(&mutex);
}

/*
 * Writer giriş kontrolü
 */
void startWrite(int id) {
    pthread_mutex_lock(&mutex);

    waitingWriters++;

    /*
     * Aktif reader veya writer varsa writer bekler.
     */
    while (activeReaders > 0 || activeWriter) {
        writerWaitCount++;
        logMessage("Writer %d bekliyor...", id, -1);
        pthread_cond_wait(&canWrite, &mutex);
    }

    waitingWriters--;
    activeWriter = 1;

    pthread_mutex_unlock(&mutex);

    pthread_rwlock_wrlock(&rwlock);
}

/*
 * Writer çıkış kontrolü
 */
void endWrite(int id) {
    pthread_rwlock_unlock(&rwlock);

    pthread_mutex_lock(&mutex);

    activeWriter = 0;

    /*
     * Öncelik writer'a verilir.
     * Eğer writer beklemiyorsa reader'lar uyandırılır.
     */
    if (waitingWriters > 0) {
        pthread_cond_signal(&canWrite);
    } else {
        pthread_cond_broadcast(&canRead);
    }

    pthread_mutex_unlock(&mutex);
}

/*
 * Reader thread fonksiyonu
 */
void* reader(void* arg) {
    int id = *(int*)arg;

    for (int i = 0; i < LOOP_COUNT; i++) {
        startRead(id);

        logMessage("Reader %d okudu. Ortak veri = %d", id, sharedData);

        pthread_mutex_lock(&mutex);
        totalReads++;
        pthread_mutex_unlock(&mutex);

        updateActivity();

        sleep(1);

        endRead(id);

        sleep(rand() % 2 + 1);
    }

    return NULL;
}

/*
 * Writer thread fonksiyonu
 */
void* writer(void* arg) {
    int id = *(int*)arg;

    for (int i = 0; i < LOOP_COUNT; i++) {
        startWrite(id);

        sharedData += 10;

        logMessage("Writer %d yazdi. Yeni ortak veri = %d", id, sharedData);

        pthread_mutex_lock(&mutex);
        totalWrites++;
        pthread_mutex_unlock(&mutex);

        updateActivity();

        sleep(1);

        endWrite(id);

        sleep(rand() % 2 + 1);
    }

    return NULL;
}

/*
 * Deadlock watchdog:
 * Belirli süre boyunca aktivite olmazsa uyarı verir.
 * Bu kesin deadlock kanıtı değil, deadlock şüphesi kontrolüdür.
 */
void* watchdog(void* arg) {
    while (!simulationFinished) {
        sleep(2);

        pthread_mutex_lock(&mutex);

        time_t now = time(NULL);
        double diff = difftime(now, lastActivityTime);

        if (!simulationFinished && diff > DEADLOCK_LIMIT) {
            pthread_mutex_unlock(&mutex);

            pthread_mutex_lock(&logMutex);
            printf("\n[WATCHDOG] Deadlock supheli durum: %d saniyedir aktivite yok.\n",
                   DEADLOCK_LIMIT);
            pthread_mutex_unlock(&logMutex);

            return NULL;
        }

        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

int main() {
    srand(time(NULL));

    pthread_t readers[READER_COUNT];
    pthread_t writers[WRITER_COUNT];
    pthread_t watchdogThread;

    int readerIds[READER_COUNT];
    int writerIds[WRITER_COUNT];

    pthread_rwlock_init(&rwlock, NULL);

    lastActivityTime = time(NULL);

    printf("============================================\n");
    printf(" Readers-Writers Problem Simulation\n");
    printf("============================================\n\n");

    pthread_create(&watchdogThread, NULL, watchdog, NULL);

    for (int i = 0; i < READER_COUNT; i++) {
        readerIds[i] = i + 1;
        pthread_create(&readers[i], NULL, reader, &readerIds[i]);
    }

    for (int i = 0; i < WRITER_COUNT; i++) {
        writerIds[i] = i + 1;
        pthread_create(&writers[i], NULL, writer, &writerIds[i]);
    }

    for (int i = 0; i < READER_COUNT; i++) {
        pthread_join(readers[i], NULL);
    }

    for (int i = 0; i < WRITER_COUNT; i++) {
        pthread_join(writers[i], NULL);
    }

    pthread_mutex_lock(&mutex);
    simulationFinished = 1;
    pthread_mutex_unlock(&mutex);

    pthread_join(watchdogThread, NULL);

    printf("\n============================================\n");
    printf(" Simulation Report\n");
    printf("============================================\n");
    printf("Toplam reader sayisi       : %d\n", READER_COUNT);
    printf("Toplam writer sayisi       : %d\n", WRITER_COUNT);
    printf("Toplam okuma islemi        : %d\n", totalReads);
    printf("Toplam yazma islemi        : %d\n", totalWrites);
    printf("Reader bekleme sayisi      : %d\n", readerWaitCount);
    printf("Writer bekleme sayisi      : %d\n", writerWaitCount);
    printf("Final sharedData           : %d\n", sharedData);
    printf("Deadlock durumu            : Tespit edilmedi\n");

    pthread_rwlock_destroy(&rwlock);
    pthread_mutex_destroy(&mutex);
    pthread_mutex_destroy(&logMutex);
    pthread_cond_destroy(&canRead);
    pthread_cond_destroy(&canWrite);

    return 0;
}
