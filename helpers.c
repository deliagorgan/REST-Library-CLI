#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helpers.h"
#include "buffer.h"

#define BUFLEN 4096
#define LINELEN 1000


#define HEADER_TERMINATOR "\r\n\r\n"
#define HEADER_TERMINATOR_SIZE (sizeof(HEADER_TERMINATOR) - 1)
#define CONTENT_LENGTH "Content-Length: "
#define CONTENT_LENGTH_SIZE (sizeof(CONTENT_LENGTH) - 1)

void send_to_server(int sockfd, char *message)
{
    int bytes, sent = 0;
    int total = strlen(message);

    do
    {
        bytes = write(sockfd, message + sent, total - sent);

        if (bytes < 0) {
            perror("ERROR writing message to socket");
            exit(0);
        }

        if (bytes == 0) {
            break;
        }

        sent += bytes;
    } while (sent < total);

}

char *receive_from_server(int sockfd)
{
    char response[BUFLEN];
    buffer buffer = buffer_init();
    int header_end = 0;
    int content_length = 0;

    do {
        int bytes = read(sockfd, response, BUFLEN);

        if (bytes < 0){
            perror("ERROR reading response from socket");
            exit(0);
        }

        if (bytes == 0) {
            break;
        }

        buffer_add(&buffer, response, (size_t) bytes);
        
        header_end = buffer_find(&buffer, HEADER_TERMINATOR, HEADER_TERMINATOR_SIZE);

        if (header_end >= 0) {
            header_end += HEADER_TERMINATOR_SIZE;
            
            int content_length_start = buffer_find_insensitive(&buffer, CONTENT_LENGTH, CONTENT_LENGTH_SIZE);
            
            if (content_length_start < 0) {
                continue;           
            }

            content_length_start += CONTENT_LENGTH_SIZE;
            content_length = strtol(buffer.data + content_length_start, NULL, 10);
            break;
        }
    } while (1);
    size_t total = content_length + (size_t) header_end;
    
    while (buffer.size < total) {
        int bytes = read(sockfd, response, BUFLEN);

        if (bytes < 0) {
            perror("ERROR reading response from socket");
            exit(0);
        }

        if (bytes == 0) {
            break;
        }

        buffer_add(&buffer, response, (size_t) bytes);
    }
    buffer_add(&buffer, "", 1);
    return buffer.data;
}


int get_status(char *response)
{
    char number[4];
    number[0] = *(response + 9);
    number[1] = *(response + 10);
    number[2] = *(response + 11);
    number[3] = '\0';

    return atoi(number);
}

char* get_error_message(char* response) {
    char *start = strstr(response, "\"error\"");
    if (!start) return NULL;

    start = strchr(start, ':');
    if (!start) return NULL;
    start++;

    while (*start == ' ' || *start == '"') start++;

    char *end = strchr(start, '"');
    if (!end) return NULL;

    int len = end - start;
    char *error_message = calloc(len + 1, sizeof(char));
    strncpy(error_message, start, len);
    error_message[len] = '\0';

    return error_message;
}


char* get_token(char* response) {
    char *start = strstr(response, "\"token\":\"");
    if (!start) return NULL;

    start += strlen("\"token\":\"");
    char *end = strchr(start, '"');
    if (!end) return NULL;

    int len = end - start;
    char *token = calloc(len + 1, sizeof(char));
    strncpy(token, start, len);
    token[len] = '\0';

    return token;
}

void afisare_detalii_film(char * response) {
    char titlu[256] = {0}, description[256] = {0};
    int year = 0;
    float rating = 0.0;

    char *start = strstr(response, "{\"description\"");
    if (!start) start = response;

    char *ptr_titlu = strstr(start, "\"title\"");
    if (ptr_titlu) {
        ptr_titlu = strchr(ptr_titlu, ':');
        if (ptr_titlu) {
            sscanf(ptr_titlu, ": \"%255[^\"]", titlu);
        }
    }

    char *ptr_an = strstr(start, "\"year\"");
    if (ptr_an) {
        ptr_an = strchr(ptr_an, ':');
        if (ptr_an) {
            sscanf(ptr_an, ": %d", &year);
        }
    }

    char *ptr_descriere = strstr(start, "\"description\"");
    if (ptr_descriere) {
        ptr_descriere = strchr(ptr_descriere, ':');
        if (ptr_descriere) {
            sscanf(ptr_descriere, ": \"%255[^\"]", description);
        }
    }

    char *ptr_nota = strstr(start, "\"rating\"");
    if (ptr_nota) {
        ptr_nota = strchr(ptr_nota, ':');
        if (ptr_nota) {
            // transformalm in float
            sscanf(ptr_nota, ": \"%f", &rating);
        }
    }

    printf("title: %s\n", titlu);
    printf("year: %d\n", year);
    printf("description: %s\n", description);
    printf("rating: %.1f\n", rating);
}

