CC = gcc
CFLAGS = -Wall -Wextra
LDLIBS = -lm -lallegro -lallegro_font -lallegro_ttf -lallegro_image -lallegro_primitives -lallegro_acodec -lallegro_audio -lcurl -lcjson

SRCS = main.c personagem/personagem.c mapa/mapa.c inimigo/inimigo.c

OBJS = $(SRCS:.c=.o)

all: $(OBJS)
	$(CC) -o main.exe $(CFLAGS) $(OBJS) $(LDLIBS)

clean:
	rm -f $(OBJS) main.exe
