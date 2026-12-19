#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define QUIET_ZONE   4    /* empty border, in modules */
#define FINDER_SIZE  8    /* 7x7 finder pattern + 1 module separator */
#define MODULE_PX    10   /* size of one module in the SVG, in pixels */

/* Returns 1 if (r, c) lies in one of the three finder/separator corners */
static int in_finder_area(int r, int c, int n)
{
    if (r < FINDER_SIZE && c < FINDER_SIZE) return 1;
    if (r < FINDER_SIZE && c >= n - FINDER_SIZE) return 1;
    if (r >= n - FINDER_SIZE && c < FINDER_SIZE) return 1;
    return 0;
}

/* Draws a 7x7 finder pattern whose top-left corner is at (r0, c0) */
static void draw_finder(unsigned char *grid, int n, int r0, int c0)
{
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            int ring   = (r == 0 || r == 6 || c == 0 || c == 6);
            int center = (r >= 2 && r <= 4 && c >= 2 && c <= 4);
            grid[(r0 + r) * n + (c0 + c)] = (ring || center) ? 1 : 0;
        }
    }
}

/*
 * Takes a string and returns a newly allocated SVG document (as a string)
 * that shows the text's bits as a QR-like grid.
 * The caller must free() the returned pointer. Returns NULL on failure.
 */
char *text_to_qr_svg(const char *text)
{
    size_t len = strlen(text);
    size_t total_bits = len * 8;

    /* Grid side length: enough cells for the bits plus the three finder areas */
    int n = (int)ceil(sqrt((double)(total_bits + 3 * FINDER_SIZE * FINDER_SIZE)));
    if (n < 21) n = 21;   /* 21x21 is the smallest real QR size (version 1) */

    unsigned char *grid = calloc((size_t)n * n, 1);
    if (!grid) return NULL;

    /* Place data bits, row by row, skipping the finder areas */
    size_t k = 0;
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            if (in_finder_area(r, c, n)) continue;

            int bit;
            if (k < total_bits)
                bit = (((unsigned char)text[k / 8]) >> (7 - (k % 8))) & 1;
            else
                bit = (int)(k & 1);   /* alternating padding after the text */

            grid[r * n + c] = (unsigned char)bit;
            k++;
        }
    }

    /* Add the three finder patterns in the corners */
    draw_finder(grid, n, 0, 0);
    draw_finder(grid, n, 0, n - 7);
    draw_finder(grid, n, n - 7, 0);

    /* Build the SVG */
    int size = n + 2 * QUIET_ZONE;
    size_t cap = (size_t)n * n * 16 + 512;   /* each module adds at most ~16 chars */
    char *svg = malloc(cap);
    if (!svg) {
        free(grid);
        return NULL;
    }

    int pos = snprintf(svg, cap,
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" "
        "viewBox=\"0 0 %d %d\">\n"
        "<rect width=\"%d\" height=\"%d\" fill=\"white\"/>\n"
        "<path fill=\"black\" d=\"",
        size * MODULE_PX, size * MODULE_PX, size, size, size, size);

    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            if (grid[r * n + c]) {
                pos += snprintf(svg + pos, cap - pos, "M%d %dh1v1h-1z",
                                c + QUIET_ZONE, r + QUIET_ZONE);
            }
        }
    }

    snprintf(svg + pos, cap - pos, "\"/>\n</svg>\n");

    free(grid);
    return svg;
}

int main(void)
{
    char input[1024];

    printf("Enter a text: ");
    if (!fgets(input, sizeof input, stdin)) {
        fprintf(stderr, "No input received.\n");
        return 1;
    }

    input[strcspn(input, "\n")] = '\0';   /* remove the trailing newline */

    if (input[0] == '\0') {
        fprintf(stderr, "The text is empty.\n");
        return 1;
    }

    char *svg = text_to_qr_svg(input);
    if (!svg) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }

    FILE *f = fopen("result.svg", "w");
    if (!f) {
        perror("Could not open result.svg");
        free(svg);
        return 1;
    }

    fputs(svg, f);
    fclose(f);
    free(svg);

    printf("SVG saved to result.svg\n");
    return 0;
}
