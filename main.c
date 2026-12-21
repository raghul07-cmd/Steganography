/*==================== ******** =============================

NAME : RAGHUL 

BATCH NO : 26022C

STUDENT ID : 26022_319

PROJECT NAME : LSB Image Steganography

PROJECT DESCRIPTION : 

- Hides a secret file inside a BMP image.
- Uses the Least Significant Bit (LSB) technique.
- Supports both Encoding and Decoding operations.
- Encoding stores secret data inside image pixel data.
- Decoding extracts hidden data from the stego image.
- Verifies data using a Magic String.
- Stores secret file extension and file size.
- Checks image capacity before encoding.
- Preserves the visual appearance of the image.
- Uses bitwise operations for hiding and retrieving data.
- Uses command-line arguments for user input.
- Performs file handling using C standard library functions.
- Generates a new stego image after encoding.
- Recovers the original secret file during decoding.
- Demonstrates practical data hiding and information security concepts.

=========================== ******** =============================*/

#include <stdio.h>

#include "types.h"
#include "encode.h"
#include "decode.h"

int main(int argc, char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decInfo;
    OperationType operation;
    Status status;

    printf("=====================================\n");
    printf("   STEGANOGRAPHY APPLICATION\n");
    printf("=====================================\n");

    if (argc < 2)
    {
        printf("ERROR: Insufficient command line arguments\n");
        printf("Usage:\n");
        printf("./a.out -e source.bmp secret.txt [output.bmp]\n");
        printf("./a.out -d stego.bmp [output.txt]\n");
        return e_failure;
    }

    operation = check_operation_type(argv);

    if (operation == e_encode)
    {
        printf("INFO: Selected Encoding Operation\n");

        if (read_and_validate_encode_args(argv, &encInfo, argc) == e_failure)
        {
            printf("ERROR: Invalid encoding arguments\n");
            printf("Please provide valid BMP image and secret file\n");
            return e_failure;
        }

        printf("INFO: Argument validation successful\n");
        printf("INFO: Starting encoding process...\n");

        status = do_encoding(&encInfo);
    }
    else if (operation == e_decode)
    {
        printf("INFO: Selected Decoding Operation\n");

        if (read_and_validate_decode_args(argv, &decInfo, argc) == e_failure)
        {
            printf("ERROR: Invalid decoding arguments\n");
            printf("Please provide a valid stego BMP file\n");
            return e_failure;
        }

        printf("INFO: Argument validation successful\n");
        printf("INFO: Starting decoding process...\n");

        status = do_decoding(&decInfo);
    }
    else
    {
        printf("ERROR: Unsupported operation\n");
        printf("Use '-e' for Encoding\n");
        printf("Use '-d' for Decoding\n");
        return e_failure;
    }

    if (status == e_success)
    {
        printf("-------------------------------------\n");
        printf("SUCCESS : Operation Completed\n");
        printf("DONE\n");
        printf("-------------------------------------\n");

        return e_success;
    }

    printf("-------------------------------------\n");
    printf("FAILURE : Operation Unsuccessful\n");
    printf("-------------------------------------\n");

    return e_failure;
}