#include "raylib.h"
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <stdbool.h>


#define WIDTH   800
#define HEIGHT  800
#define MAX_ITER 256
#define MAND_EXIT 4.0
#define zoom_factor 1.1

struct Borders
{
    float xmin; 
    float xmax; 
    float ymin; 
    float ymax;
};

uint32_t palette[MAX_ITER + 1];

void build_palette();
int compute_mandelbrot_pixel(float c_real, float c_imag);
void compute_block4(float c_real[4], float c_imag, int iteration_counts[4]);
void render_mandelbrot(Image *img, struct Borders bor);
void handle_input(struct Borders *bor);

int main() 
{
    InitWindow(WIDTH, HEIGHT, "Mandelbrot blocks");
    build_palette();

    Image img = GenImageColor(WIDTH, HEIGHT, BLACK);
    Texture2D tex = LoadTextureFromImage(img);

    Borders bor = {-2.5, 1.5, -2.0, 2.0}; // Вписываю границы стандартной начала

    while (!WindowShouldClose()) 
    {
        handle_input(&bor);

        clock_t start = clock();
        render_mandelbrot(&img, bor);
        clock_t finish = clock();

        UpdateTexture(tex, img.data);

        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(tex, 0, 0, WHITE);
        int fps = CLOCKS_PER_SEC / (finish - start);
        DrawText(TextFormat("FPS: %d", fps), 10, 10, 20, WHITE); 
        EndDrawing();
    }

    UnloadTexture(tex);
    UnloadImage(img);
    CloseWindow();
    return 0;
}

// Генерация палитры
void build_palette()
{
    for (int i = 0; i <= MAX_ITER; i++) 
    {
        if (i == MAX_ITER) 
        {
            palette[i] = 0xFF000000; // чёрный
        } 
        else 
        {
            float t = (float)i / MAX_ITER;
            unsigned char r = (unsigned char)(9 * (1-t)*t*t*t * 255);
            unsigned char g = (unsigned char)(15 * (1-t)*(1-t)*t*t * 255);
            unsigned char b = (unsigned char)(8.5 * (1-t)*(1-t)*(1-t)*t * 255);
            palette[i] = (255 << 24) | (b << 16) | (g << 8) | r;
        }
    }
}

// Вычисление одного пикселя
int compute_mandelbrot_pixel(float c_real, float c_imag) 
{
    float z_real = 0;
    float z_imag = 0;
    for (int iter = 0; iter < MAX_ITER; iter++) 
    {
        float z_real_sq = z_real * z_real;
        float z_imag_sq = z_imag * z_imag;
        if (z_real_sq + z_imag_sq > MAND_EXIT)
            return iter;
        z_imag = 2 * z_real * z_imag + c_imag;
        z_real = z_real_sq - z_imag_sq + c_real;
    }
    return MAX_ITER;
}



void compute_block4(float c_real[4], float c_imag, int iteration_counts[4]) 
{
    float z_real[4] = {};
    float z_imag[4] = {};
    bool active[4] = {true, true, true, true};

    for (int iter = 0; iter < MAX_ITER; iter++) 
    {
        bool any_active = false;
        for (int i = 0; i < 4; i++) {
            if (active[i]) 
            {
                float zr2 = z_real[i] * z_real[i];
                float zi2 = z_imag[i] * z_imag[i];
                if (zr2 + zi2 > MAND_EXIT) 
                {
                    active[i] = false;
                    iteration_counts[i] = iter;
                }
                else 
                {
                    any_active = true;
                    float new_z_real = zr2 - zi2 + c_real[i];
                    float new_z_imag = 2 * z_real[i] * z_imag[i] + c_imag;
                    z_real[i] = new_z_real;
                    z_imag[i] = new_z_imag;
                }
            }
        }
        if (!any_active) 
            break;
    }
}

void render_mandelbrot(Image *img, Borders bor) 
{
    const float dx = (bor.xmax - bor.xmin) / WIDTH;
    const float dy = (bor.ymax - bor.ymin) / HEIGHT;
    uint32_t *pixels = (uint32_t *)img->data;

    for (int y = 0; y < HEIGHT; y++) 
    {
        float c_imag = bor.ymin + y * dy;   // общая для всей строки

        int x = 0;

        for (; x <= WIDTH - 4; x += 4) 
        {
            float c_real[4] = {
                bor.xmin + (x + 0) * dx,
                bor.xmin + (x + 1) * dx,
                bor.xmin + (x + 2) * dx,
                bor.xmin + (x + 3) * dx
            };
            int iter_counts[4] = {256, 256, 256, 256};
            compute_block4(c_real, c_imag, iter_counts);
            for (int i = 0; i < 4; i++) 
                pixels[y * WIDTH + (x + i)] = palette[iter_counts[i]];
        }

        // Обработка остатка (когда ширина не кратна 4)
        for (; x < WIDTH; x++) 
        {
            float c_real = bor.xmin + x * dx;
            int iter = compute_mandelbrot_pixel(c_real, c_imag);
            pixels[y * WIDTH + x] = palette[iter];
        }
    }
}

void handle_input(Borders *bor) 
{
    const float moveStep = (bor->xmax - bor->xmin) * 0.05f;

    if (IsKeyDown(KEY_W)) { bor->ymin -= moveStep; bor->ymax -= moveStep; }
    if (IsKeyDown(KEY_S)) { bor->ymin += moveStep; bor->ymax += moveStep; }
    if (IsKeyDown(KEY_A)) { bor->xmin -= moveStep; bor->xmax -= moveStep; }
    if (IsKeyDown(KEY_D)) { bor->xmin += moveStep; bor->xmax += moveStep; }

    float width = bor->xmax - bor->xmin;
    float height = bor->ymax - bor->ymin;
    float centerX = bor->xmin + width / 2;
    float centerY = bor->ymin + height / 2;

    if (IsKeyPressed(KEY_Q)) { width /= zoom_factor; height /= zoom_factor; }
    if (IsKeyPressed(KEY_E)) { width *= zoom_factor; height *= zoom_factor; }

    bor->xmin = centerX - width / 2;
    bor->xmax = centerX + width / 2;
    bor->ymin = centerY - height / 2;
    bor->ymax = centerY + height / 2;
}

