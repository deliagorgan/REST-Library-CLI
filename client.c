#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"

#define PORT 8081
#define SERVER_ADDR "63.32.125.183"


#define PATH "/api/v1/tema"
#define BUFF_MAX_NUM_LINES 10
#define MAX_NUM_COOKIES 3
#define MAX_COOKIE_LENGTH 4096

char **buffer;
char *cookies;
char *jwt;

void login_admin(int sockfd){
    char username[101], password[101];
    char complete_path[100];
    char *message, *response;

    /* make the complete path */
    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/admin/login\0");

    /* read the password and the username */
    printf("username=");
    fgets(username, 100, stdin);
    username[strlen(username) - 1] = '\0';

    printf("password=");
    fgets(password, 100, stdin);
    password[strlen(password) - 1] = '\0';


    // creez corpul json
    sprintf(buffer[0], "{\n"
            "\"username\": \"%s\",\n"
            "\"password\": \"%s\"\n"
            "}\n", username, password);

    //creez cererea de tip post
    message = compute_post_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, NULL, NULL, 0);
    send_to_server(sockfd, message);

    // astept rasp server
    response = receive_from_server(sockfd);

    int status = get_status(response);
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "Already logged in") == 0) {
            printf("ERROR: Admin deja autentificat\n");
            return;
        } else if (strcmp(mesaj_eroare, "Invalid credentials") == 0){
            printf("ERROR: Credentiale admin gresite!\n");
            return;
        } else {
            printf("ERROR: Nu v-ati putut autentifica ca admin! [login_admin]\n");
            return;
        }
    } else {
        printf ("SUCCESS: Admin autentificat cu succes\n");
    }

    //extrag cookie ul
    char *cookie_line = strstr(response, "Set-Cookie: ");

    if (cookie_line == NULL) {
        printf("ERROR: No cookie found!\n");
        return;
    }

    cookie_line += strlen("Set-Cookie:");
    while (*cookie_line == ' ') cookie_line++;

    char *cookie_end = strchr(cookie_line, ';');
    if (!cookie_end) {
        printf("ERROR: Cookie invalid\n");
        return;
    }
    strncpy(cookies, cookie_line, cookie_end - cookie_line);
    cookies[cookie_end - cookie_line] = '\0';

    free(response);
}
 
void add_user (int sockfd) {
    char username[101], password[101];
    char complete_path[100];
    char *message, *response;


    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/admin/users\0");

    //citeste parola si userul
    printf("username=");
    fgets(username, 100, stdin);
    username[strlen(username) - 1] = '\0';

    printf("password=");
    fgets(password, 100, stdin);
    password[strlen(password) - 1] = '\0';

    if (username[0] == '\0' || password[0] == '\0') {
        printf("ERROR: Toate câmpurile trebuie completate!\n");
        return;
    }

    sprintf(buffer[0], "{\n"
            "\"username\": \"%s\",\n"
            "\"password\": \"%s\"\n"
            "}\n", username, password);

    message = compute_post_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, NULL , cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);

    // daca codul nu incepe cu 2 adica succes 
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        // de verificat mesajele
        if (strcmp(mesaj_eroare, "Admin privileges required") == 0) {
            printf("ERROR: Nu aveti drepturi de admin! Logati-va ca admin!\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "User already exists") == 0){
            printf("ERROR: Exista deja un user cu acest username\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Username and password are required") == 0){
            printf("ERROR: Nu ati introdus user sau parola!\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Username or password should not contain spaces") == 0){
            printf("ERROR: User sau parola trebuie sa nu contina spatii\n");
            free(response);
            return;
        } else {
            printf("ERROR: Utilizatorul nu a putut fi adaugat! [add_user]\n");
            free(response);
            return;
        }
    } else {
        printf ("SUCCESS: Utilizator adaugat cu succes\n");
    }
       free(response);
    
}

