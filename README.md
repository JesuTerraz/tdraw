# tdraw

`tdraw` is a terminal drawing / animation library to be used for any kind of visual art.

No code is written by AI and most of the work is done just by reading the terminal manual pages or stack overflow.
This is a passion project meant to keep my brain from rotting from AI usage at work, and to remind
me what I like about programming: problem solving and building something cool!

## Requirements

- macOS or Linux terminal with ANSI support
- `make`
- C compiler with C11 support (`cc`, `clang`, or `gcc`)

## Project Layout

- `include/`: public headers
- `src/codes.c`: terminal / ANSI and tty helpers
- `src/draw.c`: screen buffer and pixel queue rendering
- `src/ipc.c`: Uses IPC to send a valid terminal for logging
- `src/logger.c`: logging used by tdraw
- `src/pose.c`: vector definitions
- `src/queue.c`: queue helpers
- `src/tdlib.c`: thin library facade
- `src/tdraw.c`: threaded runtime / draw interface
- `tests/`: demo clients for testing tdraw
- `apps/`: more intricate examples for using tdraw

## Apps
### Model Design
Basically like MSPaint but not as good. Uses tdraw's save and load model methods to make using models easier 
by avoiding having to define them in code only. Drawn models can be named and saved as a file, which can then be loaded 
into any other program that uses tdraw (see Ping and well as some of ModelDesigner's tooltips).

### Ping
A simple ping pong app using some simple models drawn from Model Designer. The bot is perfect and it's kind of hard to use, good luck winning!

### Map
Shows how to animate maps using tdraw. Mostly for scrolling and adding markers to maps.

## Terminal Recovery

If your terminal state is left in a bad mode after interruption:

```bash
stty sane
printf '\033[?1049l\033[?25h'
```
