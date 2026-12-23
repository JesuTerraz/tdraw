#include "tdlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define NUM_ENTITIES 100


Model *
create_player_model(void)
{
    Model *m;

    Pose3D p = { { 20, 20 }, 3};
    Pose v = { 1, 1 };
    Pose c = { WHITE, BLACK };
    PixelDef pixeldefs[9] = {
        {'X', c, {{ 0, 0 }, 0}},
        {'X', c, {{ 0, 1 }, 0}},
        {'X', c, {{ 0, 2 }, 0}},
        {'X', c, {{ 1, 1 }, 0}},
        {'X', c, {{ -1, 1 }, 0}},
        {' ', c, {{ 1, 0 }, 0}},
        {' ', c, {{ -1, 0 }, 0}},
        {' ', c, {{ 1, 2 }, 0}},
        {' ', c, {{ -1, 2 }, 0}},
    };

    // if ((m = load_model(p, v)))
    // {
    //     return (m);
    // }

    m = create_model(p, v, 9, pixeldefs);
    (void)pixeldefs;

    save_model(m, "model");

    return (m);
}

Model *
create_entity_model(void)
{
    Model *m;

    int x = (rand() % WINSIZE.x) + 1;
    int y = (rand() % WINSIZE.y) + 1;

    Pose3D p = { { x, y }, 1 };
    Pose v = { 1, 1 };
    Pose colors = { (rand() % WHITE), (rand() % WHITE) };
    char c = '0' + (rand() % 10);
    PixelDef pixeldefs[5] = {
        {c, colors, {{ 0, 0 }, 0}},
        {c, colors, {{ 0, 1 }, 0}},
        {c, colors, {{ 0, 2 }, 0}},
        {c, colors, {{ 1, 1 }, 0}},
        {c, colors, {{ -1, 1 }, 0}},
    };


    m = create_model(p, v, 5, pixeldefs);

    return (m);
}

void
play_entity(Model *entity)
{
    MoveCmd r = (rand() % MOVE_RIGHT) + 1;
    move_model(entity, r);
}

void 
player_loop(void)
{
    // char c;
    int i;

    Model *player = create_player_model();

    if (!player || !player->len) {
        return;
    }

    draw_model(player);

    Model *(entities[NUM_ENTITIES]);
    for (i = 0; i < NUM_ENTITIES; i++) {
        entities[i] = create_entity_model();

        if (!entities[i])
            continue;

        draw_model(entities[i]);
    }

    usleep(1000000);

    while(1) {
        for (i = 0; i < NUM_ENTITIES; i++) {
            play_entity(entities[i]);
        }

        draw_frame();

        usleep(1000);

        // break;
    }
}


int 
main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    init();

    srand(time(NULL));

    player_loop();

    shutdown();

    return (0);
}