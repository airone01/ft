#ifndef SYS_RENDER_H
#define SYS_RENDER_H

#include "cub3d.h"
#include "pal.h"

#define SYS_RENDER_NAME "CUB_25D_RENDERER"

/**
 * @brief Finds the closes horizontal intersection of a ray
 *
 * @param ray Ray
 */
void find_horizontal_intersection(t_ray *ray);

/**
 * @brief Caulates the final distance to a wall with ray (with correction)
 *
 * @param ray Ray
 *
 * @note Distance will be set in data->perp_wall_dist
 */
void calculate_final_distance(t_ray *ray);

/**
 * @brief All of the raycasting process
 *
 * @param ray Ray
 */
void grid_raycasting(t_data *data);

/*
** Inits a ray with simple math.
*/
void init_ray(t_ray *ray, t_player *player, double camera_x);

/**
 * @brief Heavy work of the raycasting process.
 *
 * @param ray Ray
 * @param x X coordinate
 */
void cast_grid_ray(t_ray *ray, int x);

/**
 * @brief Figures out a line height from the screen size
 *
 * @param ray Ray
 * @param screen_height Screen height
 */
void calculate_line_height(t_ray *ray, int screen_height);

/**
 * @brief Checks if the cell should be considered a "blank space" (floor), or
 * anything solid.
 *
 * @param x X codinate
 * @param y Y codinate
 * @returns bool Whether the cell is "walkable"
 */
bool is_valid_and_walkable(int x, int y);

/**
 * @brief Find the closest vertical intersection with a ray
 *
 * @param ray Ray
 */
void find_vertical_intersection(t_ray *ray);

/**
 * @brief Calculate the x-coordinate on the texture
 *
 * @param wall_x The wall hit position
 * @param texture The wall texture
 * @param ray The ray information
 * @return int The x-coordinate on the texture
 */
int calculate_texture_x(double wall_x, t_texture *texture, t_ray *ray);

/**
 * @brief Calculate where exactly the wall was hit
 *
 * @param ray The ray information
 * @return double The exact hit position on the wall (0-1)
 */
double calculate_wall_hit(t_ray *ray);

/**
 * @brief Draw a textured vertical line on the screen
 *
 * @param ray Ray pointing to where to draw
 * @param x X coorinate
 */
void draw_textured_line(t_ray *ray, int x);

/**
 * @brief Draw ceiling with solid color
 *
 * @param x X coordinate
 * @param start_y Start Y coordinate
 * @param ceil_color Ceiling color
 */
void draw_ceiling(int x, int start_y, color ceil_color);

/**
 * @brief Draw floor with solid color
 *
 * @param x X coordinate
 * @param end_y End Y coordinate
 * @param floor_color Floor color
 */
void draw_floor(int x, int end_y, color floor_color);

/**
 * @brief Puts a pixel to a MLX image
 * This is a replacement for vanilla pixel put counterpart
 *
 * @param img MLX image
 * @param x Pixel X coordinate
 * @param y Pixel Y coordinate
 * @param color Pixel color
 */
void my_mlx_pixel_put(img *img, int x, int y, color color);

/**
 * @brief Renders a frame. Duh.
 */
void render_frame(void);

#endif /* SYS_RENDER_H */
