#include "raylib.h"
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <stdio.h>

#define WIDTH   800
#define HEIGHT  800
#define MAX_ITER 100
#define MAND_EXIT 10.0
#define ZOOM_FACTOR 1.1
#define REPEAT_COUNT 1000   

struct Borders
{
    float xmin; 
    float xmax;
    float ymin;
    float ymax;
};

uint32_t Palette[MAX_ITER + 1] = {};
volatile uint32_t volatile_pixel = 0;  // для подавления оптимизации

void build_palette(void);
int compute_mandelbrot_pixel(float c_real, float c_imag);

double run_benchmark(struct Borders bor) 
{
    float dx = (bor.xmax - bor.xmin) / WIDTH;
    float dy = (bor.ymax - bor.ymin) / HEIGHT;

    clock_t start = clock();

    for (int repeat = 0; repeat < REPEAT_COUNT; ++repeat) 
    {
        for (int y = 0; y < HEIGHT; ++y) 
        {
            float cy = bor.ymin + y * dy;
            for (int x = 0; x < WIDTH; ++x) 
            {
                float cx = bor.xmin + x * dx;
                int iter = compute_mandelbrot_pixel(cx, cy);
                volatile_pixel = iter;   // сохраняем в volatile
            }
        }
    }

    clock_t finish = clock();
    return (double)(finish - start) / CLOCKS_PER_SEC;
}

int main() 
{
    struct Borders bor = {-2.5, 1.5, -2.0, 2.0};
    double fps_arr[10] = {};
    for (int i = 0; i < 10; i++) 
    {
        fps_arr[i] = REPEAT_COUNT / run_benchmark(bor);
    }

    double seconds = run_benchmark(bor);

    // Выводим результаты в консоль
    printf("Benchmark finished: %d x %d pixels, %d iterations max, %d repeats\n",
           WIDTH, HEIGHT, MAX_ITER, REPEAT_COUNT);
    printf("Total time: %.3f seconds\n", seconds);
    printf("Time per pixel (100x): %.3f us\n", seconds / (WIDTH * HEIGHT) * 1e6);
    printf("FPS (if rendered): %.1f\n", REPEAT_COUNT / seconds);
    printf("FPS array (10 runs):\n");
    for (int i = 0; i < 10; i++) 
    {
        printf(" %d: %.1f\n", i + 1, fps_arr[i]);
    }
    printf("\n");
    return 0;
}

void build_palette() 
{
    for (int i = 0; i <= MAX_ITER; i++) 
    {
        if (i == MAX_ITER) 
        {
            Palette[i] = 0xFF000000; // Чёрный
        } 
        else 
        {
            float t = (float)i / MAX_ITER;
            unsigned char r = (unsigned char)(9 * (1-t)*t*t*t * 255);
            unsigned char g = (unsigned char)(15 * (1-t)*(1-t)*t*t * 255);
            unsigned char bor = (unsigned char)(8.5 * (1-t)*(1-t)*(1-t)*t * 255);
            Palette[i] = (255 << 24) | (bor << 16) | (g << 8) | r; 
        }
    }
}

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
