
# Readers-Writers Problem Simulation in C 
=============================================
Bu projede klasik **Readers-Writers senkronizasyon problemi**,  
C dili ve POSIX Threads (`pthread`) kullanılarak implemente edilmiştir.

Amaç:
- concurrent çalışan thread yapısını anlamak
- reader/writer senkronizasyonunu sağlamak
- deadlock ve starvation problemlerini gözlemlemek
- rwlock ve condition variable kullanımını uygulamalı göstermek

---
# Programlama Dili ve Sürüm

- C
- GCC 16.1.0
- POSIX Threads (pthread)

---

# Gerekli Bağımlılıklar

- GCC Compiler
- pthread library

---

# Derleme Komutu

```bash
gcc src/main.c -o readers_writers.exe -pthread
```

---

# Çalıştırma Komutu

```bash
./readers_writers.exe
```

---

# Bilinen Sorunlar

- Stress test sırasında yoğun thread çıktısı nedeniyle terminal çıktısı uzun sürebilir.
- Intentional deadlock demo dosyası bilinçli olarak kilitlenme davranışı göstermektedir.
# Problem Tanımı

Readers-Writers problemi, işletim sistemlerinde ve concurrent programming alanında sık kullanılan klasik bir senkronizasyon problemidir.

Senaryoda:
- Reader threadleri ortak veriyi sadece okuyabilir
- Writer threadleri ortak veriyi değiştirebilir
- Aynı anda birden fazla reader çalışabilir
- Ancak writer veri yazarken başka hiçbir thread erişim sağlayamaz

Bu projede ortak veri olarak `sharedData` değişkeni kullanılmıştır.

---

# Kullanılan Yapılar

Projede aşağıdaki pthread yapıları kullanılmıştır:

| Yapı                | Amaç                          |
|---                  |                               |
| `pthread_rwlock_t`  | Reader/Writer senkronizasyonu |
| `pthread_mutex_t`   | Paylaşılan sayaçları koruma   |
| `pthread_cond_t`    | Thread bekletme/uyandırma     |
| `pthread_t`         | Concurrent thread oluşturma   |

---

# rwlock Kullanımı

Projede:

```c
pthread_rwlock_rdlock()
pthread_rwlock_wrlock()
```

fonksiyonları kullanılmıştır.

Bu yapı sayesinde:
- birden fazla reader aynı anda veri okuyabilmektedir
- writer işlemleri sırasında erişim kilitlenmektedir

---

# Condition Variable Kullanımı

Reader ve writer threadlerini koordine etmek için:

```c
pthread_cond_t canRead
pthread_cond_t canWrite
```

condition variable yapıları kullanılmıştır.

Bu yapılar sayesinde:
- threadler gerektiğinde bekletilmiş
- uygun durumda tekrar çalıştırılmıştır

---

# Deadlock Prevention

Projede writer starvation riskini azaltmak amacıyla writer öncelikli yaklaşım uygulanmıştır.

Eğer writer thread bekliyorsa yeni reader threadlerinin sisteme girişi engellenmiştir.

Bu yaklaşım sayesinde:
- writer threadlerinin sonsuz bekleme riski azaltılmıştır
- sistem daha dengeli çalışmıştır

---

# Watchdog Thread

Projeye ayrıca bir watchdog thread eklenmiştir.

Watchdog:
- sistem aktivitesini takip eder
- uzun süre işlem yapılmazsa deadlock şüphesi mesajı üretir

Bu yapı doğrudan deadlock çözmez, ancak olası kilitlenme durumlarını gözlemlemek için kullanılmıştır.

---

# Thread Yapısı

Normal test senaryosunda program:

| Thread Türü | Sayı  |
|---          |---    |
| Reader      |   4   |
| Writer      |   2   |
| Watchdog    |   1   |

olacak şekilde çalıştırılmıştır.

Toplam concurrent çalışan thread sayısı:
- 7

---

# Test Senaryoları

Projede üç farklı test uygulanmıştır.

## 1. Normal Test

```c
#define READER_COUNT 4
#define WRITER_COUNT 2
#define LOOP_COUNT 4
```

Bu testte:
- reader ve writer threadlerinin normal koşullarda çalışması gözlemlenmiştir
- deadlock oluşmamıştır
- sharedData doğru şekilde güncellenmiştir

---

## 2. Boundary Test

```c
#define READER_COUNT 1
#define WRITER_COUNT 1
#define LOOP_COUNT 2
```

Bu testte:
- minimum thread yapısıyla sistem davranışı incelenmiştir
- veri tutarlılığı korunmuştur

---

## 3. Stress Test

```c
#define READER_COUNT 15
#define WRITER_COUNT 10
#define LOOP_COUNT 10
```

Bu testte:
- yüksek thread yoğunluğu oluşturulmuştur
- yoğun bekleme durumları gözlemlenmiştir
- synchronization mekanizmaları zorlanmıştır

Sonuç olarak:
- deadlock oluşmamıştır
- race condition gözlemlenmemiştir
- sistem çalışmasını başarıyla tamamlamıştır

---

# Intentional Deadlock Demo

Projeye ek olarak deadlock davranışını göstermek amacıyla ayrı bir demo hazırlanmıştır.

Bu senaryoda:
- iki thread mutex yapılarını ters sırayla kilitlemektedir
- circular wait durumu oluşturulmaktadır

Watchdog thread:
- belirli süre boyunca ilerleme olmadığını tespit edip
- deadlock şüphesi mesajı üretmektedir

Bu demo eğitim ve gözlem amaçlı hazırlanmıştır.

---

# Derleme

```bash
gcc src/main.c -o readers_writers.exe -pthread
```

---

# Çalıştırma

```bash
./readers_writers.exe
```

---

# Örnek Çıktı

```text
Reader 1 okudu. Ortak veri = 100
Reader 2 okudu. Ortak veri = 100
Writer 1 bekliyor...
Writer 1 yazdi. Yeni ortak veri = 110
```

---

# Proje Yapısı

```text
pthread-readers-writers-c
│
├── src
│   ├── main.c
│   └── deadlock_demo.c
│
├── tests
│   ├── normal_test.txt
│   ├── boundary_test.txt
│   └── stress_test.txt
│
├── screenshots
│
└── README.md
```

---

# Kullanılan Teknolojiler

- C
- POSIX Threads (pthread)
- rwlock
- mutex
- condition variables
- concurrent programming

---

# Geliştirici

Zeynep Demireriden  1230606003
Computer Engineering Student 