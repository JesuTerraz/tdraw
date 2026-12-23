#include "tdlib.h"

#include "draw.h"

#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

int MAX_FILELEN = 100;

int 
init()
{
    if (init_logger())
    {
        printf("Could not init logger\n");
        return (-1);
    }

    start_tdraw();

    return (0);
}

int 
shutdown()
{
    destory_scr();
    return (0);
}

double
draw_frame()
{
    return start_draw_routine();
}

int
save_frame(int z)
{
    return save_frame_request(z);
}

void
draw_model(Model *model)
{
    if (!model)
        return;

    balance_routine(model, SET);
}

void
remove_model(Model *model)
{
    if (!model)
        return;

    balance_routine(model, REMOVE);
}

void
move_model(Model *model, MoveCmd opt)
{
    Pose offset;
    Pose t;

    if (!model) {
        return;
    }

    /* Find which movement is requested. */
    switch(opt) {
        case MOVE_NONE:
            offset.x = 0;
            offset.y = 0;
            break;
        case MOVE_UP:
            offset.x = -1 * model->speed.x;
            offset.y = 0;
            break;
        case MOVE_DOWN:
            offset.x = model->speed.x;
            offset.y = 0;
            break;
        case MOVE_RIGHT:
            offset.x = 0;
            offset.y = model->speed.y;
            break;
        case MOVE_LEFT:
            offset.x = 0;
            offset.y = -1 * model->speed.y;
            break;
        default:
            return;
    }

    /* 
     * Do some checks to make sure movement won't leave 
     * the model outside of the window.
     * 
     * We'll take the model's pose for this. Any pixels that
     * offset out of bounds will simply not be shown.
    */
    t = add_pose(model->p.p, offset);
    if (check_bounds(t, WINSIZE)) {
        return;
    }

    /* 
     * Update position.
     *
     * We want Pixel to now be immutable. So non atomic operation 
     * should be okay here...
    */
    remove_model(model);

    model->p.p = t;

    info("Model now at (%d, %d)",
        t.x, t.y);
    
    draw_model(model);
}

Model *
create_model(Pose3D pose, Pose speed, int num_pixels, PixelDef *pixels)
{
    Model *model;
    int i;

    model = malloc(sizeof(Model) + (num_pixels * sizeof(void *)));
    model->p = pose;
    model->speed = speed;
    model->len = num_pixels;

    for (i = 0; i < num_pixels; i++)
    {
        /*
         * Pixels will now have offset as their pose.
         * 
         * Actual pose will have to be determined at submit time and provided by
         * OperationOptions
        */
        Pixel *pixel = create_pixel(pixels[i].c, pixels[i].colors, pixels[i].offset);
        if (pixel == NULL) {
            return (NULL);
        }

        model->pixels[i] = pixel;
    }

    return (model);
}

void
save_model(Model *model, char *filepath)
{
    int bytes, i;
    int fg, bg;
    char c;
    char modelpath[MAX_FILELEN];

    memcpy(modelpath, "\0", MAX_FILELEN);

    info("saving model...");

    if (MAX_FILELEN <= (int)strlen(filepath) + 9)
    {
        info("bad filepath, too long");
        return;
    }

    memcpy(modelpath, "./assets/", 9);
    strlcat(modelpath, filepath, MAX_FILELEN);

    int fd = open(modelpath, O_WRONLY | O_CREAT, S_IRWXU | S_IRWXG | S_IRWXO);
    if (fd < 0)
    {
        info("Could not create file, failed save");
        return;
    }

    // Encode number of pixels first.
    info("writing model len %d", model->len);
    bytes = write(fd, &model->len, sizeof(int));
    if (bytes != sizeof(int))
    {
        info("Could not write model len to file %d", bytes);
        close(fd);
        return;
    }

    // Then encode the array of pixels.
    info("writing model pixels %p", model->pixels);
    for (i = 0; i < model->len; i++)
    {
        sscanf(model->pixels[i]->buf, PIXEL_FORMAT, &fg, &bg, &c);
        info("Pixel: (%d, %d, %c)", fg, bg, c);

        PixelDef pd = to_pixel_def(model->pixels[i]);

        bytes = write(fd, &pd, sizeof(PixelDef));
        if (bytes != sizeof(PixelDef))
        {
            info("Could not write model pixels to file %d", bytes);
            close(fd);
            return;
        }
    }

    close(fd);
}

Model *
load_model(Pose3D pose, Pose speed, char *filepath)
{
    int bytes, fd = 0, num_pixels;
    PixelDef *pixels;
    Model *m;
    char modelpath[MAX_FILELEN];

    memcpy(modelpath, "\0", MAX_FILELEN);

    info("loading model...");

    if (MAX_FILELEN <= (int)strlen(filepath) + 9)
    {
        info("bad filepath, too long");
        return (NULL);
    }

    memcpy(modelpath, "./assets/", 9);
    strlcat(modelpath, filepath, MAX_FILELEN);

    fd = open(modelpath, O_RDONLY);
    if (fd < 0)
    {
        info("Could not find file, exiting %s", modelpath);
        return (NULL);
    }

    info("Opened file %d - %s", fd, modelpath);

    // Read number of pixels first.
    bytes = read(fd, &num_pixels, sizeof(int));
    if (bytes != sizeof(int))
    {
        info("Could not load model length: %d", bytes);
        close(fd);
        return (NULL);
    }

    // Then read the pixels.
    pixels = malloc(num_pixels * sizeof(PixelDef));
    bytes = read(fd, pixels, num_pixels * sizeof(PixelDef));
    if (bytes != num_pixels * sizeof(PixelDef))
    {
        info("Could not load model pixels: %d", bytes);
        close(fd);
        return (NULL);
    }

    close(fd);

    m = create_model(pose, speed, num_pixels, pixels);

    free(pixels);

    return (m);
}

PixelDef
to_pixel_def(Pixel *pixel)
{
    int fg, bg;
    char c;

    sscanf(pixel->buf, PIXEL_FORMAT, &fg, &bg, &c);

    PixelDef pd = {
        .c=c,
        .colors={fg, bg},
        .offset=pixel->pose
    };

    return pd;
}