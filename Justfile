build:
    make release

clean:
    make clean

serv: build
    gcc -O0 -g -o debug_server debug_server.c -L. -lmiso -Wall

clt: build
    gcc -O0 -g -o debug_client debug_client.c -L. -lmiso -Wall

