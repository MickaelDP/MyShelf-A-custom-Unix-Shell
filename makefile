myshelf: myshelf.c libmyshelf.a
	gcc -Wall myshelf.c libmyshelf.a -L/usr/include -lreadline -o myshelf
libmyshelf.a: libmyshelf.o
	ar -r libmyshelf.a libmyshelf.o
libmyshelf.o: libmyshelf.c
	gcc -c libmyshelf.c