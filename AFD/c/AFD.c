#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ALPHABET_SIZE 4
const char ALPHABET[ALPHABET_SIZE] = {'a','b','c','d'};

char *trim(char *s) {
    while(isspace((unsigned char)*s)) s++;
    if(*s == 0) return s;
    char *end = s + strlen(s) - 1;
    while(end > s && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return s;
}

int alpha_index(char c){
    for(int i=0;i<ALPHABET_SIZE;i++) if(ALPHABET[i]==c) return i;
    return -1;
}

int find_state_index(char **states, int nstates, const char *name){
    for(int i=0;i<nstates;i++){
        if(strcmp(states[i], name)==0) return i;
    }
    return -1;
}

int main(int argc, char **argv){
    if(argc != 3){
        fprintf(stderr, "Uso: %s <Config.txt> <Cadenas.txt>\n", argv[0]);
        return 1;
    }

    const char *conf_path = argv[1];
    const char *cadenas_path = argv[2];

    FILE *conf = fopen(conf_path, "r");
    if(!conf){
        perror("fopen Conf.txt");
        return 1;
    }

    char line[512];
    char **states = NULL;
    int nstates = 0;
    char *start = NULL;
    char **accepts = NULL;
    int naccepts = 0;

    int **trans = NULL; // será nstates x ALPHABET_SIZE, llenada más tarde

    int mode = 0; // 0 none, 1 states, 2 start, 3 accept, 4 transitions

    /* almacenamiento temporal de transiciones como cadenas antes de conocer índices */
    typedef struct {
        char from[128];
        char sym[8];
        char to[128];
    } Ttmp;
    Ttmp *tlist = NULL;
    int tcount = 0, tcap = 0;

    printf("Cargando Configuracion\n");

    while(fgets(line, sizeof(line), conf)){
        char *l = trim(line);
        if(l[0] == '\0' || l[0] == '#') continue;
        if(strncasecmp(l, "states:", 7) == 0){
            mode = 1;
            char *p = l + 7;
            p = trim(p);
            char *tok = strtok(p, " \t");
            while(tok){
                states = realloc(states, sizeof(char*)*(nstates+1));
                states[nstates] = strdup(tok);
                printf("Estado agregado: %s\n", tok);
                nstates++;
                tok = strtok(NULL, " \t");
            }
            continue;
        }
        if(strncasecmp(l, "start:", 6) == 0){
            mode = 2;
            char *p = l + 6;
            p = trim(p);
            if(start) free(start);
            start = strdup(p);
            printf("Estado inicial: %s\n", start);
            continue;
        }
        if(strncasecmp(l, "accept:", 7) == 0){
            mode = 3;
            char *p = l + 7;
            p = trim(p);
            char *tok = strtok(p, " \t");
            while(tok){
                accepts = realloc(accepts, sizeof(char*)*(naccepts+1));
                accepts[naccepts] = strdup(tok);
                printf("Estado de aceptacion detectado (por nombre): %s\n", tok);
                naccepts++;
                tok = strtok(NULL, " \t");
            }
            continue;
        }
        if(strncasecmp(l, "transitions:", 12) == 0){
            mode = 4;
            printf("Leyendo transiciones\n");
            continue;
        }

        if(mode == 1){
            char *p = l;
            char *tok = strtok(p, " \t");
            while(tok){
                states = realloc(states, sizeof(char*)*(nstates+1));
                states[nstates] = strdup(tok);
                printf("Estado agregado: %s\n", tok);
                nstates++;
                tok = strtok(NULL, " \t");
            }
        } else if(mode == 3){
            char *p = l;
            char *tok = strtok(p, " \t");
            while(tok){
                accepts = realloc(accepts, sizeof(char*)*(naccepts+1));
                accepts[naccepts] = strdup(tok);
                printf("Estado de aceptacion detectado (por nombre): %s\n", tok);
                naccepts++;
                tok = strtok(NULL, " \t");
            }
        } else if(mode == 4){
            char from[128], sym[8], to[128];
            int parts = sscanf(l, "%127s %7s %127s", from, sym, to);
            if(parts == 3){
                if(tcount >= tcap){
                    tcap = tcap ? tcap*2 : 16;
                    tlist = realloc(tlist, sizeof(Ttmp)*tcap);
                }
                strncpy(tlist[tcount].from, from, sizeof(tlist[tcount].from)-1);
                tlist[tcount].from[sizeof(tlist[tcount].from)-1] = '\0';
                strncpy(tlist[tcount].sym, sym, sizeof(tlist[tcount].sym)-1);
                tlist[tcount].sym[sizeof(tlist[tcount].sym)-1] = '\0';
                strncpy(tlist[tcount].to, to, sizeof(tlist[tcount].to)-1);
                tlist[tcount].to[sizeof(tlist[tcount].to)-1] = '\0';
                printf("Transicion detectada: %s %s %s\n", from, sym, to);
                tcount++;
            }
        }
    }
    fclose(conf);

    if(nstates <= 0){
        fprintf(stderr, "No se detectaron estados.\n");
        return 1;
    }
    if(start == NULL){
        start = strdup(states[0]);
        printf("No se definio start: se toma el primer estado (%s) como inicial\n", states[0]);
    }

    // reservar estructuras
    int *is_accept = calloc(nstates, sizeof(int));
    trans = malloc(sizeof(int*) * nstates);
    for (int i=0;i<nstates;i++){
        trans[i] = malloc(sizeof(int) * ALPHABET_SIZE); // símbolos: a,b,c,d
        for (int j=0;j<ALPHABET_SIZE;j++) trans[i][j] = -1;
    }

    // marcar aceptacion por nombres
    for(int i=0;i<naccepts;i++){
        int idx = find_state_index(states, nstates, accepts[i]);
        if(idx >= 0) is_accept[idx] = 1;
    }

    // aplicar transiciones (convertir nombres a índices)
    for(int i=0;i<tcount;i++){
        int from = find_state_index(states, nstates, tlist[i].from);
        int to = find_state_index(states, nstates, tlist[i].to);
        if(from == -1 || to == -1){
            fprintf(stderr, "Error: transicion referencia estado desconocido: %s or %s\n", tlist[i].from, tlist[i].to);
            continue;
        }
        char csym = tlist[i].sym[0];
        int ai = alpha_index(csym);
        if(ai == -1){
            fprintf(stderr, "Error: símbolo en transición no válido: %c (solo a,b,c,d)\n", csym);
            continue;
        }
        trans[from][ai] = to;
    }

    printf("Configuracion Cargada\n");

    /* Procesar cadenas */
    FILE *cfile = fopen(cadenas_path, "r");
    if (!cfile) { perror("fopen Cadenas.txt"); 
        // liberar antes de salir
        for(int i=0;i<nstates;i++) free(trans[i]);
        free(trans);
        for(int i=0;i<nstates;i++) free(states[i]);
        free(states);
        for(int i=0;i<naccepts;i++) free(accepts[i]);
        free(accepts);
        free(is_accept);
        free(tlist);
        free(start);
        return 1;
    }

    printf("Procesando Cadenas\n");
    char sline[1024];
    while (fgets(sline, sizeof(sline), cfile)){
        char *s = trim(sline);
        if (*s == '\0') continue;

        printf("\nProcesando cadena: %s\n", s);
        int cur = find_state_index(states, nstates, start);
        if(cur == -1){
            printf("%s: RECHAZAR (estado inicial no definido)\n", s);
            continue;
        }
        int rechazar = 0;
        char errbuf[256] = "";
        for ( size_t k = 0; s[k] != '\0'; ++k){
            char ch = s[k];
            int si = alpha_index(ch);
            if (si < 0){
                snprintf(errbuf, sizeof(errbuf), "Símbolo '%c' no pertenece al alfabeto (a,b,c,d)", ch);
                rechazar = 1; break;
            }
            int nx = trans[cur][si];
            if (nx < 0){
                snprintf(errbuf, sizeof(errbuf), "No existe transicion desde %s con %c", states[cur], ch);
                rechazar = 1; break;
            }
            printf("%s  %c   %s\n", states[cur], ch, states[nx]);
            cur = nx;
        }

        if(rechazar){
            printf("%s: RECHAZAR (%s)\n", s, errbuf);
        } else if (is_accept[cur]){
            printf("%s: ACEPTAR\n", s);
        } else {
            printf("%s: RECHAZAR (termino en estado %s no de aceptacion)\n", s, states[cur]);
        }
    }
    fclose(cfile);

    /* liberar memoria */
    for(int i=0;i<nstates;i++){
        free(states[i]);
        free(trans[i]);
    }
    free(states);
    free(trans);
    for(int i=0;i<naccepts;i++) free(accepts[i]);
    free(accepts);
    free(is_accept);
    free(tlist);
    free(start);

    return 0;
}
