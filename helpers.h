#ifndef _HELPERS_
#define _HELPERS_


void send_to_server(int sockfd, char *message);
char *receive_from_server(int sockfd);
int get_status(char *response);
char* get_error_message(char* response);
char* get_token(char* response);
void afisare_detalii_film(char * response);
int afisare_detalii_colectie(char * response);
int este_numar_intreg(char *s);
int este_rating_valid(char *s);
void afisare_colectie_detaliu(char* response);

#endif