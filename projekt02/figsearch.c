#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>

/// @brief [sizeWidth][sizeHeight]
typedef struct
{
    bool **image;
    unsigned int sizeWidth;
    unsigned int SizeHeight;
} Image;
typedef struct{
    unsigned int line;
    unsigned int row;
} Coordinates;
typedef enum {
    MODE_HELP,
    MODE_TEST,
    MODE_HLINE,
    MODE_VLINE,
    MODE_SQUARE,
    MODE_INVALID
} ProgramMode;

void print_help(void);
ProgramMode parse_arguments(int argc, char *argv[], char **fileName);
bool parse_image(const char *name, Image *image);
void image_destructor(Image *image);
bool horizontal_line(const Image *image, Coordinates *start, Coordinates *end);
bool vertical_line(const Image *image, Coordinates *start, Coordinates *end);
bool square(const Image *image, Coordinates *start, Coordinates *end);
static bool read_token(FILE *file, char *token, size_t tokenSize);
static bool read_dimension(FILE *file, unsigned int *dimension);
static bool parse_image_contents(FILE *file, Image *image);

int main(int argc, char *argv[])
{
    char *fileName = NULL;
    ProgramMode mode = parse_arguments(argc, argv, &fileName);

    if (mode == MODE_HELP)
    {
        print_help();
        return EXIT_SUCCESS;
    }

    if (mode == MODE_INVALID)
    {
        fprintf(stderr, "Chybny vstup\n");
        return EXIT_FAILURE;
    }

    Image image = {NULL, 0, 0};
    Coordinates start;
    Coordinates end;

    if (!parse_image(fileName, &image))
    {
        if (mode == MODE_TEST)
        {
            fprintf(stderr, "\nInvalid");
            image_destructor(&image);
            return 0;
        }

        image_destructor(&image);
        return EXIT_FAILURE;
    }

    if (mode == MODE_TEST)
    {
        printf("Valid\n");
        image_destructor(&image);
        return EXIT_SUCCESS;
    }
    
    bool (*find_shape)(const Image *, Coordinates *, Coordinates *) = NULL;
    switch (mode)
    {
        case MODE_HLINE:
            find_shape = horizontal_line;
            break;
        case MODE_VLINE:
            find_shape = vertical_line;
            break;
        case MODE_SQUARE:
            find_shape = square;
            break;
        default:
            image_destructor(&image);
            return EXIT_FAILURE;
    }

    if (find_shape(&image, &start, &end))
    {
        printf("%u %u %u %u\n", start.row, start.line, end.row, end.line);
    }
    else
    {
        printf("Not found\n");
    }

    image_destructor(&image);
    return EXIT_SUCCESS;
}
bool square(const Image *image, Coordinates *start, Coordinates *end)
{
    if (image == NULL || image->image == NULL ||
        start == NULL || end == NULL ||
        image->SizeHeight == 0 || image->sizeWidth == 0)
    {
        return false;
    }

    size_t height = image->SizeHeight;
    size_t width = image->sizeWidth;

    size_t maxSize = height < width ? height : width;

    for (size_t size = maxSize; size > 0; size--)
    {
        for (size_t y = 0; y <= height - size; y++)
        {
            for (size_t x = 0; x <= width - size; x++)
            {
                bool valid = true;

                // Horní a dolní strana
                for (size_t i = 0; i < size; i++)
                {
                    if (!image->image[y][x + i] ||
                        !image->image[y + size - 1][x + i])
                    {
                        valid = false;
                        break;
                    }
                }

                if (!valid)
                    continue;

                // Levá a pravá strana
                for (size_t i = 0; i < size; i++)
                {
                    if (!image->image[y + i][x] ||
                        !image->image[y + i][x + size - 1])
                    {
                        valid = false;
                        break;
                    }
                }

                if (valid)
                {
                    start->line = x;
                    start->row = y;

                    end->line = x + size - 1;
                    end->row = y + size - 1;

                    return true;
                }
            }
        }
    }

    return false;
}