void get_users(int sockfd) {
    char complete_path[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/admin/users\0");

    message = compute_get_request(SERVER_ADDR, complete_path, NULL, NULL, cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);
    
    int status = get_status(response);
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "Admin privileges required") == 0) {
            printf("ERROR: Nu aveti drepturi de admin! Logati-va ca admin!\n");
            free(response);
            return;
        } else {
            printf("ERROR: Nu puteti vizualiza utilizatorii [get_users]\n");
            free(response);
            return;
        }
    } else {
        printf("SUCCESS: Lista utilizatorilor\n");

        //parsez jsonul si afisez lista utilizatorilor in formatul cerut 
        // adica #nr crt user:parola

        char *start = strstr(response, "\"users\":[");
        if (!start) return;

        char *p = strstr(start, "{");
        int user_count = 1;

        while (p && *p == '{') {
            int id;
            char username[100], password[100];

            int potrivire = sscanf(p, "{\"id\":%d,\"password\":\"%[^\"]\",\"username\":\"%[^\"]\"", &id, password, username);
            if (potrivire == 3) {
                printf("#%d %s:%s\n", user_count++, username, password);
            }
            p = strstr(p + 1, "{");
        }
    }
    free(response);

}

void delete_user(int sockfd) {
    char complete_path[100], username[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/admin/users/\0");

    printf("username=");
    fgets(username, 100, stdin);
    username[strlen(username) - 1] = '\0';

   if(strchr(username, ' ') !=NULL) {
        printf("ERROR: usernameul nu poate avea spatii\n");
        return;
   }

    /* add the book id to the path */
    strcpy(complete_path + strlen(complete_path), username);

    message = compute_delete_request(SERVER_ADDR, complete_path, NULL, NULL, cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);

    int status = get_status(response);
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        // de verificat mesajele
        if (strcmp(mesaj_eroare, "User not found") == 0) {
            printf("ERROR: Userul cu usernameul introdus nu exista\n");
            free(response);
            return;
        } else if(strcmp(mesaj_eroare, "Admin privileges required") == 0){
            printf("ERROR: Nu sunteti logat ca admin!\n");
            free(response);
            return;
        } else {
            printf("ERROR: Nu poate fi sters userul [delete_user]\n");
            free(response);
            return;
        }
    } else {
        printf("SUCCESS: Utilizator șters\n");
    }
    free(response);

}

void logout_admin(int sockfd) {
    char *message, *response;
    char complete_path[100];

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/admin/logout\0");

    message = compute_get_request(SERVER_ADDR, complete_path, NULL, NULL, cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);

    int status = get_status(response);
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "Admin privileges required") == 0) {
            printf("ERROR: Nu va puteti deloga ptc nu sunteti logat ca admin\n");
            return;
        } else {
            printf("ERROR: Nu va puteti deloga ca admin [logout_admin]\n");
            return;
        }
    } else {
        printf ("SUCCESS: Admin delogat\n");
    }
    free(response);

    cookies[0] = '\0';
    jwt[0] = '\0';

}

void login (int sockfd) {
    char username[101], password[101], admin[101];
    char *message, *response;
    char complete_path[100];

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/user/login\0");

    printf("admin_username=");
    fgets(admin, 100, stdin);
    admin[strlen(admin) - 1] = '\0';

    printf("username=");
    fgets(username, 100, stdin);
    username[strlen(username) - 1] = '\0';

    printf("password=");
    fgets(password, 100, stdin);
    password[strlen(password) - 1] = '\0';

    if (admin[0] == '\0' || username[0] == '\0' || password[0] == '\0') {
        printf("ERROR: Toate campurile trebuie completate!\n");
        return;
    }

    sprintf(buffer[0], "{\n"
            "\"admin_username\": \"%s\",\n"
            "\"username\": \"%s\",\n"
            "\"password\": \"%s\"\n"
            "}\n", admin, username, password);

    
    message = compute_post_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, NULL , cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);

    int status = get_status(response);
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "User already logged in") == 0) {
            printf("ERROR: Nu va puteti loga deoarece este alt user deja logat!\n");
            return;
        } else if (strcmp(mesaj_eroare, "Invalid credentials") == 0) {
            printf("ERROR: Username ul sau parola nu sunt corecte.\n");
            return;
        } else if (strcmp(mesaj_eroare, "Admin user not found") == 0){
            printf("ERROR: Nu exista numele adminului! Nu va puteti loga ca user!\n");
            return;
        } else {
            printf("ERROR: nu va puteti loga ca user! [login]\n");
            return;
        }
    } else {
        printf ("SUCCESS: Autentificare reușita\n");
    }
 
    // dupa ce m am logat ca user normal preiau cookie ul
    char *cookie_line = strstr(response, "Set-Cookie: ");

    if (cookie_line == NULL) {
        printf("ERROR: No cookie found!\n");
        return;
    }
    cookie_line += 12;
    char *cookie_end = strchr(cookie_line, ';');
    strncpy(cookies, cookie_line, cookie_end - cookie_line);
    cookies[cookie_end - cookie_line] = '\0';
    free(response);

}

