#include "core.h"

int initSDL(SDL_Window **out_window, SDL_Renderer **out_renderer) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }

    *out_window = SDL_CreateWindow("Emulador", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, GRID_WIDTH * CELL_SIZE, GRID_HEIGHT * CELL_SIZE, 0);
    if (*out_window == NULL) {
        fprintf(stderr, "Window could not be created! SDL_Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    *out_renderer = SDL_CreateRenderer(*out_window, -1, SDL_RENDERER_ACCELERATED);
    if (*out_renderer == NULL) {
        *out_renderer = SDL_CreateRenderer(*out_window, -1, SDL_RENDERER_SOFTWARE);
    }

    if (*out_renderer == NULL) {
        fprintf(stderr, "Renderer could not be created! SDL Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(*out_window);
        SDL_Quit();
        return 1;
    }

    return 0;
}




//Función para pintar un pixel específico

// Función para pintar un pixel específico con un color dado
void paintPixel(SDL_Renderer *render_ctx, int x, int y, int colorDecimal) {
    SDL_Rect pixelRect = {x * CELL_SIZE, y * CELL_SIZE, CELL_SIZE, CELL_SIZE};

    // Extracción de los componentes RGB del color decimal
    Uint8 red = (Uint8)((colorDecimal >> 16) & 0xFF);  // Desplaza 16 bits y máscara con 0xFF
    Uint8 green = (Uint8)((colorDecimal >> 8) & 0xFF);  // Desplaza 8 bits y máscara con 0xFF
    Uint8 blue = (Uint8)(colorDecimal & 0xFF);  // Máscara con 0xFF para obtener el componente azul

    // Configurar el color de dibujo en SDL
    SDL_SetRenderDrawColor(render_ctx, red, green, blue, 255);  // El último valor (255) es para la opacidad

    // Dibujar el rectángulo (pixel) en el renderizador
    SDL_RenderFillRect(render_ctx, &pixelRect);
}

static void renderFramebuffer(SDL_Renderer *render_ctx) {
    Uint64 render_start_counter = SDL_GetPerformanceCounter();

    SDL_SetRenderDrawColor(render_ctx, 0, 0, 0, 255);
    SDL_RenderClear(render_ctx);

    for (int i = 0; i < FRAMEBUFFER_SIZE; ++i) {
        int color = colores_guardados[i];
        if (color == 0) {
            continue;
        }

        int x = i % GRID_WIDTH;
        int y = i / GRID_WIDTH;
        paintPixel(render_ctx, x, y, color);
    }

    SDL_RenderPresent(render_ctx);

    Uint64 render_end_counter = SDL_GetPerformanceCounter();
    double render_ms = ((double)(render_end_counter - render_start_counter) * 1000.0) / (double)SDL_GetPerformanceFrequency();
    statsRecordRender(render_ms);
}

void maybeRenderFramebuffer(SDL_Renderer *render_ctx, bool force) {
    if (render_ctx == NULL || !framebuffer_dirty) {
        return;
    }

    Uint32 now = SDL_GetTicks();
    if (!force && render_interval_ms > 0 && (now - last_render_ticks) < render_interval_ms) {
        return;
    }

    renderFramebuffer(render_ctx);
    framebuffer_dirty = false;
    last_render_ticks = now;

    if (render_delay_ms > 0) {
        SDL_Delay((Uint32)render_delay_ms);
    }
}


void updateGraphics(SDL_Renderer *render_ctx, int x, int y, int color) {
    (void)render_ctx;
    (void)x;
    (void)y;
    (void)color;
    framebuffer_dirty = true;
}



void handleSDLEvents(bool *quit, DiccionarioData *diccionario_data, InstructionDiccionario *instructionTable, Diccionario_registros *registerTable, Coordenada *coordTable) {    SDL_Event e;
    (void)diccionario_data;
    (void)instructionTable;
    (void)registerTable;
    (void)coordTable;


    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            *quit = true;
        } else if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_ESCAPE) { // Revisa si la tecla presionada es ESC
                *quit = true;

            } 
        }
    }
}
