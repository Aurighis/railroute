#include "web.h"
#include "curl/urlapi.h"
#include "log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <curl/easy.h>

static CURL *curl = NULL;

WebResponse createWebResponse() {
    return (WebResponse){
        .contents = NULL,
        .len = 0
    };
}

int createCurl() {
    curl = curl_easy_init();
    if(!curl) {
        return 0;
    }
    return 1;
}

void destroyCurl() {
    curl_easy_cleanup(curl);
}

void cleanupWebResponse(WebResponse *response) {
    free(response->contents);
    response->len = 0;
    response->contents = NULL;
}

size_t webrequestCallback(char *data, size_t size, size_t nmemb, WebResponse *response) {
    // technically, size is always 1, but let's just do stuff properly
    size_t newLength = response->len + size*nmemb;

    // try reallocate memory
    response->contents = realloc(response->contents, newLength + 1);
    if (response->contents == NULL) {
        log_fatal("Out of memory hihi\n");
        exit(EXIT_FAILURE);
    }
    // copy chunk of data into response
    memcpy(response->contents + response->len, data, size*nmemb);
    response->contents[newLength] = '\0';
    response->len = newLength;

    return size * nmemb;
}

bool callOverpassAPI(char *query, char *apiKey, WebResponse *webResponse) {
    WebResponse response = createWebResponse();
    CURLUcode rc;
    CURLU *url = curl_url();
    // TODO: very important::::: do acyual checks for return codes !!! <3
    int size = 1024;
    char *endPoint = malloc(sizeof(char) * size);
    snprintf(endPoint, size, "/v1/%s/interpreter", apiKey);
    rc = curl_url_set(url, CURLUPART_URL, "https://api.overpass.ch", 0);
    rc = curl_url_set(url, CURLUPART_PATH, endPoint, 0);
    rc = curl_url_set(url, CURLUPART_QUERY, query, CURLU_URLENCODE | CURLU_APPENDQUERY);
    char *encodedUrl;
    if(!rc) {
        rc = curl_url_get(url, CURLUPART_URL, &encodedUrl, 0);
        if(rc != 0) {
            log_error("Could not read URL");
            return false;
        }
    } else {
        log_error("Could not create URL");
        return false;
    }
    
    log_debug("%s", encodedUrl);
    curl_easy_setopt(curl, CURLOPT_URL, encodedUrl);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, webrequestCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    CURLcode result = curl_easy_perform(curl); // this blocks until response!
    curl_free(encodedUrl);
    free(endPoint);
    if(result != CURLE_OK) {
        log_error("curl error: %s", curl_easy_strerror(result));
        cleanupWebResponse(&response);
        return false;
    }

    const char *fileName = "download.xml"; // TODO: put file handling elsewhere :3
    log_debug("Saving to %s", fileName);
    FILE *outputFile = fopen(fileName, "w");
    fprintf(outputFile, "%s", response.contents);
    fclose(outputFile);
    log_debug("Saved!");
    *webResponse = response;
    return true;
}