#include "log.h"
#include "worldbuilder.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_video.h>
#include <errno.h>
#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <curl/curl.h>
#include <curl/easy.h>

#include "web.h"

#include <stdlib.h>

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static CURL *curl = NULL;
static RailwayWorld world;

// Runs at startup
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
    // Create the window
    if (!SDL_CreateWindowAndRenderer("Hello World", 800, 600, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        log_fatal("Couldn't create window and renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    // Create curl context
    int curlSuccess = createCurl();
    if (!curlSuccess) {
        log_fatal("Failed to initialize CURL");
        return SDL_APP_FAILURE;
    }

    log_info("Initialized!");

    return SDL_APP_CONTINUE;
}

// Runs when an event (mouse input, keypresses, etc) occurs.
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    if (event->type == SDL_EVENT_KEY_DOWN && event->key.scancode == SDL_SCANCODE_ESCAPE) {
        return SDL_APP_SUCCESS;
    }
    if (event->type == SDL_EVENT_KEY_DOWN && event->key.scancode == SDL_SCANCODE_SPACE) {
        const char *queryFormat = "data=[timeout:400];\n"
            "area[\"name:en\"=\"%s\"]->.boundaryarea;\n"
            "(\n"
            "way[\"railway\"=\"rail\"](area.boundaryarea);\n"
            "way[\"railway\"=\"narrow_gauge\"](area.boundaryarea);\n"
            ");\n"
            "out meta geom;\n"
            ">;\n"
            "out skel qt;";
        const char* country = "Montenegro";
        size_t needed = snprintf(NULL, 0, queryFormat, country, strerror(errno), errno) + 1;
        char *queryBuffer = malloc(needed);
        sprintf(queryBuffer, queryFormat, country, strerror(errno), errno);

        WebResponse data;
        bool dataResponse = callOverpassAPI(queryBuffer, getenv("OVERPASS_API_KEY"), &data); // TODO: Check that the key isn't null!
        free(queryBuffer);
    }
    if (event->type == SDL_EVENT_KEY_DOWN && event->key.scancode == SDL_SCANCODE_M) {
        loadWorld("download.xml", &world);
    }

    return SDL_APP_CONTINUE;
}

// Runs once per frame
SDL_AppResult SDL_AppIterate(void *appstate) {
    const char *message = "Hello World!";
    int w = 0, h = 0;
    float x, y;
    const float scale = 4.0f;

    /* Center the message and scale it up */
    SDL_GetCurrentRenderOutputSize(renderer, &w, &h);
    SDL_SetRenderScale(renderer, scale, scale);
    x = ((w / scale) - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * SDL_strlen(message)) / 2;
    y = ((h / scale) - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE) / 2;

    /* Draw the message */
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, x, y, message);
    SDL_RenderPresent(renderer);

    return SDL_APP_CONTINUE;
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    cleanupWorld(&world);
    destroyCurl();
}
