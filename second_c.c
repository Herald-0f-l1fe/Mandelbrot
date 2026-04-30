#include "raylib.h"
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <stdbool.h>
#include <stdio.h>

#define WIDTH   800
#define HEIGHT  800
#define MAX_ITER 100
#define MAND_EXIT 4.0f
#define ZOOM_FACTOR 1.1f
#define REPEAT_COUNT 1000   // каждый пиксель вычисляется 100 раз

struct Borders {
    float xmin, xmax;
    float ymin, ymax;
};

uint32_t Palette[MAX_ITER + 1];
volatile uint32_t volatile_pixel = 0;

void build_palette(void);
int compute_mandelbrot_pixel(float c_real, float c_imag);
void compute_block4(float c_real[4], float c_imag, int iteration_counts[4]);

double run_benchmark(struct Borders bor) 
{
    const float dx = (bor.xmax - bor.xmin) / WIDTH;
    const float dy = (bor.ymax - bor.ymin) / HEIGHT;

    clock_t start = clock();

    for (int repeat = 0; repeat < REPEAT_COUNT; ++repeat) 
    {
        for (int y = 0; y < HEIGHT; ++y) 
        {
            float c_imag = bor.ymin + y * dy;

            int x = 0;
            for (; x <= WIDTH - 4; x += 4) 
            {
                float c_real[4] = {
                    bor.xmin + (x + 0) * dx,
                    bor.xmin + (x + 1) * dx,
                    bor.xmin + (x + 2) * dx,
                    bor.xmin + (x + 3) * dx
                };
                int iter_counts[4];
                compute_block4(c_real, c_imag, iter_counts);

                for (int i = 0; i < 4; ++i) 
                {
                    volatile_pixel = iter_counts[i];
                }
            }

            // Остаток строки
            for (; x < WIDTH; ++x) {
                float c_real = bor.xmin + x * dx;
                int iter = compute_mandelbrot_pixel(c_real, c_imag);
                volatile_pixel = iter;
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