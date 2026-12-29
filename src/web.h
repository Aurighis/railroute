#ifndef SDLSTUFF_WEB_H
#define SDLSTUFF_WEB_H

#include <stdlib.h>
#include <stdbool.h>

typedef struct WebResponse {
  char *contents;
  size_t len;
} WebResponse;

WebResponse createWebResponse();

int createCurl();

void destroyCurl();

void cleanupWebResponse(WebResponse *response);

size_t webrequestCallback(char *data, size_t size, size_t nmemb, WebResponse *response);

bool callOverpassAPI(char *query, char *apiKey, WebResponse *webResponse);

#endif // SDLSTUFF_WEB_H