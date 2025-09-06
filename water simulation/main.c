#include <stdio.h>
#include <SDL.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#define SCREEN_HEIGHT 800
#define SCREEN_WIDTH 1200
#define COLOR_WHITE 0xFFFFFF
#define COLOR_BLACK 0x000000
#define COLOR_BLUE 0x34c3eb
#define COLOR_DARK_BLUE 0x1a6199
#define COLOR_GRAY 0x1f1f1f
#define CELL_SIZE 10
#define LINE_WIDTH 2
#define COLUMNS (SCREEN_WIDTH / CELL_SIZE)
#define ROWS (SCREEN_HEIGHT / CELL_SIZE)
#define SOLID_TYPE 1
#define WATER_TYPE 0

// Enhanced physics constants for better water simulation
#define GRAVITY 0.4        
#define FLOW_RATE 0.15   
#define MAX_PRESSURE 2.5    
#define MIN_FLOW 0.001    
#define MAX_VELOCITY 2.5   
#define DAMPING 0.92       
#define VISCOSITY 0.04     // not working as intended yet
#define VERTICAL_FLOW_MULTIPLIER 1.4
#define HORIZONTAL_FLOW_MULTIPLIER 0.9
#define SPLASH_THRESHOLD 0.7 

struct Cell {
    int type;          
    double fill_level;  // Water fill level (0 to 1)
    double velocity_y;  // Vertical velocity
    double velocity_x;  // Horizontal velocity
    double pressure;    // Water pressure
    int x, y;           // Cell coordinates
    double foam;        // Foam/bubble effect (0 to 1)
};

float rand_float() {
    return (float)rand() / RAND_MAX;
}

// Enhanced draw_cell with improved water visuals
void draw_cell(SDL_Surface* surface, struct Cell cell) {
    int pixel_x = cell.x * CELL_SIZE;
    int pixel_y = cell.y * CELL_SIZE;
    SDL_Rect cell_rect = { pixel_x, pixel_y, CELL_SIZE, CELL_SIZE };

    if (cell.type == SOLID_TYPE) {
        // Improved textured stone-like appearance
        Uint8 noise = rand_float() * 30;
        Uint32 color = SDL_MapRGB(surface->format, 200 - noise, 200 - noise, 200 - noise);
        SDL_FillRect(surface, &cell_rect, color);
        // Add subtle shadow and highlight for 3D effect
        SDL_Rect shadow = { pixel_x, pixel_y + CELL_SIZE - 2, CELL_SIZE, 2 };
        SDL_FillRect(surface, &shadow, COLOR_GRAY);
        SDL_Rect highlight = { pixel_x, pixel_y, CELL_SIZE, 1 };
        SDL_FillRect(surface, &highlight, SDL_MapRGB(surface->format, 220, 220, 220));
    }
    else if (cell.type == WATER_TYPE && cell.fill_level > 0) {
        int water_height = (int)(cell.fill_level * CELL_SIZE);
        int empty_height = CELL_SIZE - water_height;
        SDL_Rect water_rect = { pixel_x, pixel_y + empty_height, CELL_SIZE, water_height };

        // Enhanced water color gradient based on depth, velocity and pressure
        float velocity_magnitude = fabs(cell.velocity_x) + fabs(cell.velocity_y);
        Uint8 blue = (Uint8)(180 + (75 * cell.fill_level) - (20 * velocity_magnitude));
        Uint8 green = (Uint8)(20 + 60 * cell.fill_level - (10 * cell.pressure)); // Dynamic green
        Uint8 red = (Uint8)(10 * cell.fill_level + (5 * velocity_magnitude)); // More red for fast movement
        Uint32 color = SDL_MapRGB(surface->format, red, green, blue);

        SDL_FillRect(surface, &cell_rect, COLOR_BLACK);
        SDL_FillRect(surface, &water_rect, color);

        // Enhanced dynamic ripple/wave effect
        if (cell.fill_level > 0.1 && velocity_magnitude > 0.2) {
            int num_ripples = (int)(velocity_magnitude * 3);
            for (int i = 0; i < num_ripples && i < 3; i++) {
                if (rand_float() < 0.4) {
                    int ripple_y = pixel_y + empty_height + (int)(water_height * rand_float());
                    int ripple_width = (int)((CELL_SIZE - 2) * (0.5 + 0.5 * rand_float()));
                    int ripple_x = pixel_x + (CELL_SIZE - ripple_width) / 2;
                    SDL_Rect ripple = { ripple_x, ripple_y, ripple_width, 1 };
                    Uint32 ripple_color = SDL_MapRGB(surface->format,
                        255,
                        255,
                        255 - (Uint8)(50 * cell.fill_level));
                    SDL_FillRect(surface, &ripple, ripple_color);
                }
            }
        }

        // Enhanced surface foam/bubbles based on turbulence
        if (cell.foam > 0.1) {
            int foam_size = (int)(cell.foam * 3);
            if (foam_size > 0) {
                SDL_Rect foam_rect = {
                    pixel_x + (int)(rand_float() * (CELL_SIZE - foam_size)),
                    pixel_y + empty_height + (int)(rand_float() * 3),
                    foam_size,
                    foam_size
                };
                Uint32 foam_color = SDL_MapRGB(surface->format, 255, 255, 255);
                SDL_FillRect(surface, &foam_rect, foam_color);
            }
        }

        // Enhanced surface sheen/reflection
        if (cell.fill_level > 0.4 && rand_float() < 0.15) {
            int sheen_width = (int)((CELL_SIZE - 4) * (0.3 + 0.7 * rand_float()));
            SDL_Rect sheen = {
                pixel_x + (CELL_SIZE - sheen_width) / 2,
                pixel_y + empty_height,
                sheen_width,
                1
            };
            Uint32 sheen_color = SDL_MapRGB(surface->format, 255, 255, 255);
            SDL_FillRect(surface, &sheen, sheen_color);
        }
    }
    else {
        SDL_FillRect(surface, &cell_rect, COLOR_BLACK);
    }
}

