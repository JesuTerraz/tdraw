#include "tdlib.h"

#include "input.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define MODEL_NAME_MAX 1024

Model *cursor;
Queue models;
static int curr_z = 0;
Pose colors;
char ch;
Pose s = { 0, 0 };

/* Legends / UI */
Model *color_legend;
Model *text_box;
Queue text;
char model_name[MODEL_NAME_MAX];


int
setup_legends()
{
    Pose3D clpose = { {2, 1}, 100};
    color_legend = load_model(clpose, s, "color_legend");

    Pose3D tbpose = { {20, 2}, 100};
    text_box = load_model(tbpose, s, "text_box");

    return (0);
}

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

Model *
remove_pixel_from_model(Model *m, int r)
{
    int i = 0, j = 0;
    PixelDef *pdefs = malloc((m->len - 1) * sizeof(PixelDef));

    for (i = 0; i < m->len - 1; i++)
    {
        if (i == r)
            continue;

        pdefs[j] = to_pixel_def(m->pixels[i]);
        j++;
    }

    return create_model(m->p, m->speed, m->len - 1, pdefs);
}

void
erase()
{
    int x = cursor->p.p.x;
    int y = cursor->p.p.y;
    int num = models.len, i = 0, j = 0, remove = 0;

    info("Starting erase (%d, %d) %d", x, y, num);

    Model *candidate = NULL, *curr, *editted;
    Pixel *check;
    Pose3D ppose, cpose;

    for (i = 0; i < num; i++)
    {
        curr = queue_pop(&models);
        info("checking model %p with %d pixels", curr, curr->len);

        for (j = 0; j < curr->len; j++)
        {
            check = curr->pixels[j];
            ppose = add_pose3d(curr->p, check->pose);

            if (x != ppose.p.x || y != ppose.p.y)
            {
                continue;
            }

            if (candidate != NULL &&
                cpose.z >= ppose.z
            )
            {
                continue;
            }

            // Replace candidate, add candidate back to queue.
            if (candidate != NULL && candidate != curr)
                queue_push(&models, candidate);

            candidate = curr;
            cpose = ppose;
            remove = j;
        }

        if (candidate != curr)
            queue_push(&models, curr);
    }

    if (candidate) {
        editted = remove_pixel_from_model(candidate, remove);
    } else {
        return;
    }
    
    remove_model(candidate);
    draw_model(editted);

    queue_push(&models, editted);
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

    draw_model(color_legend);
    draw_frame();

    if (read(STDIN_FILENO, &c, sizeof(char)) != 1)
    {
        // colors only take 1 digit.
        remove_model(color_legend);
        return;
    }

    color = c - 48; // '0' = 48
    if (color > 7 || color < 0)
    {
        // invalid color.
        remove_model(color_legend);
        return;
    }

    info("took color x= %d", color);

    colors.x = color;
    color = 0;
    if (read(STDIN_FILENO, &c, sizeof(char)) != 1)
    {
        // colors only take 1 digit.
        remove_model(color_legend);
        return;
    }

    color = c - 48; // '0' = 48
    if (color > 7 || color < 0)
    {
        // invalid color.
        remove_model(color_legend);
        return;
    }

    info("took color y= %d", color);
    colors.y = color;

    remove_model(color_legend);
    draw_frame();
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
name_model()
{
    char c;
    int x, y, z, mdx = 0;
    Model *cmodel;
    Pose colours = { (WHITE), (BLACK) };
    draw_model(text_box);

    remove_model(cursor);
    cursor->p.p.x = 22;
    cursor->p.p.y = 4;
    draw_model(cursor);

    z = curr_z;

    Pose v = { 0, 0 };
    memset(model_name, '\0', MODEL_NAME_MAX);

    draw_frame();

    info("Starting finish");

    while (read(STDIN_FILENO, &c, sizeof(char)) == 1)
    {
        if (c == '\n')
            break;

        x = cursor->p.p.x;
        y = cursor->p.p.y;
        Pose3D p = { {x, y}, z };
        PixelDef pixeldefs[1] = {
            {c, colours, {{ 0, 0 }, 0}},
        };

        info("writing letter %c", c); 
    
        cmodel = create_model(p, v, 1, pixeldefs);
        queue_push(&text, cmodel);
        draw_model(cmodel);

        move_model(cursor, MOVE_RIGHT);
        draw_frame();

        model_name[mdx] = c;
        mdx++;

        if (mdx == MODEL_NAME_MAX)
            break;
    }

    info("exiting finish %s", model_name);
    remove_model(text_box);

    while ((cmodel = queue_pop(&text)) != NULL)
    {
        remove_model(cmodel);

        // Somehow, still need a free model method....
        free(cmodel);
    }

    draw_frame();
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
        info("Reading char %c", c);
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
                case NAME:
                    info("read save");
                    name_model();
                    break;
                case MERGE:
                    m = merge_models();
                    if (m)
                        save_model(m, model_name);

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

    setup_legends();

    models.len = 0;
    models.head = NULL;
    models.tail = NULL;
    colors.x = RED;
    colors.y = GREEN;
    ch = 'X';

    loop();

    shutdown();
}