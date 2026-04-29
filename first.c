#include "raylib.h"
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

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
void build_palette(void);
int compute_mandelbrot_pixel(float c_real, float c_imag);
void compute_block4_sse(float c_real[4], float c_imag, int iteration_counts[4]);
void render_mandelbrot(Image *img, struct Borders bor);
void handle_input(struct Borders *bor);


int main() 
{
    InitWindow(WIDTH, HEIGHT, "Mandelbrot"); // Инициализация окна
    build_palette();    //Инициализация палитры

    Image img = GenImageColor(WIDTH, HEIGHT, BLACK); // Создаю изображение
    Texture2D tex = LoadTextureFromImage(img);  // Загружаю изображение в текстуру

    struct Borders bor = {-2.5, 1.5, -2.0, 2.0};

    while (!WindowShouldClose()) 
    {
        handle_input(&bor); // Обработка ввода

        clock_t start = clock(); // Для измерения FPS
        render_mandelbrot(&img, bor); // Рисую фрактал
        clock_t finish = clock();

        UpdateTexture(tex, img.data); // Обновляю текстуру новыми пикселями

        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(tex, 0, 0, WHITE);
            
        int fps = CLOCKS_PER_SEC / (finish - start);
        DrawText(TextFormat("FPS: %d", fps), 10, 10, 20, RAYWHITE);
        EndDrawing();
    }

    UnloadTexture(tex); // Выгружаю из  памяти текстуру
    UnloadImage(img);  // Вынпудаю из памяти изображение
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

void handle_input(struct Borders *bor) 
{
    const float moveStep = (bor->xmax - bor->xmin) * 0.05;

    // Перемещение
    if (IsKeyDown(KEY_W)) { bor->ymin -= moveStep; bor->ymax -= moveStep; }
    if (IsKeyDown(KEY_S)) { bor->ymin += moveStep; bor->ymax += moveStep; }
    if (IsKeyDown(KEY_A)) { bor->xmin -= moveStep; bor->xmax -= moveStep; }
    if (IsKeyDown(KEY_D)) { bor->xmin += moveStep; bor->xmax += moveStep; }

    // Зум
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

// Отрисовка фрактала в буфер пикселей
void render_mandelbrot(Image *img, struct Borders bor) 
{
    float dx = (bor.xmax - bor.xmin) / WIDTH;
    float dy = (bor.ymax - bor.ymin) / HEIGHT;
    uint32_t *pixels = (uint32_t *)img->data;

    for (int y = 0; y < HEIGHT; y++) 
    {
        float cy = bor.ymin + y * dy;
        for (int x = 0; x < WIDTH; x++) 
        {
            float cx = bor.xmin + x * dx;
            int iter = CalculateMandelbrot(cx, cy);
            pixels[y * WIDTH + x] = Palette[iter];
        }
    }
}