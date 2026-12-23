#ifndef TDLIB_H
#define TDLIB_H

#include "model.h"
#include "tdraw.h"
#include "logger.h"


/*
 * Init all of tdraw.
*/
int init();

/*
 * Shutdown all of tdraw and restore.
*/
int shutdown();

/*
 * Explicit draw times.
*/
double draw_frame();

/*
 * Screenshot.
*/
int save_frame(int z);

/*
 * Draw a model.
*/
void draw_model(Model *model);

/*
 * Remvoe a model.
*/
void remove_model(Model *model);

/*
 * Move a specified model.
*/
void move_model(Model *model, MoveCmd opt);

/*
 * Create a model.
*/
Model *create_model(Pose3D pose, Pose speed, int num_pixels, PixelDef *pixels);

/*
 * Save model to file.
*/
void save_model(Model *model, char *filepath);

/*
 * Load model from file.
*/
Model *load_model(Pose3D pose, Pose speed, char *filepath);

PixelDef to_pixel_def(Pixel *pixel);

#endif