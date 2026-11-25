#include "tdlib.h"

#include <unistd.h>

Pose s = { 1, 0 };
Pose bs = { 1, 1};
Pose dir = { 1, 1};
Model *p1, *p2;
Model *ball;
int pose_offset = 3;

int MAX_READLEN = 1024;

void
setup()
{
    Pose3D left = { { WINSIZE.x / 2, pose_offset } , 9};
    Pose3D right = { { WINSIZE.x / 2, WINSIZE.y - pose_offset}, 9};
    Pose3D mid = { {WINSIZE.x / 2, WINSIZE.y / 2}, 9};

    // load player
    p1 = load_model(left, s, "bar");
    p2 = load_model(right, s, "bar");

    draw_model(p1);
    draw_model(p2);

    // load ball
    ball = load_model(mid, bs, "ball");

    draw_model(ball);

    draw_frame();
}

int
move_ball()
{
    // someone lost
    if (ball->p.p.y >= WINSIZE.y || ball->p.p.y <= 1)
        return (1);

    if (ball->p.p.y == p1->p.p.y + 1 && 
        ((ball->p.p.x - p1->p.p.x) <= 1 && (ball->p.p.x - p1->p.p.x) >= -1))
        dir.y = 1;
    
    if (ball->p.p.y == p2->p.p.y - 1 && 
        ((ball->p.p.x - p2->p.p.x) <= 1 && (ball->p.p.x - p2->p.p.x) >= -1))
        dir.y = -1;

    // ball->p.p.x == p1->p.p.x || ball->p.p.x == p2->p.p.x
    if (ball->p.p.x >= WINSIZE.x || ball->p.p.x <= 1)
        dir.x *= -1;


    if (dir.x < 0)
        move_model(ball, MOVE_UP);
    if (dir.x > 0)
        move_model(ball, MOVE_DOWN);

    if (dir.y < 0)
        move_model(ball, MOVE_LEFT);
    if (dir.y > 0)
        move_model(ball, MOVE_RIGHT);

    return (0);
}

void
move_player(char c)
{
    switch (c)
    {
        case 'w':
            move_model(p1, MOVE_UP);
            break;
        case 's':
            move_model(p1, MOVE_DOWN);
            break;
        default:
            return;
    }
}


void
move_p2()
{
    int diff = ball->p.p.x - p2->p.p.x;
    if (diff < 0)
        move_model(p2, MOVE_UP);
    if (diff > 0)
        move_model(p2, MOVE_DOWN);

    return;
}

void
check_input()
{
    char c;
    int ready;
    fd_set readfds;
    struct timeval timeout;

    // Initialize the file descriptor set
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    // No wait
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;

    ready = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout);

    if (ready <= 0)
        return;

    if (read(STDIN_FILENO, &c, sizeof(char)) <= 0)
        return;

    move_player(c);

    // try flush any other input.
    int bytes = 0;
    ready = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout);
    while (ready && (bytes = read(STDIN_FILENO, NULL, MAX_READLEN)) == MAX_READLEN) {
        ready = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout);
    }
}

int
main()
{
    init();

    setup();

    while(1) {
        move_ball();

        check_input();

        move_p2();

        usleep(125000);

        draw_frame();
    }
}