void draw_grid(SDL_Surface* surface) {
    Uint32 light_gray = SDL_MapRGB(surface->format, 30, 30, 30); // Darker, less intrusive grid
    for (int i = 0; i < COLUMNS; i++) {
        SDL_Rect column = { i * CELL_SIZE, 0, LINE_WIDTH, SCREEN_HEIGHT };
        SDL_FillRect(surface, &column, light_gray);
    }
    for (int j = 0; j < ROWS; j++) {
        SDL_Rect row = { 0, j * CELL_SIZE, SCREEN_WIDTH, LINE_WIDTH };
        SDL_FillRect(surface, &row, light_gray);
    }
}

void draw_environment(SDL_Surface* surface, struct Cell environment[ROWS][COLUMNS]) {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) {
            draw_cell(surface, environment[i][j]);
        }
    }
}

void initialize_environment(struct Cell environment[ROWS][COLUMNS]) {
    srand(time(NULL));
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) {
            environment[i][j] = (struct Cell){
                .type = WATER_TYPE,
                .fill_level = 0,
                .velocity_y = 0,
                .velocity_x = 0,
                .pressure = 0,
                .x = j,
                .y = i,
                .foam = 0
            };
        }
    }
}

// Enhanced simulation with better physics and visual effects
void simulation_step(struct Cell environment[ROWS][COLUMNS]) {
    // First pass: Calculate new fill levels
    for (int i = ROWS - 1; i >= 0; i--) {
        for (int j = 0; j < COLUMNS; j++) {
            struct Cell* cell = &environment[i][j];
            cell->fill_level = fmax(0.0, fmin(1.0, cell->fill_level));

            if (cell->type == WATER_TYPE && cell->fill_level > 0) {
                // Enhanced vertical flow
                if (i < ROWS - 1) {
                    struct Cell* below = &environment[i + 1][j];
                    if (below->type == WATER_TYPE && below->fill_level < 1.0) {
                        double capacity = 1.0 - below->fill_level;
                        double flow = fmin(cell->fill_level * GRAVITY * VERTICAL_FLOW_MULTIPLIER, capacity);
                        flow *= (1.0 - VISCOSITY);
                        if (flow > MIN_FLOW) {
                            cell->fill_level -= flow;
                            below->fill_level += flow;
                            below->velocity_y += flow * 1.2; // Increased momentum

                            // Add splash/foam effect for rapid vertical movement
                            if (flow > SPLASH_THRESHOLD) {
                                below->foam = fmin(below->foam + flow * 0.5, 1.0);
                            }
                        }
                    }
                    else if (below->type == SOLID_TYPE && cell->velocity_y > 0.5) {
                        // Splash effect when hitting solid surface
                        cell->foam = fmin(cell->foam + cell->velocity_y * 0.3, 1.0);

                        // Enhanced horizontal dispersion when hitting obstacles
                        cell->velocity_x += (rand_float() - 0.5) * cell->velocity_y * 0.8;
                        cell->velocity_y *= -0.3; // Bounce effect
                    }
                }

                // Enhanced horizontal spreading with improved momentum transfer
                for (int dx = -1; dx <= 1; dx += 2) {
                    int nx = j + dx;
                    if (nx >= 0 && nx < COLUMNS) {
                        struct Cell* neighbor = &environment[i][nx];
                        if (neighbor->type == WATER_TYPE && neighbor->fill_level < cell->fill_level) {
                            double level_diff = cell->fill_level - neighbor->fill_level;
                            double flow = level_diff * FLOW_RATE * HORIZONTAL_FLOW_MULTIPLIER;
                            flow = fmin(flow, cell->fill_level * 0.7); // Higher limit for smoother flow
                            flow = fmin(flow, 1.0 - neighbor->fill_level);
                            flow *= (1.0 - VISCOSITY);

                            if (flow > MIN_FLOW) {
                                cell->fill_level -= flow;
                                neighbor->fill_level += flow;
                                neighbor->velocity_x += flow * dx * 1.0;

                                // Transfer some vertical momentum
                                neighbor->velocity_y += cell->velocity_y * flow * 0.5;
                            }
                        }
                        else if (neighbor->type == SOLID_TYPE && fabs(cell->velocity_x) > 0.3) {
                            // Splash effect when hitting walls horizontally
                            cell->foam = fmin(cell->foam + fabs(cell->velocity_x) * 0.2, 1.0);
                            cell->velocity_x *= -0.3; // Bounce effect
                        }
                    }
                }

                // Enhanced pressure distribution with wave simulation
                double pressure = fmin(cell->fill_level * 1.2 - 0.2, MAX_PRESSURE);
                cell->pressure = pressure;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dy == 0 && dx == 0) continue;
                        int nx = j + dx;
                        int ny = i + dy;
                        if (nx >= 0 && nx < COLUMNS && ny >= 0 && ny < ROWS) {
                            struct Cell* neighbor = &environment[ny][nx];
                            if (neighbor->type == WATER_TYPE && neighbor->fill_level < cell->fill_level) {
                                double flow = pressure * FLOW_RATE * 0.8;
                                flow = fmin(flow, cell->fill_level * 0.4);
                                flow = fmin(flow, 1.0 - neighbor->fill_level);
                                flow *= (1.0 - VISCOSITY);

                                if (flow > MIN_FLOW) {
                                    cell->fill_level -= flow;
                                    neighbor->fill_level += flow;

                                    // Transfer momentum in the direction of flow
                                    neighbor->velocity_x += dx * flow * 0.5;
                                    neighbor->velocity_y += dy * flow * 0.5;
                                }
                            }
                        }
                    }
                }

                // Improved physics with better damping for more natural flow
                cell->velocity_y = fmax(-MAX_VELOCITY, fmin(MAX_VELOCITY, cell->velocity_y * DAMPING));
                cell->velocity_x = fmax(-MAX_VELOCITY, fmin(MAX_VELOCITY, cell->velocity_x * DAMPING));

                // Gradually reduce foam/bubbles
                cell->foam = fmax(0.0, cell->foam - 0.01);
            }
        }
    }
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Enhanced Liquid Simulation", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
    if (!window) {
        printf("Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Surface* surface = SDL_GetWindowSurface(window);
    if (!surface) {
        printf("Surface creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    struct Cell environment[ROWS][COLUMNS];
    initialize_environment(environment);

    int simulation_running = 1;
    SDL_Event event;
    int current_type = SOLID_TYPE;
    int delete_mode = 0;

    while (simulation_running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                simulation_running = 0;
            }
            if (event.type == SDL_MOUSEBUTTONDOWN || (event.type == SDL_MOUSEMOTION && event.motion.state)) {
                int cell_x = event.motion.x / CELL_SIZE;
                int cell_y = event.motion.y / CELL_SIZE;
                if (cell_x >= 0 && cell_x < COLUMNS && cell_y >= 0 && cell_y < ROWS) {
                    struct Cell* cell = &environment[cell_y][cell_x];
                    if (delete_mode) {
                        cell->type = WATER_TYPE;
                        cell->fill_level = 0;
                        cell->velocity_x = 0;
                        cell->velocity_y = 0;
                        cell->foam = 0;
                    }
                    else {
                        cell->type = current_type;
                        if (current_type == WATER_TYPE) {
                            cell->fill_level = fmin(cell->fill_level + 0.4, 1.0); // Faster water addition

                            // Add initial velocity for more dynamic water addition
                            cell->velocity_y = 0.5;
                            cell->velocity_x = (rand_float() - 0.5) * 0.3;
                        }
                        else {
                            cell->fill_level = 0;
                            cell->foam = 0;
                        }
                    }
                }
            }
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_SPACE) {
                    current_type = !current_type;
                    printf("Switched to %s\n", current_type == SOLID_TYPE ? "Solid" : "Water");
                }
                if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    delete_mode = !delete_mode;
                    printf("Delete mode: %s\n", delete_mode ? "On" : "Off");
                }
                // Add reset functionality when ESC key is pressed
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    printf("Resetting simulation...\n");
                    initialize_environment(environment);
                }
            }
        }

        simulation_step(environment);
        draw_environment(surface, environment);
        draw_grid(surface);
        SDL_UpdateWindowSurface(window);
        SDL_Delay(10); // Faster update for smoother animation (~100 FPS)
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}