void get_access(int sockfd) {
    char * message, *response;
    char complete_path[100];

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/access\0");

    message = compute_get_request(SERVER_ADDR, complete_path, NULL, NULL , cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);
    
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        // de verificat mesajele
        if (strcmp(mesaj_eroare, "Authentication required") == 0){
            printf("ERROR: Nu sunteti autentificat deci nu puteti cere acces\n");
            free(response);
            return;
        } else {
            printf("ERROR: Nu puteti primi acces! [get_access]\n");
            free(response);
            return;
        }
    } else {
        printf ("SUCCESS: Token JWT primit\n");
    }
    // preiau tokenul jwt pe care il primesc in raspuns in json cu campul "token"
    char* token = get_token(response);

    if (token == NULL){
        printf("ERROR: tokenul JWT nu a fost gasit in raspuns\n");
        free(response);
        return;
    }

    // am setat tokenul primit de utilizator
    strcpy(jwt, token);
    free(token);
    free(response);

}

void get_movies(int sockfd) {
    char * message, *response;
    char complete_path[100];

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/movies\0");

    message = compute_get_request(SERVER_ADDR, complete_path, NULL, jwt , cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);
    
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "JWT token required") == 0)
        {
                printf("ERROR: Este necesar tokenul JWT autentificati va si cereti acces inainte\n");
                return;
        }
    } else {
        printf ("SUCCESS: lista filmelor\n");

        // paresz jsonul primit ca raspuns pentru a afisa filmele 
        // sub forma ceruta #id titlu

        char *start = strstr(response, "\"movies\":[");
        if (!start) return;

        char *p = start;
        // pana cand nu mai gaseste id in json adica a parcurs toate filmele
        while ((p = strstr(p, "{\"id\":")) != NULL) {
            int id;
            char title[100];
            //sscanf returneaza cate potriviri au fost
            int potrivire = sscanf(p, "{\"id\":%d,\"title\":\"%99[^\"]", &id, title);
            if (potrivire == 2) {
                printf("#%d %s\n", id, title);
            }
            p++;
        }

    }
    free(response);
}

void get_movie(int sockfd) {
    char str_id[101];
    char complete_path[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/movies/\0");

    printf("id=");
    fgets(str_id, 100, stdin);
    str_id[strlen(str_id) - 1] = '\0';

    // verific daca id ul e nul sau contine litere
    if (str_id[0] == '\0') {
        printf("ERROR: Trebuie sa introduceti un id\n");
        return;
    }

    for (int i = 0; str_id[i]; i++) {
        if (str_id[i] < '0' || str_id[i] > '9') {
            printf("ERROR: id ul trebuie sa contina doar cifre\n");
            return;
        }
    }

    //concatenez id ul la ruta
    strcpy(complete_path + strlen(complete_path), str_id);

    message = compute_get_request(SERVER_ADDR, complete_path, NULL, jwt , cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);
    int status = get_status(response);

    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "Token expired") == 0){
            printf("ERROR: tokenul JWT a expirat");
            return;
        } else if (strcmp(mesaj_eroare, "Movie not found") == 0) {
            printf("ERROR: filmul cu id ul introdus nu exista");
            return;
        } else if (strcmp(mesaj_eroare, "JWT token required") == 0) {
            printf("ERROR: aveti nevoie de token JWT");
            return;
        } else {
            printf("ERROR: nu s a putut afisa fimul [get_movie]");
            return;
        }
    } else {
        printf ("SUCCESS: Detalii film\n");
        // functie care afiseaza conform cerintei aflata in helper
        // title: The Dark Knight
        // year: 2010
        // description: sci-fi
        // rating: 8.8
        afisare_detalii_film(response);
    }
    free(response);
}


