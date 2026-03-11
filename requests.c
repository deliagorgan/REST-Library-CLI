#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "requests.h"


#define BUFLEN 4096
#define LINELEN 1000

char *compute_post_request(char *host, char *url, char* content_type, char **body_data,
                            int body_data_fields_count, char *JWT, char *cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    char *body_data_buffer = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL and protocol type
    sprintf(line, "POST %s HTTP/1.1", url);
    // compute message 
    strcat(message, line);
    strcat(message, "\r\n");

    // Step 2: add the host
    sprintf(line, "Host: %s", host);
    strcat(message, line);
    strcat(message, "\r\n");
    /* Step 3: add necessary headers (Content-Type and Content-Length are mandatory)
            in order to write Content-Length you must first compute the message size
    */

    if (JWT != NULL) {
        sprintf(line, "Authorization: Bearer %s", JWT);
        strcat(message, line);
        strcat(message, "\r\n");
    }

    int len = 0;
    for(int i = 0; i < body_data_fields_count; i++) {
        strcat(body_data_buffer, body_data[i]);
        len += strlen(body_data[i]);
    }

    sprintf(line, "Content-Type: %s", content_type);
    strcat(message, line);
    strcat(message, "\r\n");
    sprintf(line, "Content-Length: %d", len);
    strcat(message, line);
    strcat(message, "\r\n");
    sprintf(line, "Connection: keep-alive");
    strcat(message, line);
    strcat(message, "\r\n");
    
    // Step 4 (optional): add cookies
    if (cookies != NULL) {
       sprintf(line, "Cookie: %s", cookies);
        // char *temp = calloc(LINELEN, sizeof(char));

        // for(int i = 1; i < cookies_count; i++) {
        //     sprintf(temp, "; %s", cookies[i]);
        //     strcat(line, temp);
        // }

        // free(temp);
        strcat(message, line);
        strcat(message, "\r\n");
    }
    // Step 5: add new line at end of header
    //strcat(message, "");
    strcat(message, "\r\n");
    // Step 6: add the actual payload data
    memset(line, 0, LINELEN);
    strcat(message, body_data_buffer);

    free(line);
    free(body_data_buffer);
    return message;
}


char *compute_get_request(char *host, char *url, char *query_params, char *JWT,
                            char *cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL, request params (if any) and protocol type
    if (query_params != NULL) {
        sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
    } else {
        sprintf(line, "GET %s HTTP/1.1", url);
    }

    strcat(message, line);
    strcat(message, "\r\n");
    // Step 2: add the host
    sprintf(line, "Host: %s", host);
    strcat(message, line);
    strcat(message, "\r\n");

    if (JWT != NULL) {
        sprintf(line, "Authorization: Bearer %s", JWT);
        strcat(message, line);
        strcat(message, "\r\n");
    }

    // Step 3 (optional): add headers and/or cookies, according to the protocol format
    if (cookies != NULL) {
        sprintf(line, "Cookie: %s", cookies);
        // char *temp = calloc(LINELEN, sizeof(char));
        // for (int i = 1; i < cookies_count; i++) {
        //     sprintf(temp, "; %s", cookies[i]);
        //     strcat(line, temp);
        // }
        // free(temp);
        strcat(message, line);
        strcat(message, "\r\n");
    }
   
    free(line);
    // Step 4: add final new line
    strcat(message, "");
    strcat(message, "\r\n");
    return message;
}

char *compute_delete_request(char *host, char *url, char *query_params, char *JWT,
                            char *cookies, int cookies_count){
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    sprintf(line, "DELETE %s HTTP/1.1", url);
    strcat(message, line);
    strcat(message, "\r\n");

    sprintf(line, "Host: %s", host);
    strcat(message, line);
    strcat(message, "\r\n");

    if (JWT != NULL) {
        sprintf(line, "Authorization: Bearer %s", JWT);
        strcat(message, line);
        strcat(message, "\r\n");
    }

    if (cookies != NULL) {
        sprintf(line, "Cookie: %s", cookies);
        // char *temp = calloc(LINELEN, sizeof(char));
        // for (int i = 1; i < cookies_count; i++) {
        //     sprintf(temp, "; %s", cookies[i]);
        //     strcat(line, temp);
        // }
        // free(temp);
    }
    strcat(message, line);
    strcat(message, "\r\n");
    free(line);

    strcat(message, "");
    strcat(message, "\r\n");
    return message;
}

char *compute_put_request(char *host, char *url, char* content_type, char **body_data,
                          int body_data_fields_count, char *JWT, char *cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    char *body_data_buffer = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL and protocol type
    sprintf(line, "PUT %s HTTP/1.1", url);
    strcat(message, line);
    strcat(message, "\r\n");

    // Step 2: add the host
    sprintf(line, "Host: %s", host);
    strcat(message, line);
    strcat(message, "\r\n");

    // Step 3: add optional Authorization header
    if (JWT != NULL) {
        sprintf(line, "Authorization: Bearer %s", JWT);
        strcat(message, line);
        strcat(message, "\r\n");
    }

    // Step 4: compute body length and build body buffer
    int len = 0;
    for (int i = 0; i < body_data_fields_count; i++) {
        strcat(body_data_buffer, body_data[i]);
        len += strlen(body_data[i]);
    }

    // Step 5: add Content-Type and Content-Length headers
    sprintf(line, "Content-Type: %s", content_type);
    strcat(message, line);
    strcat(message, "\r\n");

    sprintf(line, "Content-Length: %d", len);
    strcat(message, line);
    strcat(message, "\r\n");

    sprintf(line, "Connection: keep-alive");
    strcat(message, line);
    strcat(message, "\r\n");

    // Step 6: add optional Cookie header
    if (cookies != NULL) {
        sprintf(line, "Cookie: %s", cookies);
        // char *temp = calloc(LINELEN, sizeof(char));
        // for (int i = 1; i < cookies_count; i++) {
        //     sprintf(temp, "; %s", cookies[i]);
        //     strcat(line, temp);
        // }
        // free(temp);
        strcat(message, line);
        strcat(message, "\r\n");
    }

    // Step 7: end headers section
    strcat(message, "");
    strcat(message, "\r\n");

    // Step 8: add body data
    memset(line, 0, LINELEN);
    strcat(message, body_data_buffer);

    // Free used buffers
    free(line);
    free(body_data_buffer);

    return message;
}


