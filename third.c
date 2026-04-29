#include "raylib.h"
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <xmmintrin.h>  

#define WIDTH   800
#define HEIGHT  800
#define MAX_ITER 100
#define MAND_EXIT 10.0
#define zoom_factor 1.1


struct Borders
{
    float xmin; 
    float xmax;
    float ymin;
    float ymax;
};

uint32_t Palette[MAX_ITER + 1] = {};
void build_palette();
int compute_mandelbrot_pixel(float c_real, float c_imag);
void compute_block4_sse(float c_real[4], float c_imag, int iteration_counts[4]);
void render_mandelbrot(Image *img, Borders bor);
void handle_input(Borders *bor);

int main() 
{
    InitWindow(WIDTH, HEIGHT, "Mandelbrot with SSE");
    build_palette();

    Image img = GenImageColor(WIDTH, HEIGHT, BLACK);
    Texture2D tex = LoadTextureFromImage(img);

    Borders bor = {-2.5, 1.5, -2.0, 2.0};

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
    float z_real = 0.0f, z_imag = 0.0f;
    for (int iter = 0; iter < MAX_ITER; iter++) 
    {
        float zr2 = z_real * z_real;
        float zi2 = z_imag * z_imag;
        if (zr2 + zi2 > MAND_EXIT)
            return iter;
        float new_z_imag = 2 * z_real * z_imag + c_imag;
        z_real = zr2 - zi2 + c_real;
        z_imag = new_z_imag;
    }
    return MAX_ITER;
}

// Векторизованное вычисление блока из 4 пикселей (SSE)
void compute_block4_sse(float c_real[4], float c_imag, int iteration_counts[4]) 
{
    // Загружаем 4 действительные части C
    __m128 cr = _mm_loadu_ps(c_real);      // необязательно выровнено, поэтому loadu
    __m128 ci = _mm_set1_ps(c_imag);       // одна мнимая часть для всех
    __m128 four = _mm_set1_ps(MAND_EXIT);   // порог 4 для сравнения

    __m128 z_real = _mm_setzero_ps();           
    __m128 z_imag = _mm_setzero_ps();           

    char mask = 0xF;                        // биты: 1111 – все 4 активны

    for (int iter = 0; iter < MAX_ITER && mask != 0; iter++) 
    {
        // |z|^2 = zr^2 + zi^2
        __m128 z_real_sq = _mm_mul_ps(z_real, z_real);
        __m128 z_imag_sq = _mm_mul_ps(z_imag, z_imag);
        __m128 abs_sq = _mm_add_ps(z_real_sq, z_imag_sq);

        __m128 cmp = _mm_cmpgt_ps(abs_sq, four);
        char new_mask = _mm_movemask_ps(cmp);   // биты для вышедших на этой итерации
        char exited = new_mask & mask;          // только из ещё активных

        if (exited) 
        {
            // Запоминаем номер итерации для вышедших
            for (int i = 0; i < 4; i++) 
            {
                if (exited & (1 << i)) 
                    iteration_counts[i] = iter;
            }
            mask &= ~exited;                  // удаляем вышедшие из активных
            if (mask == 0) 
                break;             // все вышли – досрочно
        }

        // Z_{n+1} = Z_n^2 + C  (вычисляем для всех четырёх, для неактивных – лишние, но безвредно)
        __m128 new_z_real = _mm_add_ps(_mm_sub_ps(z_real_sq, z_imag_sq), cr);
        __m128 new_z_imag = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(2.0f), _mm_mul_ps(z_real, z_imag)), ci);
        z_real = new_z_real;
        z_imag = new_z_imag;
    }

    // Оставшиеся активные точки получают максимальное число итераций
    if (mask) 
    {
        for (int i = 0; i < 4; i++) 
        {
            if (mask & (1 << i))
                iteration_counts[i] = MAX_ITER;
        }
    }
}

// Отрисовка фрактала с использованием SSE-блоков
void render_mandelbrot(Image *img, Borders bor) 
{
    const float dx = (bor.xmax - bor.xmin) / WIDTH;
    const float dy = (bor.ymax - bor.ymin) / HEIGHT;
    uint32_t *pixels = (uint32_t *)img->data;

    for (int y = 0; y < HEIGHT; y++) {
        const float c_imag = bor.ymin + y * dy;

        int x = 0;
        for (; x <= WIDTH - 4; x += 4) 
        {
            float c_real[4] = {
                bor.xmin + (x + 0) * dx,
                bor.xmin + (x + 1) * dx,
                bor.xmin + (x + 2) * dx,
                bor.xmin + (x + 3) * dx
            };
            int iter_counts[4] = {};
            compute_block4_sse(c_real, c_imag, iter_counts);

            for (int i = 0; i < 4; i++)
                pixels[y * WIDTH + (x + i)] = Palette[iter_counts[i]];

        }

        // Остаток строки (если ширина не кратна 4)
        for (; x < WIDTH; x++) 
        {
            float c_real = bor.xmin + x * dx;
            int iter = compute_mandelbrot_pixel(c_real, c_imag);
            pixels[y * WIDTH + x] = Palette[iter];
        }
    }
}

void handle_input(Borders *bor) 
{
    const float moveStep = (bor->xmax - bor->xmin) * 0.05;

    if (IsKeyDown(KEY_W)) { bor->ymin -= moveStep; bor->ymax -= moveStep; }
    if (IsKeyDown(KEY_S)) { bor->ymin += moveStep; bor->ymax += moveStep; }
    if (IsKeyDown(KEY_A)) { bor->xmin -= moveStep; bor->xmax -= moveStep; }
    if (IsKeyDown(KEY_D)) { bor->xmin += moveStep; bor->xmax += moveStep; }
    if (IsKeyPressed(KEY_C))
    {
        bor->xmin = -2.5; 
        bor->xmax =  1.5;
        bor->ymin = -2.0;
        bor->ymax =  2.0;     
    }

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