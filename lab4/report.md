Задание 1

@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ ./src/parallel_min_max --seed 42 --array_size 1000 --pnum 2
Min: 1571326
Max: 2145078185
Elapsed time: 10.256000ms

@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ ./src/parallel_min_max --seed 42 --array_size 500000000 --pnum 4 --timeout 1
Some child results could not be collected (maybe killed by timeout)
Механизм работы:

Для создания таймера используется функция alarm(timeout), которая через заданное количество секунд посылает процессу сигнал SIGALRM.

С помощью signal(SIGALRM, on_alarm) устанавливается обработчик этого сигнала.

В глобальном массиве child_pids сохраняются PID всех созданных дочерних процессов.

Когда срабатывает SIGALRM, функция on_alarm перебирает массив child_pids и посылает каждому дочернему процессу сигнал SIGKILL с помощью системного вызова kill(), принудительно завершая их.

В родительском процессе цикл ожидания был изменен на waitpid(-1, &status, WNOHANG). Флаг WNOHANG позволяет не блокировать родителя намертво, а в цикле с задержкой (usleep) опрашивать статус завершения детей. Это необходимо, чтобы своевременно собрать статусы убитых процессов (сделать reap) и избежать появления зомби-процессов.

Если программа успевает завершиться до таймаута, вызывается alarm(0) для отмены сигнала.

Результат проверки:

Без параметра --timeout программа работает в штатном режиме, вычисляя Min и Max.

При запуске с --timeout 1 на массиве из 500 000 000 элементов (обработка занимает больше 1 секунды), программа принудительно прерывает работу. В консоль выводится сообщение об ошибке сбора результатов, так как дочерние процессы были убиты сигналом SIGKILL до того, как успели передать данные через пайпы.

Задание 2

@seasonold ➜ /workspaces/os_lab_2019 (master) $ cd lab4
@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ ./src/zombie
Parent PID 15374, child PID 15375
Child PID 15375 finished
Child is now zombie. Sleeping 30 seconds...
Zombie reaped.

@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ ps -eo pid,ppid,stat,cmd | grep [z]ombie
  15374   14974 S+   ./src/zombie
  15375   15374 Z+   [zombie] <defunct>

  В программе zombie.c родительский процесс создает дочерний с помощью fork(). Дочерний процесс сразу завершается (exit(0)), а родительский переходит в режим сна (sleep(30)) и не вызывает wait() или waitpid().

Как появляются зомби: Когда дочерний процесс завершается, ядро освобождает его память и ресурсы, но оставляет запись в таблице процессов (сохраняет PID, код возврата и статистику), чтобы родитель мог позже прочитать эту информацию через wait(). Пока родитель этого не сделал, процесс находится в состоянии зомби (Z).

Чем они опасны: Зомби не потребляют процессорное время или память, но занимают слот в таблице процессов. Если родитель создает много детей и не собирает их, таблица процессов переполнится, и система не сможет создавать новые процессы.

Как избавиться: Родитель должен вызвать wait()/waitpid(), чтобы "пожать" (reap) статус ребенка. В нашем коде это происходит после sleep(30), и зомби исчезает. Если родитель умирает раньше, зомби "усыновляется" процессом init (PID 1), который автоматически их собирает. Также можно установить обработчик SIGCHLD в SIG_IGN, чтобы ядро само убирало зомби.

Задание 3

Address etext: 3442E509 
Address edata: 34431018 
Address end  : 34431050 
ID main          is at virtual address: 3442E249
ID showit        is at virtual address: 3442E40C
ID cptr          is at virtual address: 34431010
ID buffer1       is at virtual address: 34431030
ID i     is at virtual address: 1FB0EC54
A demonstration
ID buffer2       is at virtual address: 1FB0EC30
Alocated memory at 6EC306B0
This message is output by the function showit()

Программа process_memory.c была скомпилирована и запущена. Несмотря на предупреждения компилятора (связанные с использованием устаревшего синтаксиса и спецификатора %X для указателей), программа корректно вывела адреса виртуальной памяти.

Анализ вывода:

Символы etext, edata, end обозначают границы сегментов данных в памяти процесса:

etext — адрес сразу после сегмента кода (text).

edata — адрес сразу после сегмента инициализированных данных (data).

end — адрес сразу после сегмента BSS (неинициализированные данные).
В выводе видно, что &etext < &edata < &end.

Глобальные переменные (например, cptr, buffer1) находятся рядом с этими границами.

Локальные переменные i (в main) и buffer2 (в showit) имеют адреса в совершенно другом диапазоне (начинаются на 1FB0...). Это доказывает, что они находятся в стеке.

Память, выделенная динамически через malloc для buffer2, находится по адресу 6EC.... Это доказывает, что она расположена в куче (heap), которая растет навстречу стеку.

Задание 5

@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ gcc -Wall -Wextra -pthread -o src/parallel_sum src/parallel_sum.c src/utils.c
@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ ./src/parallel_sum --threads_num 1 --seed 42 --array_size 10000000
Total: -1506311455
Time: 0.023295 sec

@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ ./src/parallel_sum --threads_num 4 --seed 42 --array_size 10000000
Total: -1506311455
Time: 0.022309 sec

В parallel_sum.c была реализована многопоточная программа.
Аргументы --threads_num, --array_size и --seed парсятся вручную.
Массив генерируется функцией GenerateArray из utils.c (до начала замера времени).
Массив разбивается на равные части (с учетом остатка от деления).
Каждый поток (созданный через pthread_create) вычисляет сумму своей части.
Родительский поток дожидается их завершения с помощью pthread_join и суммирует результаты.
Время замеряется с помощью clock_gettime(CLOCK_MONOTONIC) строго вокруг pthread_create и pthread_join.

Результат: При увеличении количества потоков с 1 до 4 время вычисления уменьшилось. Сумма (Total) осталась неизменной.

Задание 4 и 6

@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ make clean
rm -f src/parallel_min_max src/process_memory src/parallel_sum src/zombie

@seasonold ➜ /workspaces/os_lab_2019/lab4 (master) $ make
gcc -Wall -Wextra -o src/parallel_min_max src/parallel_min_max.c src/find_min_max.c src/utils.c
gcc -Wall -Wextra -o src/process_memory src/process_memory.c
gcc -Wall -Wextra -pthread -o src/parallel_sum src/parallel_sum.c src/utils.c
gcc -Wall -Wextra -o src/zombie src/zombie.c