void add_movie(int sockfd) {
    char titlu[101], an[101], descriere[100], nota[100];
    char complete_path[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/movies\0");

    printf("title=");
    fgets(titlu, 100, stdin);
    titlu[strlen(titlu) - 1] = '\0';

    printf("year=");
    fgets(an, 100, stdin);
    an[strlen(an) - 1] = '\0';

    printf("description=");
    fgets(descriere, 100, stdin);
    descriere[strlen(descriere) - 1] = '\0';

    printf("rating=");
    fgets(nota, 100, stdin);
    nota[strlen(nota) - 1] = '\0';

    if (titlu[0] == '\0' || descriere[0] == '\0') {
        printf("ERROR: Toate campurile trb completate\n");
        return;
    }

    if (!este_numar_intreg(an)) {
        printf("ERROR: Anul trebuie sa fie un numar intreg\n");
        return;
    }

    int an_numeric;
    sscanf(an, "%d", &an_numeric);

    if (!este_rating_valid(nota)) {
        printf("ERROR: Ratingul trebuie sa fie intre 0.0 si 9.9\n");
        return;
    }

    float rating_numeric;
    sscanf(nota, "%f", &rating_numeric);

    sprintf(buffer[0], "{\n"
        "\"title\": \"%s\",\n"
        "\"year\": %d,\n"
        "\"description\": \"%s\",\n"
        "\"rating\": %.1f\n"
        "}\n", titlu, an_numeric, descriere, rating_numeric);

    message = compute_post_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, jwt , cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);
    int status = get_status(response);

    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "JWT token required") == 0) {
            printf("ERROR: tokenul JWT a expirat sau nu a fost generat cu ajutorul functiei access\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Rating must be between 0 and 9.9") == 0) {
            printf("ERROR: ratingul filumului trebuie sa fie intre 0 si 9.9\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Invalid payload") == 0) {
            printf("ERROR: ratingul trebuie sa fie un numar\n");
            free(response);
            return;
        } else {
            printf("ERROR: nu se poate adauga filmul [add_movie]\n");
            free(response);
            return;
        }
    } else {
        printf ("SUCCESS: Film adaugat\n");
        afisare_detalii_film(response);
    }
    free(response);
}


void delete_movie(int sockfd) {
    char str_id[101];
    char complete_path[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/movies/\0");

    printf("id=");
    fgets(str_id, 100, stdin);
    str_id[strlen(str_id) - 1] = '\0';

    for (int i = 0; str_id[i]; i++) {
        if (str_id[i] < '0' || str_id[i] > '9') {
            printf("ERROR: id ul trebuie sa contina doar cifre!\n");
            return;
        }
    }
    if (str_id[0] == '\0') {
        printf("ERROR: Nu ati introdus niciun id\n");
        return;
    }

    strcpy(complete_path + strlen(complete_path), str_id);

    message = compute_delete_request(SERVER_ADDR, complete_path, NULL, jwt , cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);

    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "Token expired") == 0){
            free(response);
            printf("ERROR: tokenul JWT a expirat");
            return;
        } else if (strcmp(mesaj_eroare, "Invalid movie id") == 0) {
            printf("ERROR: filmul cu id ul introdus nu exista");
            free(response);
            return;
        } else {
            printf("ERROR: nu s a putut sterge filmul [delete_movie]");
            free(response);
            return;
        }
    } else {
        printf ("SUCCESS: Film șters cu succes\n");
    }
    free(response);
}

