# Лабораторная № 5 по операционным системам

Абрамов Арсений Артемович, группа 11-406, вариант 6.

## Сборка в Ubuntu

Распакуйте архив в отдельный каталог. Запустите команды из каталога с файлами .c.

На проверенной ВМ Ubuntu_AbramovAA использован уже имеющийся GCC 15.2.0. В новом сеансе этой ВМ выполните:

```sh
tcroot="$HOME/11-406/Abramov/toolchain/usr"
export PATH="$tcroot/bin:$PATH"
export LD_LIBRARY_PATH="$tcroot/lib/aarch64-linux-gnu"
```

Если GCC уже доступен в системном PATH, сразу переходите к сборке.

```sh
flags='-std=c11 -D_XOPEN_SOURCE=700 -Wall -Wextra -Wpedantic -Werror'
for src in hello record pager copyfile listdirs findsize; do
    gcc $flags "$src.c" -o "$src" || break
done
```

## Демонстрация

**2. Сообщение**

```sh
./hello
```

**3. Запись с клавиатуры**

```sh
./record note.txt
```

Введите Alpha, нажмите Enter, введите Beta, нажмите Enter и Ctrl+F. Проверьте файл командой `cat note.txt`.

**4. Просмотр текстового файла**

```sh
printf 'One\nTwo\nThree\nFour\nFive\n' > lines.txt
./pager lines.txt 2
./pager lines.txt 0
```

В первом запуске дважды нажмите пробел. Программа печатает по две строки, в последней группе одна строка. Во втором запуске файл выводится сразу целиком.

**5. Копирование содержимого и прав**

```sh
chmod 640 note.txt
(umask 077; ./copyfile note.txt copy.txt)
cmp -s note.txt copy.txt && echo 'Contents match'
stat -c '%a %n' note.txt copy.txt
```

**6. Содержимое двух каталогов**

```sh
mkdir -p demo/sub
touch demo/top.txt
(cd demo && ../listdirs sub)
```

**7. Вариант 6. Рекурсивный поиск по размеру**

```sh
printf '1234' > demo/top.txt
printf '12345678' > demo/sub/boundary.txt
printf '123456789' > demo/sub/large.txt
./findsize demo 4 8 matches.tsv
cat matches.tsv
./findsize demo 10 10 empty.tsv && wc -l empty.tsv
```

На проверенном наборе счётчик равен 3. В matches.tsv две строки (4 и 8 байт), а в empty.tsv — ни одной. Порядок записей зависит от `readdir`. Поля в строке разделены табуляцией. Размеры задаются в байтах, обе границы включены. В подсчёт входят обычные файлы. Символьные ссылки и файл результата пропускаются. Выбирайте отдельный выходной файл: его прежнее содержимое заменяется.

## Проверки ошибок

```sh
./record missing/note.txt
./pager lines.txt -1
./pager missing.txt 0
./copyfile note.txt note.txt
./copyfile missing.txt copy.txt
(cd demo && ../listdirs missing)
./findsize demo 8 4 matches.tsv
./findsize missing 4 8 matches.tsv
./findsize demo 4 8 /dev/full
```

После каждой команды `echo $?` должен показать 1. Проверка копирования в самого себя выполняется до очистки файла.
# oci
# oci
# oci
# oci
# oci