bool horizontal_line(const Image *image, Coordinates *start, Coordinates *end)
{
    unsigned int maxLength = 0;

    for (size_t y = 0; y < image->SizeHeight; y++)
    {
        unsigned int currentLength = 0;
        unsigned int startX = 0;

        for (size_t x = 0; x < image->sizeWidth; x++)
        {
            if (image->image[y][x])
            {
                if (currentLength == 0)
                    startX = x;

                currentLength++;
            }
            else
            {
                if (currentLength > maxLength)
                {
                    maxLength = currentLength;

                    start->row = y;
                    start->line = startX;

                    end->row = y;
                    end->line = x - 1;
                }
                currentLength = 0;
            }
        }

        if (currentLength > maxLength)
        {
            maxLength = currentLength;

            start->row = y;
            start->line = startX;

            end->row = y;
            end->line = image->sizeWidth - 1;
        }
    }

    return maxLength > 0;
}
bool vertical_line(const Image *image, Coordinates *start, Coordinates *end)
{
    unsigned int maxLength = 0;

    for (size_t y = 0; y < image->SizeHeight; y++)
    {
        for (size_t x = 0; x < image->sizeWidth; x++)
        {
            if (image->image[y][x] &&
                (y == 0 || !image->image[y - 1][x]))
            {
                size_t endY = y;
                while (endY + 1 < image->SizeHeight &&
                       image->image[endY + 1][x])
                {
                    endY++;
                }

                unsigned int currentLength = (unsigned int)(endY - y + 1);
                if (currentLength > maxLength)
                {
                    maxLength = currentLength;

                    start->row = (unsigned int)y;
                    start->line = (unsigned int)x;

                    end->row = (unsigned int)endY;
                    end->line = (unsigned int)x;
                }
            }
        }
    }

    return maxLength > 0;
}
void image_destructor(Image *image)
{
    if (image == NULL)
        return;

    if (image->image != NULL)
    {
        for (unsigned int y = 0; y < image->SizeHeight; y++)
        {
            free(image->image[y]);
        }

        free(image->image);
    }

    image->image = NULL;
    image->SizeHeight = 0;
    image->sizeWidth = 0;
}
bool parse_image(const char *name, Image *image)
{
    if (name == NULL || image == NULL)
    {
        fprintf(stderr, "Invalid image input\n");
        return false;
    }

    image->image = NULL;
    image->SizeHeight = 0;
    image->sizeWidth = 0;

    FILE *file = fopen(name, "r");
    if (file == NULL)
    {
        fprintf(stderr, "Unable to open input file\n");
        return false;
    }

    if (!parse_image_contents(file, image))
    {
        image_destructor(image);
        fclose(file);
        return false;
    }

    if (fclose(file) != 0)
    {
        fprintf(stderr, "Unable to close input file\n");
        image_destructor(image);
        return false;
    }

#ifdef DEBUG
    printf("Input file loaded\n");
#endif
    return true;
}

static bool parse_image_contents(FILE *file, Image *image)
{
    unsigned int height;
    unsigned int width;
    if (!read_dimension(file, &height) || !read_dimension(file, &width))
    {
        fprintf(stderr, "Invalid image dimensions\n");
        return false;
    }

    image->image = calloc(height, sizeof(*image->image));
    if (image->image == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return false;
    }

    image->SizeHeight = height;
    image->sizeWidth = width;

    for (unsigned int y = 0; y < height; y++)
    {
        image->image[y] = malloc(width * sizeof(*image->image[y]));
        if (image->image[y] == NULL)
        {
            fprintf(stderr, "Memory allocation failed\n");
            return false;
        }
    }

    char pixel[3];
    for (unsigned int y = 0; y < height; y++)
    {
        for (unsigned int x = 0; x < width; x++)
        {
            if (!read_token(file, pixel, sizeof(pixel)))
            {
                fprintf(stderr, "Not enough pixel values\n");
                return false;
            }

            if (pixel[1] != '\0' || (pixel[0] != '0' && pixel[0] != '1'))
            {
                fprintf(stderr, "Invalid pixel value\n");
                return false;
            }

            image->image[y][x] = pixel[0] == '1';
        }
    }

    int extra;
    do
    {
        extra = fgetc(file);
    } while (extra != EOF && isspace((unsigned char)extra));

    if (extra != EOF || ferror(file))
    {
        fprintf(stderr, "Unexpected data after image\n");
        return false;
    }

    return true;
}

static bool read_token(FILE *file, char *token, size_t tokenSize)
{
    if (tokenSize < 2)
        return false;

    int character;
    do
    {
        character = fgetc(file);
    } while (character != EOF && isspace((unsigned char)character));

    if (character == EOF)
        return false;

    size_t length = 0;
    bool tooLong = false;
    do
    {
        if (length + 1 < tokenSize)
            token[length++] = (char)character;
        else
            tooLong = true;

        character = fgetc(file);
    } while (character != EOF && !isspace((unsigned char)character));

    if (tooLong)
    {
        return false;
    }

    token[length] = '\0';
    return true;
}

static bool read_dimension(FILE *file, unsigned int *dimension)
{
    char token[32];
    if (!read_token(file, token, sizeof(token)))
        return false;

    unsigned int value = 0;
    for (size_t i = 0; token[i] != '\0'; i++)
    {
        if (token[i] < '0' || token[i] > '9')
            return false;

        unsigned int digit = (unsigned int)(token[i] - '0');
        if (value > (UINT_MAX - digit) / 10)
            return false;
        value = value * 10 + digit;
    }

    if (value == 0)
        return false;

    *dimension = value;
    return true;
}
void print_help(void)
{
    printf("TODO: NAPOVEDA \n");
}
ProgramMode parse_arguments(int argc, char *argv[], char **fileName)
{
    
    if (argc == 2 && strcmp(argv[1], "--help") == 0)
        return MODE_HELP;

    if (argc != 3)
        return MODE_INVALID;

    *fileName = argv[2];
    if(!fileName)
    {
        return MODE_INVALID;
    }
    if (strcmp(argv[1], "test") == 0)
        return MODE_TEST;

    if (strcmp(argv[1], "hline") == 0)
        return MODE_HLINE;

    if (strcmp(argv[1], "vline") == 0)
        return MODE_VLINE;

    if (strcmp(argv[1], "square") == 0)
        return MODE_SQUARE;

    return MODE_INVALID;
}