void update_movie(int sockfd) {
    char str_id[101], titlu[101], an[101], descriere[100], nota[100];;
    char complete_path[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/movies/\0");

     printf("id=");
    fgets(str_id, 100, stdin);
    str_id[strlen(str_id) - 1] = '\0';

    strcpy(complete_path + strlen(complete_path), str_id);
    printf("title=");
    fgets(titlu, 100, stdin);
    titlu[strlen(titlu) - 1] = '\0';

    printf("year=");
    fgets(an, 100, stdin);
    an[strlen(an) - 1] = '\0';

    printf("description=");
    fgets(descriere, 100, stdin);
    descriere[strlen(descriere) - 1] = '\0';

    printf("rating=");
    fgets(nota, 100, stdin);
    nota[strlen(nota) - 1] = '\0';
   
    if (titlu[0] == '\0' || descriere[0] == '\0') {
        printf("ERROR: Toate campurile trebuie completate\n");
        return;
    }

    if (!este_numar_intreg(an)) {
        printf("ERROR: Anul trebuie sa fie un nr intreg\n");
        return;
    }

    int an_numeric;
    sscanf(an, "%d", &an_numeric);

    if (!este_rating_valid(nota)) {
        printf("ERROR: Ratingul trebuie sa fie intre 0.0 si 9.9\n");
        return;
    }

    float rating_numeric;
    sscanf(nota, "%f", &rating_numeric);

    sprintf(buffer[0], "{\n"
        "\"title\": \"%s\",\n"
        "\"year\": %d,\n"
        "\"description\": \"%s\",\n"
        "\"rating\": %.1f\n"
        "}\n", titlu, an_numeric, descriere, rating_numeric);

    message = compute_put_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, jwt , cookies, 1);

    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);
    int status = get_status(response);

    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "Token expired") == 0){
            printf("ERROR: tokenul JWT a expirat");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Invalid movie id") == 0) {
            printf("ERROR: filmul cu id ul introdus nu exista");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Invalid payload") == 0) {
            printf("ERROR: date introduse invalide");
            free(response);
            return;
        } else {
            printf("ERROR: filmul nu a putut fi updatat [update_movie]");
            free(response);
            return;
        }
    } else {
        printf ("SUCCESS: Film actualizat\n");
    }
    free(response);
}

void get_collections(int sockfd) {
    char complete_path[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/collections\0");

     message = compute_get_request(SERVER_ADDR, complete_path, NULL, jwt , cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);

    int status = get_status(response);

    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "JWT token required") == 0)
            {
                printf("ERROR: tokenul JWT a expirat sau nu a fost generat cu ajutorul functiei access");
                return;
            } else if (strcmp(mesaj_eroare, "Rating must be between 0 and 9.9") == 0) {
                printf("ERROR: ratingul filumului trebuie sa fie intre 0 si 9.9");
                return;
            } else if (strcmp(mesaj_eroare, "Invalid payload") == 0) {
                printf("ERROR: ratingul trebuie sa die un numar ");
                return;
            }
    } else {
        printf ("SUCCESS: Lista colectiilor\n");
        // functie cu ajutorul careia afisez ca in cerinta colectiile 
        // functia se gaseste in helpers
        // #id colectie: nume colectie
        afisare_detalii_colectie(response);
    }
    free(response);
}

void get_collection(int sockfd) {
    char complete_path[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/collections\0");

    char id_colectie[101];
    printf("id=");

    fgets(id_colectie, 100, stdin);
    id_colectie[strlen(id_colectie) - 1] = '\0';

    
    strcpy(complete_path + strlen(complete_path), "/");
    strcpy(complete_path + strlen(complete_path), id_colectie);

    message = compute_get_request(SERVER_ADDR, complete_path, NULL, jwt , cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);

    int status = get_status(response);

    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "JWT token required") == 0){
            printf("ERROR: tokenul JWT a expirat sau nu a fost generat cu ajutorul functiei access\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Current user not found") == 0) {
            printf("ERROR: nu sunteti logat ca user (probabil sunteti ca admin)\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Invalid collection id or you do not own this collection") == 0) {
            printf("ERROR: nu exista id ul colectiei sau nu detineti colectia cu acest id\n");
            free(response);
            return;
        } else {
            printf("ERROR: nu au putut fi afisate detaliile colectiei [get_collection]\n");
            free(response);
            return;
        }
    } else {
        printf ("SUCCESS: Detalii colectie\n");
        // functia afieaaza o sungura colectie dar afieasa toate campurile acesteia
        // parsacd fisierul json din raspunsul serverului
        afisare_colectie_detaliu(response);
    }
    free(response);
}


