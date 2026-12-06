Задание 1

@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ for i in {1..5}; do ./src/mutex_nolock | grep "All done"; done
All done, counter = 50
All done, counter = 51
All done, counter = 50
All done, counter = 50
All done, counter = 50

@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ ./src/mutex_lock | grep "All done"
All done, counter = 100

Программа mutex.c демонстрирует работу с общей переменной common из двух потоков.

Без мьютекса (состояние гонки): Операции чтения, инкремента и записи (work = *pnum_times; work++; *pnum_times = work;) не являются атомарными. Потоки выполняются параллельно и вмешиваются в работу друг друга. Поток 1 может прочитать значение, Поток 2 прочитать это же значение, оба прибавят по единице и запишут обратно. В итоге один из инкрементов потеряется. При многократном посту программа выдает значения меньше 100.

С мьютексом: Участок кода, изменяющий общую переменную, был объявлен критической секцией. Благодаря pthread_mutex_lock и pthread_mutex_unlock, в один момент времени внутри критической секции может находиться только один поток. Остальные блокируются и ждут освобождения мьютекса. Это гарантирует, что все 100 инкрементов будут выполнены корректно, и итоговый счетчик всегда равен 100.

Задание 2

@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ gcc -Wall -Wextra -pthread -o src/factorial src/factorial.c
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ ./src/factorial -k 4 --pnum=2 --mod=10
Factorial 4! mod 10 = 4
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ ./src/factorial -k 5 --pnum=4 --mod=10
Factorial 5! mod 10 = 0
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ ./src/factorial -k 10 --pnum=3 --mod=100
Factorial 10! mod 100 = 0
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ 

Была написана программа factorial.c, которая принимает аргументы -k (число), --pnum (количество потоков) и --mod (модуль). Программа использует getopt_long для разбора аргументов.
Логика работы:
Диапазон чисел от 1 до k разбивается на pnum примерно равных частей (с учетом остатка от деления).
Каждый поток вычисляет произведение чисел в своем диапазоне. Чтобы избежать переполнения типа long long при больших k, на каждом шаге вычисляется остаток от деления на mod (local_prod = (local_prod * i) % mod_val). Это математически корректно, так как (A * B) (mod M) = ((A (mod M)) * (B (mod M))) (mod M)
Для синхронизации используется мьютекс. После вычисления локального произведения поток захватывает мьютекс, умножает глобальную переменную result на свой локальный результат (снова беря модуль) и отпускает мьютекс. Это предотвращает состояние гонки (race condition) при обновлении общего ответа.
В функции main используется pthread_join для ожидания завершения всех потоков, после чего выводится итоговый результат.

Задание 3

@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ gcc -Wall -Wextra -pthread -o src/deadlock src/deadlock.c
src/deadlock.c: In function ‘Thread1’:
src/deadlock.c: In function ‘Thread2’:

seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ ./src/deadlock
Thread 1: trying to lock mutex 1...
Thread 1: locked mutex 1
Thread 2: trying to lock mutex 2...
Thread 2: locked mutex 2
Thread 1: trying to lock mutex 2...
Thread 2: trying to lock mutex 1...

Программа deadlock.c демонстрирует ситуацию взаимной блокировки (deadlock). В программе создаются два потока и два мьютекса (mutex1 и mutex2), которые имитируют два ресурса.

Как возникает deadlock:
Поток 1 захватывает mutex1 и делает паузу.
В это время Поток 2 захватывает mutex2 и тоже делает паузу.
Проснувшись, Поток 1 пытается захватить mutex2, но он занят Потоком 2, поэтому Поток 1 блокируется и ждет.
Поток 2 пытается захватить mutex1, но он занят Потоком 1, поэтому Поток 2 тоже блокируется и ждет.
Возникает циклическое ожидание: Поток 1 ждет освобождения ресурса Потоком 2, а Поток 2 ждет освобождения ресурса Потоком 1. Оба потока блокируются навсегда, и программа зависает.

Как избежать: Чтобы предотвратить deadlock, нужно нарушить одно из условий его возникновения. Самый простой способ — упорядочить захват мьютексов. Если бы оба потока сначала захватывали mutex1, а затем mutex2, циклического ожидания бы не возникло. Также можно использовать pthread_mutex_trylock, который не блокирует поток, а возвращает ошибку, если мьютекс занят, что позволяет потоку отпустить свои ресурсы и попробовать снова позже.

Задание 4

@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ make clean
rm -f src/mutex src/factorial src/deadlock
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ make
gcc -Wall -Wextra -pthread -o src/mutex src/mutex.c
src/mutex.c: In function ‘do_one_thing’:
src/mutex.c: In function ‘do_wrap_up’:
gcc -Wall -Wextra -pthread -o src/factorial src/factorial.c
gcc -Wall -Wextra -pthread -o src/deadlock src/deadlock.c
src/deadlock.c: In function ‘Thread1’:
src/deadlock.c: In function ‘Thread2’:
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ git add .
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ git commit -m "Completed lab5: mutex, factorial, deadlock"
[master 9e4ee5b] Completed lab5: mutex, factorial, deadlock
 7 files changed, 236 insertions(+), 4 deletions(-)
 create mode 100644 lab5/Makefile
 create mode 100644 lab5/report.md
 create mode 100644 lab5/src/deadlock.c
 create mode 100644 lab5/src/factorial.c
 create mode 100755 lab5/src/mutex_lock
 create mode 100755 lab5/src/mutex_nolock
@seasonold ➜ /workspaces/os_lab_2019/lab5 (master) $ git push
Enumerating objects: 15, done.
Counting objects: 100% (15/15), done.
Delta compression using up to 2 threads
Compressing objects: 100% (11/11), done.
Writing objects: 100% (11/11), 9.26 KiB | 4.63 MiB/s, done.
Total 11 (delta 3), reused 0 (delta 0), pack-reused 0 (from 0)
remote: Resolving deltas: 100% (3/3), completed with 2 local objects.
To https://github.com/seasonold/os_lab_2019
   7a2d2d8..9e4ee5b  master -> master
