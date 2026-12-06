Задание 1

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ gcc -Wall -Wextra -pthread -o src/server src/server.c
@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ gcc -Wall -Wextra -pthread -o src/client src/client.c
@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ ./src/server --port 20001 --tnum 2
Server listening at 20001
Receive: 1 5 7
Total: 1

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ ./src/server --port 20002 --tnum 2
Server listening at 20002
Receive: 6 10 7
Total: 0

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ echo "127.0.0.1:20001" > servers.txt
echo "127.0.0.1:20002" >> servers.txt
./src/client --k 10 --mod 7 --servers servers.txt
answer: 0

В программе server.c реализована многопоточная обработка задач. Сервер принимает от клиента три числа: begin, end и mod. Диапазон [begin, end] разбивается на tnum частей, каждая из которых обрабатывается отдельным потоком. Поток вычисляет факториал для своего диапазона, применяя MultModulo на каждом шаге для избежания переполнения. Результаты потоков объединяются и отправляются клиенту.

В программе client.c реализована параллельная отправка задач на несколько серверов. Клиент читает файл со списком ip:port, разбивает общий диапазон [1, k] на количество частей, равное количеству серверов. Для связи с каждым сервером создается отдельный поток (pthread_create), который открывает сокет, отправляет диапазон и mod, получает результат. После завершения всех потоков клиент собирает результаты и вычисляет итоговый ответ.

Задание 2

Был создан Makefile, который собирает сервер и клиент вместе с библиотекой common.c. Использование переменной $^ позволяет автоматически подставлять все зависимости (исходные файлы).

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ make clean
rm -f src/server src/client
@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ make
gcc -Wall -Wextra -pthread -o src/server src/server.c src/common.c
gcc -Wall -Wextra -pthread -o src/client src/client.c src/common.c

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ ./src/server --port 20001 --tnum 2
Server listening at 20001
Receive: 1 5 7
Total: 1

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ ./src/server --port 20002 --tnum 2
Server listening at 20002
Receive: 6 10 7
Total: 0

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ ./src/client --k 10 --mod 7 --servers servers.txt
answer: 0

Задание 3

@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ make clean
rm -f src/server src/client
@seasonold ➜ /workspaces/os_lab_2019/lab6 (master) $ make
gcc -Wall -Wextra -pthread -o src/server src/server.c src/common.c
gcc -Wall -Wextra -pthread -o src/client src/client.c src/common.c

Функция MultModulo дублировалась в клиенте и сервере, поэтому она была вынесена в отдельную библиотеку common.c и заголовочный файл common.h. В основные файлы добавлен #include "common.h", а сама функция удалена.