void add_collection(int sockfd){
    char titlu[101], nr_filme_str[4];
    char complete_path[200];
    char *message, *response;

    int num_movies;

    strcpy(complete_path, PATH);
    strcat(complete_path, "/library/collections");

    printf("title=");
    fgets(titlu, 100, stdin);
    titlu[strlen(titlu) - 1] = '\0';


    if (titlu[0] == '\0') {
        printf("ERROR: Titlul nu poate fi gol!\n");
        return;
    }

    sprintf(buffer[0], "{\n\"title\": \"%s\"\n}", titlu);

    message = compute_post_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, jwt, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);


    if (status / 100 != 2) {
        char *mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "JWT token required") == 0) {
            printf("ERROR: Trebuie sa fiti autentificat si sa aveti acces\n");
            return;
        } else if (strcmp(mesaj_eroare, "Invalid payload") == 0) {
            printf("ERROR: Datele trimise sunt invalide\n");
            return;
        } else {
            printf("ERROR: colectia nu a putut fi adaugata [add_collection]\n");
            return;
        }
    } 

    char *id_ptr = strstr(response, "\"id\":");
    int id_colectie;
    if (id_ptr) {
        sscanf(id_ptr, "\"id\":%d", &id_colectie);
    } else {
        printf("ERROR: Nu s a putut extrage id-ul colectiei!\n");
        free(response);
        return;
    }

    free(response);
    response = NULL;

    printf("num_movies=");
    fgets(nr_filme_str, 3, stdin);
    nr_filme_str[strlen(nr_filme_str) - 1] = '\0';

    if (!este_numar_intreg(nr_filme_str)) {
        printf("ERROR: nr de filme trebuie sa fie un nr valid!\n");
        return;
    }

    sscanf(nr_filme_str, "%d", &num_movies);

    if (num_movies <= 0) {
        printf("ERROR: trb sa adaugati cel putin un film in colectie.\n");
        return;
    }

    char id_str[20];
    sprintf(id_str, "%d", id_colectie);

    strcpy(complete_path + strlen(complete_path), "/");
    strcpy(complete_path + strlen(complete_path), id_str);
    strcpy(complete_path + strlen(complete_path), "/movies");

    for (int i = 0; i < num_movies; i++) {

        char id_film[21];
        printf("movie_id[%d]=", i);
        fgets(id_film, 20, stdin);
        id_film[strlen(id_film) - 1] = '\0';

        if (!este_numar_intreg(id_film)) {
            printf("ERROR: movie_id[%d] nu este valid!\n", i);
            return;
        }

        sprintf(buffer[0], "{\n\"id\": %s\n}", id_film);

        message = compute_post_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, jwt, cookies, 1);
        send_to_server(sockfd, message);
        response = receive_from_server(sockfd);

        int status = get_status(response);

        if (status / 100 != 2) {
            char *mesaj_eroare = get_error_message(response);
            free(response);
            if (strcmp(mesaj_eroare, "JWT token required") == 0) {
                printf("ERROR: Trebuie sa fiti autentificat si sa aveti acces\n");
                return;
            } else if (strcmp(mesaj_eroare, "Invalid payload") == 0) {
                printf("ERROR: Datele trimise sunt invalide\n");
                return;
            } else {
                printf("ERROR: Colectia nu a putut fi adaugata [add_collection]\n");
                return;
            }
        }
        free(response);
    }
    printf("SUCCESS: Colectie adaugata\n");

}


void logout(int sockfd) {
    char * message, *response;
    char complete_path[100];

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/user/logout\0");

    message = compute_get_request(SERVER_ADDR, complete_path, NULL , NULL, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);
    
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
    // de verificat mesajele
        if (strcmp(mesaj_eroare, "Authentication required") == 0) {
            printf("ERROR: Userul nu este autentificat");
            free(response);
            return;
        } else {
            printf("ERROR: Nu va puteti deloga! [logout]");
            free(response);
            return;
        }
    } else {
        printf ("SUCCESS: Utilizator delogat\n");
    }
    free(response);
    cookies[0] = '\0';
    jwt[0] = '\0';
}

