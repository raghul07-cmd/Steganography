#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

#ifndef MAX_FILE_SUFFIX
#define MAX_FILE_SUFFIX 5
#endif

typedef struct _DecodeInfo
{
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char *output_fname;
    FILE *fptr_output;

    char magic_string[3];
    int extn_size;
    char extn_secret_file[MAX_FILE_SUFFIX];
    int size_secret_file;

} DecodeInfo;

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo, int argc);
Status do_decoding(DecodeInfo *decInfo);

Status open_decode_files(DecodeInfo *decInfo);
Status skip_bmp_header(DecodeInfo *decInfo);

Status decode_magic_string(DecodeInfo *decInfo);
Status decode_secret_file_extn_size(DecodeInfo *decInfo);
Status decode_secret_file_extn(DecodeInfo *decInfo);
Status decode_secret_file_size(DecodeInfo *decInfo);
Status decode_secret_file_data(DecodeInfo *decInfo);

Status decode_byte_from_lsb(char *data, FILE *fptr_stego_image);

#endif