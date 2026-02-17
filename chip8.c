#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "SDL.h"
#include "SDL_error.h"
#include "SDL_events.h"
#include "SDL_keycode.h"
#include "SDL_log.h"
#include "SDL_render.h"
#include "SDL_timer.h"
#include "SDL_video.h"

// SDL Container Object
typedef struct {
  SDL_Window *window;
  SDL_Renderer *renderer;
} sdl_t;

// Emulator configuration object
typedef struct {
  uint16_t window_width;  // SDL window width
  uint16_t window_height; // SDL window height
  uint32_t fg_color;      // Foreground color RGBA8888
  uint32_t bg_color;      // Background color RGBA8888
  uint32_t scale_factor;  // Amount to scale a CHIP8 pixel by (20x will be a 20x
                          // larger window)
} confit_t;

// Emulator States
typedef enum {
  QUIT,
  RUNNING,
  PAUSED,
} emulator_state_t;

// CHIP8 Machine Object
typedef struct {
  emulator_state_t state;
} chip8_t;

// Initialize SDL
bool init_sdl(sdl_t *sdl, const confit_t config) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
    SDL_Log("Could not initialize SDL! %s\n", SDL_GetError());
    return false;
  }

  // Create window
  sdl->window = SDL_CreateWindow("CHIP8 Emulator", SDL_WINDOWPOS_CENTERED,
                                 SDL_WINDOWPOS_CENTERED,
                                 config.window_width * config.scale_factor,
                                 config.window_height * config.scale_factor, 0);
  // Error getting window info
  if (!sdl->window) {
    SDL_Log("Could not create SDL window %s\n", SDL_GetError());
    return false;
  }

  // Render window
  sdl->renderer = SDL_CreateRenderer(
      sdl->window, -1, SDL_RENDERER_ACCELERATED); // allow hardware acceleration
  if (!sdl->renderer) {
    SDL_Log("Could not render SDL window %s\n", SDL_GetError());
    return false;
  }

  return true; // Success
}

// Set up initial emulator config from args
bool set_config_from_args(confit_t *config, const int argc, char **argv) {

  // Set defaults
  *config = (confit_t){
      .window_width = 64,     // CHIP8 original X resolution
      .window_height = 32,    // CHIP8 original Y resolution
      .fg_color = 0xFFFFFFFF, // WHITE
      .bg_color = 0xFFFF00FF, // YELLOW
      .scale_factor = 20,     // Default resolution will be 1280xx640
  };

  // Override defaults from passed in arguments
  for (int i = 1; i < argc; i++) {
    (void)argv[i]; // NOTE: Prevent compiler from unused variables argc/argv
    // ...
  };

  return true;
}

// Initialize CHIP8 machine
bool init_chip8(chip8_t *chip8) {
  chip8->state = RUNNING; // Default machine state on RUNNING
  return true;            // Success
}

// Final cleanup: shutdown SDL subsystems
void final_cleanup(const sdl_t sdl) {
  SDL_DestroyRenderer(sdl.renderer);
  SDL_DestroyWindow(sdl.window);
  SDL_Quit();
}

// Clear screen / SDL Window to background color
void clear_screen(const confit_t config, const sdl_t sdl) {
  const uint8_t r = (config.bg_color >> 24) & 0xFF;
  const uint8_t g = (config.bg_color >> 16) & 0xFF;
  const uint8_t b = (config.bg_color >> 8) & 0xFF;
  const uint8_t a = (config.bg_color >> 0) & 0xFF;
  SDL_SetRenderDrawColor(sdl.renderer, r, g, b, a);
  SDL_RenderClear(sdl.renderer);
}

// Update window with changes
void update_screen(const sdl_t sdl) {
  // BUG: Mac needs screen cleared before present each time
  SDL_RenderClear(sdl.renderer);

  // Present the backbuffer
  SDL_RenderPresent(sdl.renderer);
}

void handle_input(chip8_t *chip8) {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    switch (event.type) {
    case SDL_QUIT:
      // Exit window; End program
      chip8->state = QUIT; // Will exit main emulator loop
      return;

    case SDL_KEYDOWN:
      switch (event.key.keysym.sym) {
      case SDLK_ESCAPE:
        // Escape key; Exit window & End program
        chip8->state = QUIT;
        return;
      default:
        break;
      }
      break;

    case SDL_KEYUP:
      break;

    default:
      break;
    }
  }
}

int main(int argc, char **argv) {

  // Initialize emulator config/options
  confit_t config = {0};
  if (!set_config_from_args(&config, argc, argv))
    exit(EXIT_FAILURE);

  // Initialize SDL
  sdl_t sdl = {0}; // declare var sdl with sdl_t members
  if (!init_sdl(&sdl, config))
    exit(EXIT_FAILURE);

  // Initialize CHIP8 machine
  chip8_t chip8 = {0};
  if (!init_chip8(&chip8))
    exit(EXIT_FAILURE);

  // Initial screen clear to background color
  clear_screen(config, sdl);

  // Main emulator loop
  while (chip8.state != QUIT) {
    // Handle user input
    handle_input(&chip8);

    // Get_time():
    // Emulate CHIP8 Instruction
    // Get_time() elapsed since last get_time();

    // Draw to screen at ~60Hz (16.67ms)
    SDL_Delay(16);

    // BUG: Mac needs events to believe app not hung
    SDL_PumpEvents();

    // Update window with changes
    update_screen(sdl);
  }

  // Final cleanup: cleanup heap allocations
  final_cleanup(sdl);

  exit(EXIT_SUCCESS);
}
