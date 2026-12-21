#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decode.h"
#include "common.h"

/* Validate decoding arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo, int argc)
{
    if (argc < 3 || argc > 4)
    {
        printf("ERROR: Invalid number of arguments\n");
        return e_failure;
    }

    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Stego image should be BMP format\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];

    if (argc == 4)
    {
        decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "decoded.txt";

        printf("INFO: Output file name not provided\n");
        printf("INFO: Defaulting to decoded.txt\n");
    }

    printf("INFO: Stego Image : %s\n", decInfo->stego_image_fname);
    printf("INFO: Output File : %s\n", decInfo->output_fname);
    printf("INFO: Argument validation successful\n");

    return e_success;
}

/* Main decoding function */
Status do_decoding(DecodeInfo *decInfo)
{
    printf("INFO: Opening files...\n");

    if (open_decode_files(decInfo) == e_failure)
        return e_failure;

    printf("INFO: Files opened successfully\n");

    if (skip_bmp_header(decInfo) == e_failure) return e_failure;

    printf("INFO: BMP header skipped\n");

    if (decode_magic_string(decInfo) == e_failure)
        return e_failure;

    if (decode_secret_file_extn_size(decInfo) == e_failure)
        return e_failure;

    if (decInfo->extn_size <= 0 || decInfo->extn_size >= MAX_FILE_SUFFIX)
    {
        printf("ERROR: Invalid extension size\n");
        return e_failure;
    }

    if (decode_secret_file_extn(decInfo) == e_failure)
        return e_failure;

    if (decode_secret_file_size(decInfo) == e_failure)
        return e_failure;

    if (decInfo->size_secret_file < 0)
    {
        printf("ERROR: Invalid secret file size\n");
        return e_failure;
    }

    if (decode_secret_file_data(decInfo) == e_failure)
        return e_failure;

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output);

    printf("=================================\n");
    printf("INFO: Decoding completed successfully\n");
    printf("INFO: Output File : %s\n", decInfo->output_fname);
    printf("=================================\n");

    return e_success;
}

/* Open required files */
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        printf("ERROR: Unable to open stego image %s\n",decInfo->stego_image_fname);
        return e_failure;
    }

    decInfo->fptr_output =
        fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
    {
        printf("ERROR: Unable to create output file %s\n",decInfo->output_fname);

        fclose(decInfo->fptr_stego_image);

        return e_failure;
    }

    return e_success;
}

/* Skip BMP Header */
Status skip_bmp_header(DecodeInfo *decInfo)
{
    if (fseek(decInfo->fptr_stego_image,54,SEEK_SET) != 0)
    {
        printf("ERROR: Unable to skip BMP header\n");
        return e_failure;
    }

    return e_success;
}

/* Decode Magic String */
Status decode_magic_string(DecodeInfo *decInfo)
{
    for (int i = 0; i < 2; i++)
    {
        if (decode_byte_from_lsb(&decInfo->magic_string[i], decInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }
    }

    decInfo->magic_string[2] = '\0';

    printf("INFO: Decoded Magic String : %s\n", decInfo->magic_string);

    if (strcmp(decInfo->magic_string, MAGIC_STRING) != 0)
    {
        printf("ERROR: Magic string mismatch\n");
        return e_failure;
    }

    printf("INFO: Magic string verified successfully\n");

    return e_success;
}

/* Decode Extension Size */
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    unsigned char *ptr =
        (unsigned char *)&decInfo->extn_size;

    for (int i = 0; i < sizeof(int); i++)
    {
        if (decode_byte_from_lsb((char *)&ptr[i], decInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }
    }

    printf("INFO: Extension Size : %d\n",decInfo->extn_size);

    return e_success;
}

/* Decode Extension */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    for (int i = 0; i < decInfo->extn_size; i++)
    {
        if (decode_byte_from_lsb(&decInfo->extn_secret_file[i],
                                 decInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';

    printf("INFO: File Extension : %s\n", decInfo->extn_secret_file);

    return e_success;
}

/* Decode Secret File Size */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    unsigned char *ptr =
        (unsigned char *)&decInfo->size_secret_file;

    for (int i = 0; i < sizeof(int); i++)
    {
        if (decode_byte_from_lsb((char *)&ptr[i],decInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }
    }

    printf("INFO: Secret File Size : %d bytes\n",decInfo->size_secret_file);

    return e_success;
}

/* Decode Secret Data */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char ch;

    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        if (decode_byte_from_lsb(&ch,decInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }

        if (fwrite(&ch, 1, 1, decInfo->fptr_output) != 1)
        {
            return e_failure;
        }
    }

    printf("INFO: Secret data decoded successfully\n");

    return e_success;
}

/* Decode one character from LSB */
Status decode_byte_from_lsb(char *data, FILE *fptr_stego_image)
{
    unsigned char buffer[8];
    unsigned char value = 0;

    if (fread(buffer, 1, 8, fptr_stego_image) != 8)
    {
        return e_failure;
    }

    for (int i = 0; i < 8; i++)
    {
        value = (value << 1) | (buffer[i] & 1);
    }

    *data = (char)value;

    return e_success;
}