int afisare_detalii_colectie(char * response) {
    char *collections_ptr = strstr(response, "\"collections\"");
    if (!collections_ptr) return 1;

    collections_ptr = strchr(collections_ptr, '['); // merge la [
    if (!collections_ptr) return 1;

    char *ptr = collections_ptr;

    while ((ptr = strstr(ptr, "{")) != NULL) {
        char *id_ptr = strstr(ptr, "\"id\"");
        if (!id_ptr) break;
        id_ptr = strchr(id_ptr, ':');
        if (!id_ptr) break;
        id_ptr++;
        while (*id_ptr == ' ') id_ptr++;
        int id = atoi(id_ptr);

        char *ptr_titlu = strstr(ptr, "\"title\"");
        if (!ptr_titlu) break;
        ptr_titlu = strchr(ptr_titlu, ':');
        if (!ptr_titlu) break;
        ptr_titlu++;
        while (*ptr_titlu == ' ' || *ptr_titlu == '"') ptr_titlu++;
        char titlu[256];
        int i = 0;
        while (*ptr_titlu != '"' && *ptr_titlu != '\0' && i < 255) {
            titlu[i++] = *ptr_titlu++;
        }
        titlu[i] = '\0';

        printf("#%d: %s\n", id, titlu);

        ptr = strstr(ptr, "},");
        if (!ptr) break;
        ptr++;
    }
    return 0;
}


int este_numar_intreg(char *s) {
    int i = 0;
    if (s[0] == '\0') return 0;
    while (s[i]) {
        if (s[i] < '0' || s[i] > '9')
            return 0;
        i++;
    }
    return 1;
}

int este_rating_valid(char *s) {
    if (s == NULL || s[0] == '\0') return 0;

    int i = 0, punct = -1;

    // Verifică formatul: doar cifre și maxim un punct
    while (s[i]) {
        if (s[i] == '.') {
            if (punct != -1) return 0; // deja are un punct
            punct = i;
        } else if (s[i] < '0' || s[i] > '9') {
            return 0;
        }
        i++;
    }

    // parsare partea intreaga si zecimala
    int int_part = 0;
    int j = 0;

    while (s[j] && s[j] != '.') {
        int_part = int_part * 10 + (s[j] - '0');
        j++;
    }

    // dacă partea întreagă > 9 => invalid oricum
    if (int_part > 9) return 0;

    // dacă partea întreagă < 9 => sigur valid
    if (int_part < 9) return 1;

    // dacă partea întreagă == 9 => partea zecimală trebuie <= 0.9
    double frac = 0.0;
    double div = 10.0;

    if (s[j] == '.') {
        j++;
        while (s[j]) {
            frac += (s[j] - '0') / div;
            div *= 10.0;
            j++;
        }
    }

    if (frac <= 0.9) return 1;
    return 0;
}

void afisare_colectie_detaliu(char* response) {
    char owner[256] = {0};
    char *owner_ptr = strstr(response, "\"owner\"");
    if (owner_ptr) {
        owner_ptr = strchr(owner_ptr, ':');
        if (owner_ptr) {
            sscanf(owner_ptr, ": \"%255[^\"]", owner);
            
        }
    }
    char titlu[256] = {0};
    char *ptr_titlu = strstr(owner_ptr, "\"title\"");
    if (ptr_titlu) {
        ptr_titlu = strchr(ptr_titlu, ':');
        if (ptr_titlu) {
            sscanf(ptr_titlu, ": \"%255[^\"]", titlu);
            
        }
    }

    printf("title: %s\n", titlu);
    printf("owner: %s\n", owner);

    char *ptr_filme = strstr(response, "\"movies\"");
    if (!ptr_filme) return;

    char *p = ptr_filme;
    while ((p = strstr(p, "{\"id\"")) != NULL) {
        int id;
        char movie_title[256] = {0};

        int potrivire = sscanf(p, "{\"id\":%d,\"title\":\"%255[^\"]", &id, movie_title);
        if (potrivire == 2) {
            printf("#%d: %s\n", id, movie_title);
        }
        p++;
    }
}