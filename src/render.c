#include "render.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define CANVAS_W 72
#define CANVAS_H 22

#define ANSI_RESET "\033[0m"
#define ANSI_GREEN "\033[32m"
#define ANSI_BLUE  "\033[34m"
#define ANSI_RED   "\033[31m"

enum { COL_NONE = 0, COL_TRAJET = 1, COL_POLICE = 2, COL_VOLEUR = 3 };

static const char *code_ansi(int couleur)
{
    switch (couleur) {
        case COL_TRAJET: return ANSI_GREEN;
        case COL_POLICE: return ANSI_BLUE;
        case COL_VOLEUR: return ANSI_RED;
        default:         return "";
    }
}

static void tracer_segment(char *canvas, int r0, int c0, int r1, int c1)
{
    int dr = abs(r1 - r0);
    int dc = abs(c1 - c0);
    int sr = r0 < r1 ? 1 : -1;
    int sc = c0 < c1 ? 1 : -1;
    int err = (dc > dr ? dc : -dr) / 2;
    int r = r0, c = c0;

    for (;;) {
        if (r >= 0 && r < CANVAS_H && c >= 0 && c < CANVAS_W) {
            int idx = r * CANVAS_W + c;
            if (canvas[idx] == ' ') {
                canvas[idx] = '.';
            }
        }
        if (r == r1 && c == c1) {
            break;
        }
        int e2 = err;
        if (e2 > -dc) {
            err -= dr;
            c += sc;
        }
        if (e2 < dr) {
            err += dc;
            r += sr;
        }
    }
}

static bool dans_highlight(const int *highlight, int len, int id)
{
    for (int k = 0; k < len; k++) {
        if (highlight[k] == id) {
            return true;
        }
    }
    return false;
}

static int borner(int v, int max)
{
    if (v < 0) {
        return 0;
    }
    if (v > max - 1) {
        return max - 1;
    }
    return v;
}

void render_map(const Graph *g, const int *highlight, int highlight_len,
                int police, int voleur)
{
    if (g == NULL || g->num_nodes <= 0) {
        printf("(carte vide)\n");
        return;
    }
    int n = g->num_nodes;

    double minx = g->nodes[0].x, maxx = g->nodes[0].x;
    double miny = g->nodes[0].y, maxy = g->nodes[0].y;
    for (int i = 1; i < n; i++) {
        if (g->nodes[i].x < minx) minx = g->nodes[i].x;
        if (g->nodes[i].x > maxx) maxx = g->nodes[i].x;
        if (g->nodes[i].y < miny) miny = g->nodes[i].y;
        if (g->nodes[i].y > maxy) maxy = g->nodes[i].y;
    }

    char *canvas = xmalloc((size_t)CANVAS_W * CANVAS_H);
    int  *color  = xcalloc((size_t)CANVAS_W * CANVAS_H, sizeof(int));
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++) {
        canvas[i] = ' ';
    }

    int *nr = xmalloc((size_t)n * sizeof(int));
    int *nc = xmalloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) {
        int col = (maxx > minx)
                ? (int)((g->nodes[i].x - minx) / (maxx - minx) * (CANVAS_W - 1) + 0.5)
                : (CANVAS_W - 1) / 2;
        int row = (maxy > miny)
                ? (int)((maxy - g->nodes[i].y) / (maxy - miny) * (CANVAS_H - 1) + 0.5)
                : (CANVAS_H - 1) / 2;
        nc[i] = borner(col, CANVAS_W);
        nr[i] = borner(row, CANVAS_H);
    }

    for (int u = 0; u < n; u++) {
        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            tracer_segment(canvas, nr[u], nc[u], nr[e->dest], nc[e->dest]);
        }
    }

    for (int i = 0; i < n; i++) {

        char token[16];
        int couleur;
        if (i == police) {
            snprintf(token, sizeof(token), "P%d", i);
            couleur = COL_POLICE;
        } else if (i == voleur) {
            snprintf(token, sizeof(token), "V%d", i);
            couleur = COL_VOLEUR;
        } else {
            snprintf(token, sizeof(token), "%d", i);
            couleur = (highlight != NULL &&
                       dans_highlight(highlight, highlight_len, i))
                    ? COL_TRAJET : COL_NONE;
        }

        int len = (int)strlen(token);
        int start = nc[i];
        if (start + len > CANVAS_W) {
            start = CANVAS_W - len;
        }
        if (start < 0) {
            start = 0;
        }
        int row = nr[i];
        for (int k = 0; k < len; k++) {
            int idx = row * CANVAS_W + start + k;
            canvas[idx] = token[k];
            color[idx] = couleur;
        }
    }

    printf("\nCarte ASCII de la ville (nord en haut) :\n");
    for (int r = 0; r < CANVAS_H; r++) {
        for (int c = 0; c < CANVAS_W; c++) {
            int idx = r * CANVAS_W + c;
            int cc = color[idx];
            if (cc == COL_NONE) {
                putchar(canvas[idx]);
            } else {
                printf("%s%c%s", code_ansi(cc), canvas[idx], ANSI_RESET);
            }
        }
        putchar('\n');
    }

    printf("Legende : [id] carrefour   "
           "%sPx%s = police   %sVx%s = voleur   %schiffres verts%s = trajet\n",
           ANSI_BLUE, ANSI_RESET, ANSI_RED, ANSI_RESET,
           ANSI_GREEN, ANSI_RESET);

    free(canvas);
    free(color);
    free(nr);
    free(nc);
}
