CC := cc
CFLAGS := -Wall -Wextra -Werror -std=c11
CPPFLAGS := -I. -I../../include
LDLIBS := -lpthread

APP := ModelDesign
SRCS := main.c input.c
OBJS := $(SRCS:.c=.o)
TDLIB := ../../tdlib.a

all: $(APP)

$(TDLIB):
	$(MAKE) -C ../.. tdlib.a

$(APP): $(OBJS) $(TDLIB)
	$(CC) $(OBJS) $(TDLIB) $(LDLIBS) -o $@

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(APP)

re: fclean all

.PHONY: all clean fclean re