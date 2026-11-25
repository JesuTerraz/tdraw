#include "tdlib.h"

#include "input.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

Model *cursor;
Queue models;
static int curr_z = 0;
Pose colors;
char ch;
Pose s = { 0, 0 };

int
setup_cursor()
{
    int x = (WINSIZE.x / 2) + 1;
    int y = (WINSIZE.y / 2) + 1;

    Pose3D p = { { x, y }, 9 };
    Pose v = { 1, 1 };
    Pose colors = { (WHITE), (WHITE) };
    char c = ' ';
    PixelDef pixeldefs[1] = {
        {c, colors, {{ 0, 0 }, 0}},
    };


    cursor = create_model(p, v, 1, pixeldefs);

    return (0);
}

void
paint()
{
    Model *pmodel;

    int x = cursor->p.p.x;
    int y = cursor->p.p.y;
    int z = curr_z;

    Pose3D p = { {x, y}, z };
    Pose v = { 0, 0 };
    PixelDef pixeldefs[1] = {
        {ch, colors, {{ 0, 0 }, 0}},
    };

    pmodel = create_model(p, v, 1, pixeldefs);

    info("Drawing to (%d, %d, %d)", 
        pmodel->p.p.x, pmodel->p.p.y, pmodel->p.z);

    draw_model(pmodel);

    queue_push(&models, pmodel);
}

Model *
merge_models()
{
    QNode *curr;
    Model *model;
    int idx = 0, jdx = 0, num_pixels = 0, curr_pixels = 0;

    info("Starting Merge...");

    if (models.len == 0)
        return (NULL);

    curr = models.head;
    while (idx < models.len)
    {
        num_pixels += ((Model *)curr->val)->len;

        idx++;
        curr = curr->next;
    }

    if (num_pixels == 0)
        return (NULL);

    model = malloc(sizeof(Model) + (sizeof(void *) * num_pixels));
    model->len = num_pixels;

    idx = 0;
    Model *m;
    Pose3D actual_offset, model_offset;
    while ((m = queue_pop(&models)) != NULL)
    {
        if (idx == 0)
        {
            model->p = m->p;
            model->speed = m->speed;
        }

        // Need to change offset of each pixel based on first model.
        // model->p + model_offset = m->p
        model_offset = sub_pose3d(m->p, model->p);
        for (jdx = 0; jdx < m->len; jdx++)
        {
            model->pixels[curr_pixels + jdx] = m->pixels[jdx];

            // actual_offset = model_offset + pixel_offset
            actual_offset = add_pose3d(model_offset, m->pixels[jdx]->pose);

            // can prob assign after instead of before but hard to think of pointers.
            model->pixels[curr_pixels + jdx]->pose = actual_offset;
        }

        // update progress.
        curr_pixels += m->len;
        idx++;

        // teardown m. Only m is actually malloced. 
        // The pointers of the pixels still need to be preserved.
        free(m);
        m = NULL;
    }

    info("Finished Merging %d models", idx);

    return (model);
}

void
erase()
{
    int x = cursor->p.p.x;
    int y = cursor->p.p.y;

    (void)x;
    (void)y;
}

void
clear()
{
    Model *m;
    int idx = 0;

    info("Starting Clear...");

    if (models.len == 0)
        return;

    idx = 0;
    while ((m = queue_pop(&models)) != NULL)
    {
        remove_model(m);

        for (idx = 0; idx < m->len; idx++)
        {
            free(m->pixels[idx]);
        }

        free(m);
        m = NULL;
    }

    return;
}

void
set_color()
{
    char c;
    int color = 0;
    info("Taking color input");
    if (read(STDIN_FILENO, &c, sizeof(char)) != 1)
    {
        // colors only take 1 digit.
        return;
    }

    color = c - 48; // '0' = 48
    if (color > 7 || color < 0)
    {
        // invalid color.
        return;
    }

    info("took color x= %d", color);

    colors.x = color;
    color = 0;
    if (read(STDIN_FILENO, &c, sizeof(char)) != 1)
    {
        // colors only take 1 digit.
        return;
    }

    color = c - 48; // '0' = 48
    if (color > 7 || color < 0)
    {
        // invalid color.
        return;
    }

    info("took color y= %d", color);
    colors.y = color;
}

void
set_char()
{
    char c;
    info("Taking char input");
    if (read(STDIN_FILENO, &c, sizeof(char)) != 1)
    {
        // colors only take 1 digit.
        return;
    }

    ch = c;

    return;
}

void
loop()
{
    char c;
    Input input;
    Model *m;

    info("Starting loop");

    draw_model(cursor);
    curr_z = cursor->p.z - 1;

    draw_frame();

    while (read(STDIN_FILENO, &c, sizeof(char)) == 1)
    {
        info("Read %c", c);
        info("Cursor current location (%d, %d, %d)",
            cursor->p.p.x, cursor->p.p.y, cursor->p.z);

        input = parse_input(c);

        if (input.kind == INPUT_MOVE)
            move_model(cursor, input.value.move);

        if (input.kind == INPUT_PAINT)
        {
            info("painting...");
            switch (input.value.paint)
            {
                case PAINT:
                    paint();
                    break;
                case ERASE:
                    erase();
                    break;
                case CLEAR:
                    clear();
                    break;
                case DECR_Z:
                    curr_z--;
                    break;
                case INCR_Z:
                    curr_z++;
                    break;
                case MERGE:
                    m = merge_models();
                    if (m)
                        save_model(m);
                    queue_push(&models, m);
                    break;
                case LOAD:
                    m = load_model(cursor->p, s, "model");
                    draw_model(m);
                    queue_push(&models, m);
                    break;
                case COLOR:
                    set_color();
                    break;
                case CHARC:
                    set_char();
                    break;
                default:
                    break;
            }
        }

        draw_frame();

        info("");
    }
}

int
main()
{
    init();

    setup_cursor();

    models.len = 0;
    models.head = NULL;
    models.tail = NULL;
    colors.x = RED;
    colors.y = GREEN;
    ch = 'X';

    loop();

    shutdown();
}