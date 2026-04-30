#include "raylib.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include <immintrin.h>   // AVX (включает SSE)

#define WIDTH   800
#define HEIGHT  800
#define MAX_ITER 100
#define MAND_EXIT 10.0
#define zoom_factor 1.1
#define REPEAT_COUNT 1000  

struct Borders
{
    float xmin; 
    float xmax;
    float ymin;
    float ymax;
};

uint32_t Palette[MAX_ITER + 1] = {};
volatile uint32_t volatile_pixel = 0;   // для подавления оптимизации

void build_palette(void);
int compute_mandelbrot_pixel(float c_real, float c_imag);
void compute_block8_avx(float c_real[8], float c_imag, int iteration_counts[8]);

double run_benchmark(struct Borders bor) 
{
    const float dx = (bor.xmax - bor.xmin) / WIDTH;
    const float dy = (bor.ymax - bor.ymin) / HEIGHT;

    clock_t start = clock();

    for (int repeat = 0; repeat < REPEAT_COUNT; ++repeat) 
    {
        for (int y = 0; y < HEIGHT; y++) 
        {
            const float c_imag = bor.ymin + y * dy;

            int x = 0;
            for (; x <= WIDTH - 8; x += 8) 
            {
                float c_real[8] = {
                    bor.xmin + (x + 0) * dx,
                    bor.xmin + (x + 1) * dx,
                    bor.xmin + (x + 2) * dx,
                    bor.xmin + (x + 3) * dx,
                    bor.xmin + (x + 4) * dx,
                    bor.xmin + (x + 5) * dx,
                    bor.xmin + (x + 6) * dx,
                    bor.xmin + (x + 7) * dx
                };
                int iter_counts[8] = {0};
                compute_block8_avx(c_real, c_imag, iter_counts);

                for (int i = 0; i < 8; i++)
                    volatile_pixel = iter_counts[i];
            }

            for (; x < WIDTH; x++) 
            {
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
            Palette[i] = 0xFF000000;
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
    float z_real = 0, z_imag = 0;
    for (int iter = 0; iter < MAX_ITER; iter++) {
        float zr2 = z_real * z_real;
        float zi2 = z_imag * z_imag;
        if (zr2 + zi2 > MAND_EXIT)
            return iter;
        z_imag = 2 * z_real * z_imag + c_imag;
        z_real = zr2 - zi2 + c_real;
    }
    return MAX_ITER;
}


void compute_block8_avx(float c_real[8], float c_imag, int iteration_counts[8]) 
{
    // Загружаем 8 действительных частей C (невыровненно)
    __m256 cr = _mm256_loadu_ps(c_real);
    __m256 ci = _mm256_set1_ps(c_imag);
    __m256 four = _mm256_set1_ps(MAND_EXIT);

    __m256 z_real = _mm256_setzero_ps();
    __m256 z_imag = _mm256_setzero_ps();

    int mask = 0xFF;               // все 8 бит установлены (активны)

    for (int iter = 0; iter < MAX_ITER && mask != 0; iter++) {
        __m256 z_real_sq = _mm256_mul_ps(z_real, z_real);
        __m256 z_imag_sq = _mm256_mul_ps(z_imag, z_imag);
        __m256 abs_sq = _mm256_add_ps(z_real_sq, z_imag_sq);

        // Сравнение: abs_sq > four
        __m256 cmp = _mm256_cmp_ps(abs_sq, four, _CMP_GT_OQ);
        int new_mask = _mm256_movemask_ps(cmp);   // 8 бит, где 1 = выход
        int exited = new_mask & mask;             // вышедшие именно сейчас

        if (exited) {
            // Сохраняем итерации для вышедших
            for (int i = 0; i < 8; i++) {
                if (exited & (1 << i))
                    iteration_counts[i] = iter;
            }
            mask &= ~exited;      // убираем вышедшие из активных
            if (mask == 0)
                break;
        }

        // Z_{n+1} = Z_n^2 + C
        __m256 new_z_real = _mm256_add_ps(_mm256_sub_ps(z_real_sq, z_imag_sq), cr);
        __m256 new_z_imag = _mm256_add_ps(_mm256_mul_ps(_mm256_set1_ps(2.0f), _mm256_mul_ps(z_real, z_imag)), ci);
        z_real = new_z_real;
        z_imag = new_z_imag;
    }

    // Оставшиеся активные точки получают MAX_ITER
    if (mask) {
        for (int i = 0; i < 8; i++) {
            if (mask & (1 << i))
                iteration_counts[i] = MAX_ITER;
        }
    }
}