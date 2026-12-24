#include "tdlib.h"
#include "input.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

Model *map;
Pose3D center;
Pose3D origin = { {1, 1}, 1 };
Pose no_speed = {1 , 1};

Queue models;

void
load_assets()
{
    map = load_model(origin, no_speed, "map");
    queue_push(&models, map);
}

void
move_models(MoveCmd move)
{
    Model *curr;
    int idx = 0;

    while (idx < models.len)
    {
        curr = queue_pop(&models);

        if (!curr)
            return;

        move_model(curr, move);

        queue_push(&models, curr);
        idx++;
    }
}

void
add_model()
{
    Model *m;
    m = load_model(center, no_speed, "model");

    draw_model(m);
    queue_push(&models, m);
}

void
loop()
{
    Input input;
    char c;
    draw_model(map);

    draw_frame();

    while (read(STDIN_FILENO, &c, sizeof(char)) == 1)
    {
        input = parse_input(c);

        // if (input.kind != INPUT_MOVE)
        // {
        //     continue;
        // }

        info("%c %d", c, input.value.move);

        switch (input.value.move)
        {
            case (MOVE_LEFT):
                move_models(MOVE_RIGHT);
                break;
            case (MOVE_RIGHT):
                move_models(MOVE_LEFT);
                break;
            case (MOVE_UP):
                move_models(MOVE_DOWN);
                break;
            case (MOVE_DOWN):
                move_models(MOVE_UP);
                break;
            default:
                add_model();
                // continue;
        }

        draw_frame();
    }

}

int
main()
{
    init();

    load_assets();

    center.p.x = WINSIZE.x / 2;
    center.p.y = WINSIZE.y / 2;
    center.z = 2;

    loop();


    shutdown();
}