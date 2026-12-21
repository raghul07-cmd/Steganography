#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "encode.h"
#include "common.h"

OperationType check_operation_type(char *argv[])
{
    if (argv[1] == NULL)
        return e_unsupported;

    if (strcmp(argv[1], "-e") == 0)
        return e_encode;

    if (strcmp(argv[1], "-d") == 0)
        return e_decode;

    return e_unsupported;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo, int argc)
{
    if (argc < 4 || argc > 5)
        return e_failure;

    if (strstr(argv[2], ".bmp") == NULL)
        return e_failure;

    encInfo->src_image_fname = argv[2];
    encInfo->secret_fname = argv[3];

    if (argc == 5)
    {
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
        printf("Defaulting to stego.bmp\n");
    }

    printf("INFO: Source Image     : %s\n", encInfo->src_image_fname);
    printf("INFO: Secret File      : %s\n", encInfo->secret_fname);
    printf("INFO: Output Image     : %s\n", encInfo->stego_image_fname);
    printf("INFO: Argument validation successful\n");
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    int extn_size;

    printf("INFO: Opening required files...\n");

    if (open_files(encInfo) == e_failure)
        return e_failure;

    printf("INFO: Files opened successfully\n");

    if (check_capacity(encInfo) == e_failure)
        return e_failure;

    printf("INFO: Capacity check passed\n");

    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
        return e_failure;

    printf("INFO: BMP Header copied successfully\n");

    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
        return e_failure;

    printf("INFO: Magic String encoded successfully\n");

    extn_size = strlen(encInfo->extn_secret_file);

    if (encode_secret_file_extn_size(&extn_size, encInfo) == e_failure)
        return e_failure;

    printf("INFO: Secret file extension size encoded\n");

    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_failure)
        return e_failure;

    printf("INFO: Secret file extension encoded\n");

    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
        return e_failure;

    printf("INFO: Secret file extension encoded\n");

    if (encode_secret_file_data(encInfo) == e_failure)
        return e_failure;

    printf("INFO: Secret file size encoded\n");

    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
        return e_failure;
    printf("INFO: Remaining image data copied\n");
    printf("INFO: Encoding completed successfully\n");
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    char *dot;
    long size;

    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    if (encInfo->fptr_src_image == NULL)
    {
        printf("ERROR: Unable to open source image file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    if (encInfo->fptr_secret == NULL)
    {
        printf("ERROR: Unable to open secret file %s\n", encInfo->secret_fname);
        fclose(encInfo->fptr_src_image);
        return e_failure;
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    if (encInfo->fptr_stego_image == NULL)
    {
        printf("ERROR: Unable to create output image %s\n", encInfo->stego_image_fname);
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        return e_failure;
    }

    dot = strrchr(encInfo->secret_fname, '.');
    if (dot == NULL || strlen(dot + 1) >= MAX_FILE_SUFFIX)
    {
        printf("ERROR: Invalid secret file extension\n");
        printf("ERROR: Extension length exceeds limit\n");
        return e_failure;
    }

    strcpy(encInfo->extn_secret_file, dot + 1);

    fseek(encInfo->fptr_secret, 0, SEEK_END);
    size = ftell(encInfo->fptr_secret);
    rewind(encInfo->fptr_secret);

    if (size < 0 || size > 2147483647L)
        return e_failure;

    encInfo->size_secret_file = size;

    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    int width, height;
    int row_size;
    long image_capacity;
    long required_capacity;

    fseek(encInfo->fptr_src_image, 18, SEEK_SET);

    if (fread(&width, sizeof(int), 1, encInfo->fptr_src_image) != 1)
        return e_failure;

    if (fread(&height, sizeof(int), 1, encInfo->fptr_src_image) != 1)
        return e_failure;

    printf("INFO: Width            : %d\n", width);
    printf("INFO: Height           : %d\n", height);

    if (width <= 0 || height == 0)
        return e_failure;

    row_size = ((width * 3 + 3) / 4) * 4;
    image_capacity = (long)row_size * abs(height);

    printf("INFO: Image Capacity   : %ld bytes\n", image_capacity);

    printf("INFO: Secret Size      : %ld bytes\n", encInfo->size_secret_file);

    required_capacity = (2 + sizeof(int) + strlen(encInfo->extn_secret_file) + sizeof(int) + encInfo->size_secret_file) * 8L;

    printf("INFO: Required Space   : %ld bytes\n", required_capacity);

    if (required_capacity > image_capacity)
    {
        printf("ERROR: Insufficient image capacity\n");
        printf("ERROR: Choose a larger BMP image\n");
        return e_failure;
    }

    printf("INFO: Image has sufficient capacity\n");

    rewind(encInfo->fptr_src_image);

    return e_success;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    unsigned char header[54];

    rewind(fptr_src_image);

    if (fread(header, 1, 54, fptr_src_image) != 54)
        return e_failure;

    if (fwrite(header, 1, 54, fptr_dest_image) != 54)
        return e_failure;

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        if (encode_byte_to_lsb(magic_string[i],
                               encInfo->fptr_src_image,
                               encInfo->fptr_stego_image) == e_failure)
            return e_failure;
    }

    return e_success;
}

Status encode_secret_file_extn_size(int *file_extn_size, EncodeInfo *encInfo)
{
    return encode_size_to_lsb(*file_extn_size, encInfo);
}

Status encode_secret_file_extn(char *file_extn, EncodeInfo *encInfo)
{
    for (int i = 0; file_extn[i] != '\0'; i++)
    {
        if (encode_byte_to_lsb(file_extn[i],
                               encInfo->fptr_src_image,
                               encInfo->fptr_stego_image) == e_failure)
            return e_failure;
    }

    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    return encode_size_to_lsb((int)file_size, encInfo);
}

Status encode_size_to_lsb(int size, EncodeInfo *encInfo)
{
    unsigned char *ptr = (unsigned char *)&size;

    for (int i = 0; i < sizeof(int); i++)
    {
        if (encode_byte_to_lsb(ptr[i], encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
            return e_failure;
    }

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;

    while (fread(&ch, 1, 1, encInfo->fptr_secret) == 1)
    {
        if (encode_byte_to_lsb(ch, encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
            return e_failure;
    }

    return e_success;
}

Status encode_byte_to_lsb(char data, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    unsigned char image_buffer[8];

    if (fread(image_buffer, 1, 8, fptr_src_image) != 8)
        return e_failure;

    for (int i = 0; i < 8; i++)
    {
        int bit = (data >> (7 - i)) & 1;
        image_buffer[i] = (image_buffer[i] & 0xFE) | bit;
    }

    if (fwrite(image_buffer, 1, 8, fptr_stego_image) != 8)
        return e_failure;

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    unsigned char buffer[1024];
    size_t bytes;

    while ((bytes = fread(buffer, 1, sizeof(buffer), fptr_src_image)) > 0)
    {
        if (fwrite(buffer, 1, bytes, fptr_dest_image) != bytes)
            return e_failure;
    }

    return e_success;
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    long size;

    fseek(fptr_image, 0, SEEK_END);
    size = ftell(fptr_image);
    rewind(fptr_image);

    if (size < 54)
        return 0;

    return (uint)(size - 54);
}

uint get_file_size(FILE *fptr)
{
    long size;

    fseek(fptr, 0, SEEK_END);
    size = ftell(fptr);
    rewind(fptr);

    if (size < 0)
        return 0;

    return (uint)size;
}