void delete_collection(int sockfd) {
    char complete_path[100], id[100];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcpy(complete_path + strlen(PATH), "/library/collections/\0");

    printf("id=");
    fgets(id, 100, stdin);
    id[strlen(id) - 1] = '\0';

    strcpy(complete_path + strlen(complete_path), id);

    message = compute_delete_request(SERVER_ADDR, complete_path, NULL, jwt, cookies, 1);
    send_to_server(sockfd, message);

    response = receive_from_server(sockfd);

    int status = get_status(response);
    if (status / 100 != 2) {
        char* mesaj_eroare = get_error_message(response);
        if (strcmp(mesaj_eroare, "Invalid collection id or you do not own this collection") == 0) {
            printf("ERROR: Id ul colectiei este gresit sau nu sunteti owner!\n");
            return;
        } else if (strcmp(mesaj_eroare, "JWT token required") == 0) {
            printf("ERROR: Nu aveti owner JWT\n");
            return;
        } else if (strcmp(mesaj_eroare, "Current user not found") == 0) {
            printf("ERROR: Nu sunteti logat ca user! (probabil sunteti ca admin)\n");
            return;
        }else {
            printf("ERROR: Nu se sterge colectia [delete_collection]\n");
            return;
        }
    } else {
        printf("SUCCESS: Colectie ștearsa\n");
    }
    free(response);

}

void add_movie_to_collection(int sockfd) {
    char complete_path[200];
    char *message, *response;

    strcpy(complete_path, PATH);
    strcat(complete_path, "/library/collections");

    char id_colectie[20];
    printf("collection_id=");
    fgets(id_colectie, 20, stdin);

    id_colectie[strlen(id_colectie) - 1] = '\0';

    if (!este_numar_intreg(id_colectie)) {
        printf("ERROR: id colectie nu este valid trb sa fie numar!\n");
        return;
    }

    strcpy(complete_path + strlen(complete_path), "/");
    strcpy(complete_path + strlen(complete_path), id_colectie);
    strcpy(complete_path + strlen(complete_path), "/movies");

    char id_film[21];
    printf("movie_id=");
    fgets(id_film, 20, stdin);
    id_film[strlen(id_film) - 1] = '\0';

    if(id_colectie[0] == '\0' || id_film[0] == '\0'){
        printf("ERROR: Ambele campuri trebuie completate\n");
        return;
    }

    if (!este_numar_intreg(id_film)) {
        printf("ERROR: movie_id nu este valid trb sa fie numar\n");
        return;
    }

    sprintf(buffer[0], "{\n\"id\": %s\n}", id_film);

    message = compute_post_request(SERVER_ADDR, complete_path, "application/json", buffer, 1, jwt, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);

    if (status / 100 != 2) {
        char *mesaj_eroare = get_error_message(response);
        free(response);
        if (strcmp(mesaj_eroare, "Invalid movie id") == 0) {
            printf("ERROR: Id film invalid(fie nu exista fie este deja in colectie)\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Invalid collection id or you do not own this collection") == 0) {
            printf("ERROR: Id ul colectiei nu este valid sau nu detineti colectia\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "JWT token required") == 0) {
            printf("ERROR: Nu aveti token JWT\n");
            free(response);
            return;
        }else {
            printf("ERROR: Filmul nu a putut fi adaugat [add_movie_to_collection]\n");
            free(response);
            return;
        }
    } else {
        printf("SUCCESS: Film adaugat in colectie\n");
    }
    free(response);
}

void delete_movie_from_collection(int sockfd) {
    char complete_path[200];
    char *message, *response;


    strcpy(complete_path, PATH);
    strcat(complete_path, "/library/collections");


    char id_colectie[20];
    printf("collection_id=");
    fgets(id_colectie, 20, stdin);


    id_colectie[strlen(id_colectie) - 1] = '\0';

    if(id_colectie[0] == '\0'){
        printf("ERROR: compul id colectie nu poate fi vid\n");
        return;
    }

    if (!este_numar_intreg(id_colectie)) {
        printf("ERROR: id colectie nu este valid trb sa fie numar!\n");
        return;
    }


    strcpy(complete_path + strlen(complete_path), "/");
    strcpy(complete_path + strlen(complete_path), id_colectie);
    strcpy(complete_path + strlen(complete_path), "/movies/");

    char id_film[21];
    printf("movie_id=");
    fgets(id_film, 20, stdin);
    id_film[strlen(id_film) - 1] = '\0';

    if(id_film[0] == '\0'){
        printf("ERROR: campul id film nu poate fi vid\n");
        return;
    }

    if (!este_numar_intreg(id_film)) {
        printf("ERROR: movie_id nu este valid trb sa fie numar\n");
        return;
    }

    strcpy(complete_path + strlen(complete_path), id_film);

    message = compute_delete_request(SERVER_ADDR, complete_path, NULL, jwt, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status = get_status(response);

    if (status / 100 != 2) {
        char *mesaj_eroare = get_error_message(response);
        free(response);
        if (strcmp(mesaj_eroare, "Movie not in collectio") == 0) {
            printf("ERROR: Filmul cu acest id nu e in colectie)\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "Invalid collection id or you do not own this collection") == 0) {
            printf("ERROR: Id ul colectiei nu este valid sau nu detineti colectia\n");
            free(response);
            return;
        } else if (strcmp(mesaj_eroare, "JWT token required") == 0) {
            printf("ERROR: Nu aveti token JWT\n");
            free(response);
            return;
        }else {
            printf("ERROR: Filmul nu a putut fi sters  [delete_movie_from_collection]\n");
            free(response);
            return;
        }
    } else {
        printf("SUCCESS: Film șters din colectie\n");
    }
    free(response);
}

int main(int argc, char *argv[])
{ 
    char comanda[60];
    /* allocate memory for the buffer */
    buffer = calloc(sizeof(char *), BUFF_MAX_NUM_LINES);
    for (int i = 0; i < BUFF_MAX_NUM_LINES; i++)
        buffer[i] = calloc(sizeof(char), 1000);

    /* allocate memory for the cookies */
    cookies = calloc(MAX_COOKIE_LENGTH, sizeof(char));

    jwt = calloc(MAX_COOKIE_LENGTH, sizeof(char));


    /* the main loop of the client */
    while(1) {
        fgets(comanda, 50, stdin);
        /* remove the \n at the end */
        comanda[strlen(comanda) - 1] = '\0';

        /* if exit close the client */
        if (strcmp(comanda, "exit") == 0) {
            break;
        }

        /* for each request open and close a connection */
        struct sockaddr_in serv_addr;
        int sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockfd < 0) {
            perror("ERROR opening socket");
            exit(0);
        }

        memset(&serv_addr, 0, sizeof(serv_addr));
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(PORT);
        inet_aton(SERVER_ADDR, &serv_addr.sin_addr);

        /* connect the socket */
        if (connect(sockfd, (struct sockaddr*) &serv_addr, sizeof(serv_addr)) < 0) {
            perror("ERROR connecting");
            exit(0);
        }

        /* all the possible input from the stdin */
        if (strcmp(comanda, "login_admin") == 0)
            login_admin(sockfd);
        else if (strcmp(comanda, "add_user") == 0)
            add_user(sockfd);
        else if (strcmp(comanda, "get_users") == 0)
            get_users(sockfd);
        else if (strcmp(comanda, "delete_user") == 0)
            delete_user(sockfd);
        else if (strcmp(comanda, "logout_admin") == 0)
            logout_admin(sockfd);
        else if (strcmp(comanda, "login") == 0)
            login(sockfd);
        else if (strcmp(comanda, "get_access") == 0)
            get_access(sockfd);
        else if (strcmp(comanda, "get_movies") == 0)
            get_movies(sockfd);
        else if (strcmp(comanda, "get_movie") == 0)
            get_movie(sockfd);
        else if (strcmp(comanda, "add_movie") == 0)
            add_movie(sockfd);
        else if (strcmp(comanda, "delete_movie") == 0)
            delete_movie(sockfd);
        else if (strcmp(comanda, "update_movie") == 0)
            update_movie(sockfd);
        else if (strcmp(comanda, "get_collections") == 0)
            get_collections(sockfd);
        else if (strcmp(comanda, "get_collection") == 0)
             get_collection(sockfd);
        else if (strcmp(comanda, "add_collection") == 0)
            add_collection(sockfd);
        else if (strcmp(comanda, "delete_collection") == 0)
            delete_collection(sockfd);
        else if (strcmp(comanda, "add_movie_to_collection") == 0)
            add_movie_to_collection(sockfd);
        else if (strcmp(comanda, "delete_movie_from_collection") == 0)
            delete_movie_from_collection(sockfd);
        else if (strcmp(comanda, "logout") == 0)
            logout(sockfd);
       
        close(sockfd);
    }

}

